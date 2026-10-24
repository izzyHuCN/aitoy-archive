# 云端限时上行音频取证 —— 候选交付 v3（VAD 事件按 seq 合并版，仍未部署）

修订时间：2026-10-13 22:1x（北京时间）｜状态：**候选，未替换现役、未重启、未部署（当前仍默认关闭）**
v1 → v2 → v3：v2 依据 Codex 首轮 4 大项审查（第 9 节），**v3 依据 Codex 二轮复审 2 项必修（第 10 节）**。

## 1. 目的与边界

会话 edc7ef52-3b22-49bb-ac57-ec6a9d948e4a 里用户说完整「讲一个圣诞故事」，云端 ASR 却给出
「讲一个正在控制」「讲一个」「今天讲一个」；现网没有任何上行音频留存，所以要一个**限时、单 MAC、可自动失效**的
收包观察点，用来判定"后半句到底有没有到达云端"。

**边界**：记录的是「云端实际收到」的已解码 PCM，**不是板端 ADC 原始录音**，也不含 TTS 或其他设备声音；
不写 DB、不改历史开关/模型参数、不发付费请求、**不关闭主 WebSocket**（采集失败只影响取证）。

## 2. 现役事实（v1 已核实，未变）

| 文件 | sha256(16) | 大小 |
|---|---|---|
| `core/handle/receiveAudioHandle.py`（= 宿主 `patches/receiveAudioHandle.py`，挂载覆盖） | `2a762669429b67f5` | 9951 B |
| `core/connection.py` | `4419df1d2bb0c882` | 80544 B |
| `core/providers/asr/doubao_stream.py` | `ba5bfb455ecf9618` | 19437 B |
| `core/providers/vad/silero.py` | `aa375cd237c26233` | 4578 B |

数据格式：`connection.py:557` `opuslib_next.Decoder(16000, 1)` ⇒ `handleAudioMessage(conn, pcm_frame)`
拿到 **16 kHz / mono / int16 LE**（960 样点 = 60 ms = 1920 B）。插入点 = 该函数 VAD 前/后各一行观察调用。

## 3. v2 变更要点

1. **静默也能收尾**：worker 在自己的 `0.25 s` 循环里检查 绝对 UNTIL 与全局墙钟窗口 ⇒ 断流、静默、用户不再说话时
   **不需要新帧、不需要 finalize_all** 也会自动停、排空队列、关 PCM、合成 WAV/meta（自测 `silent_expiry_one_frame` / `no_packets_window_stop`）。
2. **过期后不新建**：`_state_for` 在建会话前先判是否过期；`observe_post_vad` 只查已有会话（`post_never_creates`：零文件、零线程）。
3. **热路径零文件 I/O**：目录/文件/meta/打印全部搬进 worker；主链只有 MAC 判断 + 短锁计数 + 有界 `put_nowait`。
   自测把 worker 的文件创建人为阻塞 `150 ms`，`observe_pre_vad` 仍 `0.3 ms` 返回（`open_blocked_not_blocking_pre`）。
   开文件失败由 worker 统一标 `open_failed` 并收尾，不再逐帧重试（不泄漏 FD）。
4. **全局窗口与预算（多 session 共用）**：首次目标采样起 **墙钟 ≤90 s**、**全局解码时长 ≤90 s**、
   **全局 PCM 负载 ≤5 MiB**、**≤2 session**；上限**只允许收紧**，env 超硬上限会被夹紧并在 meta 记录
   （`env_clamped_and_rate_fixed`：999/99999999/99 → 90/5242880/2 且 `clamped` 全 true）。两 session 共享窗口与预算（`two_sessions_share_window`）。
5. **UNTIL 必须带时区**：naive 字符串一律拒绝、不回退 UTC（`naive_until_rejected`：reason=`missing_timezone`）。
6. **时间线可对应**：每帧一条 `*.timeline.jsonl`（0600，有界 2 万行）：`seq / wall / mono / bytes / status / sample_offset /
   have_voice / client_have_voice / client_voice_stop`（属性不存在记 null）⇒ 离线可用 `sample_offset` 把 WAV 采样位置与 VAD 状态变化对齐。
7. **计数分类**：seen / queued / written / dropped / rejected / write_failed（帧数与字节分开）+
   `vad_true/vad_false/vad_unrecorded/vad_after_stop`；丢弃记录 seq/时间/字节/原因，可与实际写入映射。
   meta 快照在短锁内拷贝、锁外写盘（`snapshot_concurrency`）。
8. **权限从创建时限定**：`.pcm/.wav/.meta.json/.timeline.jsonl` 全部 `os.open(...,0o600)` 创建（非生成后 chmod），目录 700。
9. **v3：PCM 事件与 VAD 事件分两条线落盘，离线按 `seq` 合并**（不再要求 VAD 结果先于 worker 写入）：
   - `{"event":"pcm", seq, wall, mono, bytes, status, sample_offset}` —— 写入状态与 WAV 采样偏移；
   - `{"event":"vad", seq, wall, mono, have_voice, client_have_voice, client_voice_stop, recorded, late}` —— VAD 结果与测量时刻；
   - 配对用 `pending_fifo`（有界 deque，pre 入队 / post 出队），因此"多帧先到、VAD 结果后到"也能一一对应；
     FIFO 满计 `pending_overflow`，无对应帧的 VAD 结果计 `vad_events_orphan`，入队失败计 `vad_events_dropped`，收尾后才到计 `vad_events_late`（均出现在 meta/status，**不静默消失**）；
   - 停止后留 `VAD_GRACE=1.0s` 只排空 VAD 事件，再关文件。
10. **v3：快照一致性** —— `per_second/gaps/timeline_tail/vad_tail` 全部移入 `st.lock` 内拷贝，锁外只做 json 落盘。

## 4. 候选组成

| 文件 | 作用 |
|---|---|
| `patches/aitoy_audio_capture.py` | 新增独立模块 v2（纯标准库） |
| `patches/receiveAudioHandle.py` | 候选替换版；`diff-receiveAudioHandle.patch` 共 31 行（import 块 + 2 行观察调用） |
| `compose-mount-snippet.yml` | environment 6 项 + volumes 1 行（**示例 UNTIL 只是模板，勿原样部署**） |
| `patches/receiveAudioHandle.py.CURRENT` | 现役原件（回滚对账 `2a762669429b67f5…`） |

## 5. 限值语义（重要）

- `max_bytes = 5 MiB 是 **PCM 负载预算**（写进 `.pcm` 的字节），**不是磁盘总占用**：磁盘上还有同尺寸 `.wav` 与 meta/timeline，
  峰值约 **2 倍负载 + 少量元数据**（meta 里 `disk_note` 已写死这句）。
- 三个窗口同时生效：绝对 UNTIL、首次目标采样起的全局墙钟 ≤90 s、全局解码时长 ≤90 s；任一触发即停（原因写 `stopped`）。
- rate/channels 固定 16000/1；env 给其他值会被忽略并记入 `limits.env_ignored`，**不会**用随意数值写 WAV 头。

## 6. 离线验收（v3：**33 项 33 PASS**，`offline/selftest-output.txt`）

含 v1 的 19 项等价覆盖（WAV 逐字节、表头、不加锁改主链、队列满不阻塞、写失败隔离、两 session 不串音、权限 600/700…）
与 Codex 要求的 12 项边界：静默到期自动收尾、无包墙钟到期、过期后新会话被拒、post 不建会话、停后 post 只计 `vad_after_stop`、
worker 文件创建阻塞 150 ms 不影响主链、两 session 共享窗口/预算、env 只收紧 + rate 固定、naive UNTIL 拒绝、
队列满序号/丢弃映射、写失败时间线标记、meta 快照并发可读。
v3 新增/强化的项（Codex 二轮复审要求）：
`vad_join_post_25ms`（每帧 pre → sleep 25ms 模拟 VAD → post，10/10 全部按 seq 关联成功）、
`vad_join_delay_0ms/1ms/25ms/100ms`、`vad_join_worker_first`（worker 先写完再补 post，10/10）、
`vad_join_interleaved`（pre/pre/post/pre/post 交错，4/4）、`late_vad_event_recorded`（末帧过截止后仍落盘）、
`vad_events_dropped_visible`（VAD 事件队列满 196 次，可见）、`vad_no_by_seq_leak`（无 `vad_by_seq` 残留）、
`meta_write_concurrency`（并发真实读写 meta 43 次、0 解析失败、0 不一致）、
`silent_expiry_one_frame` / `no_packets_window_stop`（改为等系统自收尾，不用手动 finalize）。
证据样本：`evidence/…sess-4.{wav,meta.json,timeline.jsonl}`（**离线合成 PCM**，不是现场录音）；
timeline 示例（合成）：`{"event":"pcm","seq":0,...,"status":"written","sample_offset":0}` +
`{"event":"vad","seq":0,...,"have_voice":true,"recorded":true}`，离线按 seq 合并成完整逐帧记录。
**校验工件不缩略**：`SHA256SUMS.txt` 为 64 位十六进制（`sha256sum -c` 全 OK）。
全程未接触容器、未调用付费接口、未改系统时钟。

## 7. 部署 / 启停 / 回滚

> 配置在**进程启动时读一次**（模块级缓存）。改 `UNTIL` 或任何开关都必须改 compose 并**仅重建 voice**；
> **不存在"改文件即软停"**：要让观察立即失效，正确做法是重建 voice（或进程重启）。

```bash
# 0) 备份现役
sudo cp -a /opt/xiaozhi/patches/receiveAudioHandle.py /opt/xiaozhi/backup/receiveAudioHandle.py.bak-$(date +%Y%m%d-%H%M%S)
# 1) 落文件
sudo cp patches/aitoy_audio_capture.py  /opt/xiaozhi/patches/aitoy_audio_capture.py
sudo cp patches/receiveAudioHandle.py   /opt/xiaozhi/patches/receiveAudioHandle.py
sudo chown ecs-user:ecs-user /opt/xiaozhi/patches/aitoy_audio_capture.py
# 2) compose volumes 追加一行（见 compose-mount-snippet.yml）；environment 先不设 UNTIL ⇒ 部署即"关闭态"
#      - ./patches/aitoy_audio_capture.py:/opt/xiaozhi-esp32-server/patches/aitoy_audio_capture.py:ro
# 3) 仅重建 voice
cd /opt/xiaozhi && sudo docker compose -f docker-compose.cloud.yml up -d --force-recreate xiaozhi-esp32-server
# 4) 关闭态自检（应无任何 audio-capture 目录/文件、无相关日志）
sudo docker logs --since 2m xiaozhi-esp32-server | grep -c aitoy-audio-capture || true

# —— 后续执行单再启用（示例：用部署时刻现场生成 30 分钟后的截止时间，勿照抄）——
#   UNTIL=$(date -d '+30 minutes' +%Y-%m-%dT%H:%M:%S%:z)
#   把 AITOY_AUDIO_CAPTURE_UNTIL=$UNTIL 与 AITOY_AUDIO_CAPTURE_LOG=1 写进 compose → 再次仅重建 voice
# 5) 窗口内观察
sudo ls -la /opt/xiaozhi/data/evidence/audio-capture/

# 完全回滚：
sudo cp -a /opt/xiaozhi/backup/receiveAudioHandle.py.bak-<ts> /opt/xiaozhi/patches/receiveAudioHandle.py
sudo rm -f /opt/xiaozhi/patches/aitoy_audio_capture.py
# 去掉 compose 那一行 → 仅重建 voice；sha256sum 对账 = 2a762669429b67f5…
```

## 8. 审阅入口

`diff-receiveAudioHandle.patch`（31 行）、`patches/aitoy_audio_capture.py`（v2 主体）、
`offline/selftest-output.txt`（31 项）、`evidence/`（样本 wav/meta/timeline）、`SHA256SUMS.txt`。

## 9. v1→v2 逐条对应（Codex 审查）

| Codex 审查点 | v2 落点 | 自测 |
|---|---|---|
| 静默到期不自动收尾（worker 只看 _closed） | worker 循环内 `deadline_reason()`（0.25 s） | silent_expiry_one_frame / no_packets_window_stop |
| 过期后首个音频仍建会话/文件 | `_state_for_new` 先判 `_now() >= until` | expired_no_new_session |
| post 走 _state_for 会建会话 | `observe_post_vad` 只调 `_state_existing` | post_never_creates |
| 热路径写盘（mkdir/chmod/open/meta/print） | 全部搬进 `_Session._worker` 的 `_open_files` | open_blocked_not_blocking_pre |
| 上限可被 env 抬高到 999/99999999/99 | `_int_tighten` 夹紧 + `clamped` 记录 | env_clamped_and_rate_fixed |
| 只算每 session 解码时长、第二 session 可另录 | 全局 `_GLOBAL` 墙钟窗口 + 解码预算 + 字节预算，多 session 共用 | two_sessions_share_window |
| rate/channels 随 env 写 WAV 头 | 固定 16000/1，env 不符则忽略并记录 | env_clamped_and_rate_fixed |
| 5 MiB 语义不清 | meta `disk_note`：PCM 负载预算、磁盘约 2× | meta_fields |
| post 停后仍累加 / 无法对齐尾点 | 停后计 `vad_after_stop`；timeline 逐帧 `sample_offset` + have_voice | post_after_stop_counted / timeline_seq_offsets |
| seen/queued/written/dropped/write_failed 不分 | 六类计数 + drops 记录 seq/时间/原因 | queue_full_mapping / write_failure_isolated |
| meta 快照并发（边遍历边改） | 短锁拷贝、锁外写盘 | snapshot_concurrency |
| meta.tmp / wav 生成期权限受 umask | `os.open(...,0o600)` 创建后 `fdopen` | create_time_mode_600 |
| README「改 UNTIL 即软停」 | 第 7 节已改写：启动读一次、须重建 voice | — |
| 用 20:30 示例直接部署 | 第 7 节示例标注"勿照抄"，执行时现场生成 | — |
| 修订包保持默认关闭 | 部署步骤先"关闭态"自检，启用留待执行单 | disabled_switch_off |


## 10. v2→v3 逐条对应（Codex 二轮复审）

| Codex 二轮审查点 | v3 落点 | 自测 |
|---|---|---|
| VAD 与 worker 先后竞态：timeline 10 行 have_voice 全 null、vad_by_seq 残留 | PCM/VAD 两条独立事件线 + `pending_fifo` 按序配对 + 离线按 seq join；`vad_by_seq` **已删除** | vad_join_post_25ms / vad_join_delay_0-1-25-100ms / vad_join_worker_first / vad_join_interleaved / vad_no_by_seq_leak |
| VAD 事件入队失败/到期晚到不得静默消失 | `vad_events_dropped` / `vad_events_late` / `vad_events_orphan` / `pending_overflow` 四类计数进 meta+status；停止后 1 s 宽限只排空 VAD | vad_events_dropped_visible / late_vad_event_recorded |
| 丢 PCM 帧映射要保持 | `drops[]` 记录 seq/wall/bytes/reason，PCM 事件的 `sample_offset` 不受影响 | queue_full_mapping / pcm_rows_have_offset |
| `per_second`/`gaps` 在锁外复制 | 全部移入 `snapshot()` 的短锁内拷贝；`_meta_payload` 只用快照值 | meta_write_concurrency |
| "只反复读 status 不等于覆盖 meta 序列化竞争" | 自测改为**并发真实读写 meta.json**（43 次读取，0 失败/0 不一致） | meta_write_concurrency |
| SHA256SUMS 只有 16 hex、不能 `sha256sum -c` | 清单改为 64 hex + 两空格 + 相对路径，并在 ECS 上实跑 `sha256sum -c` 全 OK | 见交付说明 |
