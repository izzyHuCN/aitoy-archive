# B4 交付说明（总单 §2 大项 4/5：完整播放 + 暂停/续播）

日期：2026-10-15（Asia/Shanghai）。来源：`发给主Harness_音乐总批_收口与第二批_20261015.md` §2-4/5；方案与需求变更 `DESIGN-PAUSE-RESUME-FULLPLAY.md`（sha `4fc9bf0ec8d71cf5a32f0f9f86a13ffcb9d068b5cdc3754d707b842838032a65`），实现前实测 `evidence/PREFLIGHT-PAUSE-RESUME.md`。
状态：**候选已产出（第二版：修掉两处分段交付回归）、四套离线装置 + 独立核对全绿、容器门禁 gate 1/2 全绿（见 §6）、未部署**（部署与真机试听按总单 §3：全部修复项完成后的唯一一次试听）。

## 1 一句话

把音乐从「30 秒一次性交付」改成「**整曲分段交付 + 暂停/继续/停止三分语义**」：单曲上限默认 300 s（硬 600 s）、6 s 一段且**同一 sentence_id** 顺序交付（整曲只转一次母本）、「暂停」停在当前进度并**保留**续播点（默认 600 s TTL）、「继续放」换新 sid 从偏移续播、「停止 / 换一首」丢弃续播点、整曲放完**不说话**只落一行 `playback_end` 台账。候选 `56c155db…`（第二版）与生产 `96ddf454…`（R12-FINAL）隔离；四套离线装置（148 / 541 / 28 / 212 项）与 209 项独立核对全绿；容器门禁见 §6。

## 2 候选与生产隔离

| 角色 | 文件 | SHA256 | 字节 |
| --- | --- | --- | --- |
| 本批候选（第二版） | `code/aitoy_music_route.B4-MEDIA.py` | `56c155db0c82bd6b430feee6f4dd3444b660be2d8e8ff132554995b5a058f74f` | 248098 |
| 上一批基线（= B3 候选，部署时即回滚点） | `code/aitoy_music_route.B3-CLOSE.py` / `prev/B4-PREV-B3CLOSE.py` | `e6400cbf5a5a3d9e881d5d34accf093fed31e75255498a5d67f03f9cc85ba4dc` | 206713 |
| 生产（线上仍为 R12-FINAL；本批一次没写） | `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |

候选是 **LF**（4813 行；B3 为 4008 行，本批净增 805 行；第二版比第一版多 77 行）；`prev/B4-PREV-B3CLOSE.py` 与 B3 候选逐字节相同。
本项**不改 env、不改 compose、不改挂载、不改 gain**；B2 的 14 步、B3 的 5 步改动原样保留。
生成器 `make_media_candidate.py` 是唯一入口：重建候选 + 派生四套测试 + 两个 diff + 17 行清单（见 §7）；第二版的两处回归修复见 §3.5。

## 3 改了什么（生成器 27 步：23 步替换 + 3 段拼接 + 1 段核心插入；净 +805 行）

| # | 变更 | 落点（B4 行号） | 净行数 |
| --- | --- | --- | --- |
| 1 | 头部变更记录加 B4 段（基线 R12-FINAL `96ddf454`；写明四条新行为与「判定/限流/抽样/看门狗/发送节奏未动」） | `:3-16` | +14 |
| 2 | 播放上限改整曲口径：`DEFAULT_MAX_SECONDS = 30` -> `300`、`HARD_MAX_SECONDS = 30` -> `600`（env `AITOY_MUSIC_MAX_SECONDS` 仍可覆盖，运行时夹在 1..600） | `:210-211` | +3 |
| 3 | `MAX_DOWNLOAD_BYTES` 6 MiB -> **16 MiB**（300 s/128 kbps mp3 实测 4,801,140 B，旧上限直接卡死整曲） | `:216` | +1 |
| 4 | 新增话术常量 `PAUSED_ZH`（「先停在这儿了。想接着听就说「继续放」。」）/ `RESUMING_ZH` / `RESUME_GONE_ZH` | `:283-285` | +5 |
| 5 | `RESUME_ZH` 改成「现在没有可以接着放的曲子，想听什么直接说。」（**如实回答**，不做承诺） | `:307` | +1 |
| 6 | 从 `STOP_PATTERNS` 拆出 `PAUSE_PATTERNS`（「停一下 / 先停一下 / 暂停播放 / 暂停音乐 …」7 条归暂停） | `:501-509` | +6 |
| 7 | 新增 `_is_pause_request(raw) -> bool`（与 `_is_stop_request` 同构，排在它之后） | `:863` | +13 |
| 8 | `parse_request` 里 pause 分支排在 stop 分支**之前** + 否定守卫（`不要暂停` / `别暂停` ⇒ `return None`，交回角色 LLM） | `:773-780` | +6 |
| 9 | `_resume_context_active` 文档串与判据（有在途音乐，或最近一次音乐交互在 TTL 内） | `:954` | +5 |
| 10 | resume 分派把 `agent` 带进 `_handle_resume` | `:3441` | +1 |
| 11 | `req["kind"] == "pause"` ⇒ `_handle_pause(conn, text, state, agent, call)`，**排在 `client_id_or_none()` 之前**（播放中的暂停不需要重新查曲库） | `:3456` | +4 |
| 12 | `_supersede` 里加 `_drop_resume(state)`：停 / 换一首天然丢弃续播点与其母本（复用既有清理路径） | `:3470-3527` | +3 |
| 13 | `MusicReleaseWatch` 加 `self._music_paths: set = set()`（本回合所有段文件） | `:2350` 起 | +3 |
| 14 | `_file_stream` 遍历 `self._music_paths`（多段都算本回合的帧） | `:2494` 起 | 0 |
| 15 | `begin_release(path)` 记录当前段并清帧计数 | `:2542` | +6 |
| 16 | 新增 `add_music_path(self, path) -> None`（登记本回合的**又一个**段文件） | `:2579` | +12 |
| 17 | `_handle_stop` 的 playing 守卫与 `stop_counter` 递增（作废待播放结果） | `:4658` 起 | +4 |
| 18 | `_play_after_intro` 签名加 `turn=None, resume=None`（续播轮） | `:4154-4157` | +5 |
| 19 | `_play_after_intro` 头部变量改成母本 + 分段（`wav` / `raw` / `delivered` …） | `:4154` 起 | +7 |
| 20 | 母本路径 `<sid>.master.wav`（与 provider 读的段文件区分，删它不影响在播的段） | `:4231` | +1 |
| 21 | 台账行加分段键（`delivered` / `temp_file` / `segments` / `seg_ms` …） | `:4137`、`:4278` | +4 |
| 22 | 交付循环整段换成 `_delivery_round(...)` 调用（含 `CancelledError` 分支） | `:4148-4151` | -57 |
| 23 | 收尾 / `finally` 迁进核心块（母本删除、暂停保留、台账先写后清） | `:4154-4368` 内 | -5 |
| 24 | 新 `_handle_pause`（`:4456-4567`）与 `_handle_resume`（`:4570-4646`）整段替换旧 `_handle_resume` | `:4456-4646` | +154 |
| 25 | 插入 `blocks/B4-CORE.py.txt`（559 行，`:3672-4230`）：常量（`:3686-3721`）、WAV 切片（`_wav_layout` `:3723` / `_wav_header` `:3780` / `_write_wav_slice` `:3795`）、队列与状态（`_queued_ms` `:3827` / `_pause_requested` `:3855` / `_delivery_state` `:3863` / `_wait_for_room` `:3875`）、交付与续播（`_deliver_track` `:3899` / `_note_playback_end` `:4016` / `_resume_record` `:4054` / `_drop_resume` `:4076` / `_clear_pending_audio` `:4087` / `_delivery_round` `:4099` / `_resume_after_intro` `:4185`） | `:3672-4230` | +559 |
| 26 | **不动的**（生成器 `FREEZE[]` 13 条逐字锚点 + 独立核对 `FROZEN_TOKENS` 12 条对 110 行删除行逐条判，两条需求变更的删除行另行精确断言）：`GENERIC_TAGS`、空页补偿 `if _ is budget - 1:`、B3 的 `_conn_closed` 三处接线、`_strip_tail_particles`、`_bound`、`DEFAULT_DOWNLOAD_TIMEOUT = 12.0`、`JAMENDO_MIN_INTERVAL = 5.0`、`PROBE_MAX_WAIT = 5.0`、`_bounded_release_teardown`、`_watch_for`、`_arm_slow_notice`；B1 的 18 个话术常量、B2 的 14 步 | 冻结契约 | 0 |

总 diff：**+915 / -110**（净 +805 = 4813 - 4008，与上表逐行相加一致；24 个 hunk）。**上表的行号是第一版的**（第二版在观察层与核心块内增删了 77 行），第二版的落点见 §3.5 与 §7。

### 第二版修订（两处分段交付回归，容器探针实测发现）

第一版候选把交付从「一次性」改成「分段」时留下两处回归。容器探针矩阵第一轮实测：`b5-normal` 只放 **200 帧**（期望 500，且恰好 = seg0 100 帧 + seg4 100 帧），`b5-playing-switch` / `b5-race` 另报 `own FILE first frame unconfirmed`。逐条定位到机制：

- **回归 1：段文件被过早删除（丢音频）**。`SEG_KEEP_FILES = 3` 在交付循环里按数量修剪，`finally` 又无条件删掉 `seg_paths[:-1]`；两处的前提注释是「更早的段早被 provider 读完」。但 provider 是**懒读**：`core/providers/tts/base.py:267-277 audio_to_data_stream(..., callback=...)` 逐帧回调，文件内容是在帧被取走时才读的。夹具把 `sendAudio` 换成空转计数（`probes/_prove_dup_fix.py:255-261`）⇒ 队列没有背压，5 段在约 4 ms 内全部投出 ⇒ seg1..seg3 在 provider 读之前就已被删，线上只剩 seg0 + seg4 = 200 帧。**这不是夹具问题**：真机上只要 provider 读文件落后于模块投片，同样会丢段。
- **回归 2：release 看门狗漏 arm**。`_arm_release_watchdog(...)` 在 B4 重写交付路径时丢了调用（R12-FINAL 在单文件交付之后调，见 `prev/B1-PREV-R12FINAL.py:3544-3545`）⇒ `state["first_sent_for"]` 永远为 None，探针的「首帧确认」类断言（normal / race / `--require-recovery`）与帧数无关地必红。

修法（两处都在候选里，块文件同步改）：

- 段文件删除改成**由「读完」触发**：观察层新增 `release_after_read(self, path)`（`:2604`，登记待删）、`_unlink_when_read(self, tts_file)`（`:2620`，`os.unlink` + 从登记集合摘掉）、`pending_read_deletions(self)`（`:2637`，给套件/自查一个计数）；`_file_stream` 拆成外层（`try: return self._file_stream_inner(...)` / `finally: self._unlink_when_read(tts_file)`，`:2498`）与 `_file_stream_inner`（`:2507`，原体）。交付循环在每个段 `_put` **之前**登记（`:3958`），`finally` 只删「从未交给 provider」的切片，已交未读完的留给 `sweep()`。
- 首段投出后立即 arm 看门狗（`:3968`：`if watch is not None: _arm_release_watchdog(conn, state, gen, sid, watch, turn=turn)`，只 arm 一次）；`begin_release` 刚清过事件，等的必然是本回合首帧。

跟着改的三处（都留痕）：

- `blocks/TESTB4-MEDIA.py.txt`：C1 / C4 / C5 改成「交付期间一个段都不删 + 段都登记为待读删」，新增 **C6**（登记 → 读完才删；未登记的不删；`begin_release` 不清空挂起登记）与 **C7**（交付路径真的 arm 了看门狗，`first_sent_for` 落账）⇒ 媒体套件 24 例 / 188 项 → **26 例 / 212 项**。
- `evidence/b4_verify.py`：11 处常量/白名单跟着第二版更新（SHA / 字节 / 行数 / 两个 diff / `SEG_KEEP_FILES` 断言换成「没有数量旋钮」+ 四个新钩子存在性 / 新增行 838 → 915 / owner 白名单 +4 / 模块级允许区末段放宽到 `(3630, 3712)` / 媒体套件计数）；核对项 201 → **209**，`B4_VERIFY_CHECKS=209 FAILURES=0 B4_VERIFY_RESULT=PASS`。
- `make_command_candidate.py`：B4 钉死的 `B4_SHA` / `B4_BYTES` 改成 `56c155db…` / `248098` 后重生成 B5。

第二版与第一版的差异规模：候选 4736 → **4813** 行（+77），b3->b4 diff +838 → **+915** / -110（24 hunk）。


## 4 为什么（先看生产事实与实测，再动手）

- **上限 30 s 是设计上限，不是硬件限制**：旧代码 `DEFAULT_MAX_SECONDS = 30` / `HARD_MAX_SECONDS = 30`（env 也夹在 30 以内），而 `MAX_DOWNLOAD_BYTES = 6 * 1024 * 1024` 连 300 s 的源（4,801,140 B）都装不下 ⇒ 需求 §1.1 的整曲口径必须同时改这两处（不是「顺手放宽」）。
- **段间空档会原样变成可听停顿**（`evidence/PREFLIGHT-PAUSE-RESUME.md`，容器内、与生产同镜像）：6 s 段、100 帧/段，**提前入队 300 帧零空档**（Δp50 60.1 ms、最大 61.2 ms）；下一段迟到 30 ms ⇒ 出现 388.4 / 88.5 ms 两处空档，迟到 300 ms ⇒ 660.1 / 358.8 ms，迟到 1.5 s ⇒ 1861.3 / 1557.1 ms。机制：`core/utils/audioRateController.py:59-71` 只在「队列空 + 空档 >= interval_ms」时重基时钟，**绝不追赶** ⇒ 预取（默认 2 段、段长默认为段长的）是**硬约束**，不是优化。
- **同一 `sentence_id` 是框架硬约束**：`core/handle/sendAudioHandle.py:23-25` 遇到 `sentence_id != conn.sentence_id` 直接丢帧 ⇒ 分段必须同一 sid；也因此「暂停」只能靠 purge + `stop_sending()`/`reset()` 停声，不能靠换 sid 丢帧（那会把在播的整段也丢掉）。
- **`stop_sending()` 只 cancel 不清队列**（`audioRateController.py:181-190`）⇒ 生产的 `_purge_playing_audio` 必须 `stop_sending()` + `reset()` 成对；实测停手后 `frames_after_stop = 0`、`queue_after_reset = 0`、sender task 收尾（板端缓冲另算）。
- **成本口径**：300 s 源整曲转 24 kHz 单声道 wav 257 ms / 14,400,078 B；6 s 段框架解码 43.9 ms / 100 帧；50 次 ffmpeg `-ss/-t` 切片合计 3032 ms ⇒ 选「整曲转一次 + 字节切片」，不按段起 ffmpeg。
- **三分语义的落地**：暂停 = 记续播点（母本 + `offset_ms`）+ `_supersede` 时**不**清点；停止 / 换一首 = 走 `_supersede`（内含新增的 `_drop_resume`）⇒ 续播点与母本一起丢。续播点的偏移 = `pushed_ms - 在途 - 500 ms`，**宁可多放回 0.5 s，也不跳过没听到的部分**（`PURGE_MARGIN_MS = 500`）。
- **保守性**：只有母本还在、且暂停记录未过期（`_resume_record(require_file=True)`）才建续播点；记录没了 / 母本被清 / 过期 ⇒ 按实话说（`RESUME_ZH` / `RESUME_GONE_ZH`），**绝不假装在放**；`AITOY_MUSIC_MAX_SECONDS=30` 可把时长口径即时拉回旧行为（不动代码）。
- **真缺陷（本批离线套件抓到、已修）**：`_deliver_track` 的 `finally` 原先**先清 `state["music"]` 再写台账**，于是 `completed`/`superseded`/`failed` 三种收尾的 `playback_end` 行全部丢失（只有 `paused` 因不清空而幸存）。已改成**先写台账、后清空**（`:3928-3936`，并在源码里写了注释说明顺序要求）。

## 5 离线证据（真实退出码）

| 装置 | 结果 | 证据文件 |
| --- | --- | --- |
| `tests/test_b4_offline.py`（R12-FINAL 基础离线套件，CAND 指 B4） | `CHECKS=148 FAILURES=0 RESULT=PASS`，RC=0 | `evidence/b4-offline-suite.txt` |
| `tests/test_b4_tags.py`（B2 校准套件 541 项；含需求变更补丁，见下） | `B4_TAG_CHECKS=541 FAILURES=0 TAGS_RESULT=PASS`，RC=0 | `evidence/b4-tags-suite.txt` |
| `tests/test_b4_close.py`（B3 的 close 语义套件，CAND 指 B4，验证 B4 没把 B3 的修复碰掉） | `B4_CLOSE_CHECKS=28 FAILURES=0 CLOSE_RESULT=PASS`，RC=0 | `evidence/b4-close-suite.txt` |
| `tests/test_b4_media.py`（**本项新增**：26 例 / 212 项） | `B4_MEDIA_CHECKS=212 FAILURES=0 MEDIA_RESULT=PASS`，RC=0 | `evidence/b4-media-suite.txt` |
| `evidence/b4_verify.py`（**独立核对 209 项**，不复用上面四套断言） | `B4_VERIFY_CHECKS=209 FAILURES=0 B4_VERIFY_RESULT=PASS`，RC=0 | `evidence/b4-verify.txt` |

驱动 runner：`evidence/_run_b4_suites.py`（末行 `SUITES=4 FAILED_RC=0`）、`evidence/_run_b4_verify.py`（末行 `B4_VERIFY_EVIDENCE_WRITTEN=b4-verify.txt bytes=55`）。
候选里的两大块由 block 文件原样落盘（独立核对用 `in SRC` 逐字节断言）：`blocks/B4-CORE.py.txt`（559 行 = 候选 `:3672-4230`）、`blocks/B4-HANDLERS.py.txt`（191 行，新 `_handle_pause`/`_handle_resume` = 候选 `:4533-4723`）。

### 需求变更导致的断言更新（如实记，不是弱化）

`blocks/TESTB2-TAGS.py.txt`（B2/B3/B4 共用）**一个字节没动**；生成器派生 `tests/test_b4_tags.py` 时共 4 处替换：候选路径、`import`、标签名、以及**上限断言** —— 旧断言「`DEFAULT_MAX_SECONDS = 30` 且 `HARD_MAX_SECONDS = 30`（30s 上限未动）」改成「`DEFAULT_MAX_SECONDS = 300` 且 `HARD_MAX_SECONDS = 600`（按 B4 需求变更）」，并附两行注释说明这是跟着需求变更改断言、两边都判得动。补丁前快照 `prev/test_b4_tags.pre-cap.py`（sha `ce79969ebe7139dffdfc4be021d78cdcdbe37d06a580c9afcd3f91edd9eef918`）；`git diff --no-index` 实测**只有 1 个 hunk**（`tests/test_b4_tags.py:293-296`，4 insertions / 2 deletions）。

### 新增单测覆盖（`tests/test_b4_media.py`，26 例 / 212 项）

- A 组 WAV 几何：`_wav_layout`（44 字节头、96000 字节、3000 ms）、`_write_wav_slice`（内容与 0 / 1000 / 2500 ms 起点、负起点夹 0、截断源重写头、非 wav 拒绝、空切片只写 44 字节头）。
- B 组队列与状态：`_queued_ms` / `_pause_requested` / `_delivery_state`。
- C 组 `_deliver_track` 真交付（2 s 段 × 3 段母本）：completed、暂停、superseded、`offset=1500` 续播、注入 `CancelledError`；第二版加 **C6** 读完才删 / 未登记不删、**C7** 交付路径真 arm 看门狗（`first_sent_for` 落账）。
- D 组 `_handle_pause` / `_handle_resume`（补丁隔离 `_open_reply` / `_say` / `_bounded_stop` / `_arm_settle_watchdog` / `_play_after_intro`）：暂停留点、过期清母本、无记录时如实说。
- E 组判句与 `_resume_context_active`；F 组 `_note_playback_end` 幂等 / `_resume_record` TTL / `_drop_resume` / `_clear_pending_audio`。
- G 组接线守卫（`inspect.getsource`）：pause 分派在 `client_id_or_none()` 之前、`_drop_resume(state)` 在 `_supersede` 里、`resume=record`、三条话术常量在位。

### 独立核对的覆盖（`evidence/b4_verify.py`，201 项）

- A 产物（SHA / 字节 / 行数 / LF / `compile` / AST）；B 常量（30->300、硬 600、16 MiB、`PURGE_MARGIN_MS=500`、`PAUSE_ACK_BOUND=2.0`、`DEFAULT_RESUME_TTL=600` 等；第二版把 `SEG_KEEP_FILES` 断言换成「段文件不再有数量旋钮」+ 四个新钩子的存在性断言）；C 运行时夹取（段 2..30 s、预取 <= 8、TTL <= 3600 s）。
- D 结构与顺序（`_handle_resume` 先摘续播点再 `_supersede`；`finally` 先台账后清空；AST 参数名）；E 判句拆分（pause / stop 两表互斥与否定守卫）；F WAV 行为；G 续播点与 TTL；H 台账前提。
- I diff 范围：函数 owner 白名单 + 模块级允许区，**删除行恰为三条常量**（两个 30 s 上限 + 6 MiB）；第二版白名单加 `_file_stream_inner` / `_unlink_when_read` / `pending_read_deletions` / `release_after_read`，模块级允许区末段放宽到 `(3630, 3712)`（常量块因观察层变长整体下移）；J 派生文件（只有基础套件写候选路径，其余三套 `import test_b4_offline as st`；`tests/test_b3_tags.py` 的旧 30 s 断言仍在 = B3 基线未动）；K 无降级标记；L 四份证据文件 + 17 行清单逐行核对哈希与字节。

核对脚本自身的两处修正（B5 期间发现，已回改 B4 并重跑；候选与两个 diff 的 SHA 一个字节没变）：

- `evidence/b4_verify.py:481` 的 hunk 正则**过度转义**（写成了双反斜杠的 `\\d`），于是 I 组的「新增行 owner 白名单」与「模块级允许区」两项**空转通过**（`newno` 恒为 None ⇒ 循环体一次都没进）。已改回单个反斜杠；修好后这两项真的跑了：24 个 hunk、+915 行全部落在 owner 白名单内。
- 修好后立刻暴露第三项断言过窄：需求变更的三行（`:210 DEFAULT_MAX_SECONDS = 300`、`:211 HARD_MAX_SECONDS = 600`、`:216 MAX_DOWNLOAD_BYTES = 16 * 1024 * 1024`）本来就该新增。已改成逐行显式放行**这三行**，其余模块级新增一个字节都不许动（新增 4 项断言 ⇒ 197 → 201）。
- 顺序铁律重申：核对脚本自身的 SHA 也在 `SHA256SUMS-B4.txt` 里，改完必须**重跑生成器刷新那一行**，再重跑核对 —— `B4_VERIFY_CHECKS=201 FAILURES=0 B4_VERIFY_RESULT=PASS`，RC=0。

## 6 容器门禁证据（gate 1 九套 + gate 2 十六例，全绿）

真实运行（2026-10-15，主机 `ecs-user@8.138.210.26`，容器 `xiaozhi-esp32-server`；驱动脚本 `tasks/_host_b4b5_gate1.sh`、`tasks/_host_b4b5_gate2.sh`、`tasks/_host_b4b5_pull.sh`）：

- **staging**：候选 `56c155db…`（B4）、`4c66bb94…`（B5）、`96ddf454…`（R12-FINAL 对照）、九套件、四份探针在宿主与容器内的 SHA 与本地逐字节一致。
- **gate 1（容器内九套离线装置，python3.10.21）**：B5 五套（148 / 541 / 28 / 212 / 264 项）与 B4 四套（148 / 541 / 28 / 212 项）**全部 rc=0、失败 0**，计数与本地完全一致。
- **gate 2（十六例边界探针，短界，全部 rc=0）**：boundary 六例（B5/B4 各 close-inflight、cross-playing 3 轮 `--require-recovery`、stop、normal）+ layer2 六例（race / never-finish / late-first / normal-lateeos）+ entry 四例（never-finish 第 2 轮故障、stop、late-first）。第二版修复前红的 `playing-switch` / `normal` / `race` 三类断言本轮全绿：`STRICT_RECOVERY_RESULT … "file_ws": 500, "subtitles": 1, "first_sent_for": <本回合 sid>`（`b4-playing-switch`、`b4-entry-fault`、`b5-playing-switch`、`b5-entry-fault`、`b5-entry-late-first`）；停止用例 `STOP_RESULT … playing=false` + `STOP_SENTENCE spoken=true bounded_failure=false`；never-finish 用例按设计打有界 `release watchdog timeout … bound=20.0s released=False`。
- **只读生产**：跑前跑后 `sha256sum /opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` 都是 `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（一次没写）；无真实 Jamendo / TTS / ASR / LLM 诊断轮。
- 完整证据：`evidence/b4b5-container-gate.txt`（staging SHA + 逐例关键行 + 退出表）、`evidence/b4b5-container-matrix.exit.txt`、`evidence/b4b5-container-suites.exit.txt`；原始输出 tarball `786d26e1a4982b65cc9e7d2c05321fb40aa5e633863e148b9c0d4761d59868b1`（750697 B，31 个文件）。

边界（如实）：证据只到 WS 发送层 —— **不证明板端何时出声**，也不构成「播放中能否听见口令」的结论；`normal` 类用例的 500 帧只说明「候选把整曲 5 段都送上了 WS」，不等于「用户听完整曲」。
## 7 diff 与 SHA

- `evidence/b3-to-b4.diff` = `7454522adc31936101f7cdfc82843ab411fd974495de3dfa75efba62c1d2a671`（65794 B，+915 / -110，24 hunk）—— 基线是 B3 候选 `e6400cbf…`
- `evidence/r12final-to-b4.diff` = `ba6dff8aca4e212d6ee5a73fa73fd264fa0a7606a5e48fcaf4c097e46fd141b7`（95533 B）—— 部署评审用（直接对比线上 R12-FINAL）
- `SHA256SUMS-B4.txt`：**17 行** —— 生成器产物 15 件（候选、prev、两个 diff、四套测试、suites runner、B3 候选、三套 B3 测试、B2 校准套件、R12-FINAL）+ 核对装置 2 件（`evidence/_run_b4_verify.py`、`evidence/b4_verify.py`）。B3 的清单只收了 runner；B4 把 check 脚本也收了进来，于是 `b4_verify.py` 会连自己的哈希一起校验 —— **改过核对脚本必须重跑生成器**（生成器已把这两件写进 `entries`，会自己刷新该行）。

## 8 回滚口径

- 本项**未部署**，无需回滚。
- 若日后部署后要回滚：单文件替换回 `prev/B4-PREV-B3CLOSE.py`（= B3 候选；部署前先把线上模块备份到 `/opt/xiaozhi/backup/`），只 recreate voice 容器，核对宿主 / 容器内 SHA；compose、env、挂载、gain 一律不动。
- **即时回退时长口径**（不动代码）：`AITOY_MUSIC_MAX_SECONDS=30`。分段与暂停另有 env 旋钮：`AITOY_MUSIC_SEGMENT_SECONDS`（夹在 2..30 s）、`AITOY_MUSIC_PREFETCH_SEGMENTS`（<= 8）、`AITOY_MUSIC_RESUME_TTL`（<= 3600 s）。

## 9 已知限制（如实，不硬凑）

- **板端听感未验**（见 §6）：容器门禁已在真容器里把交付 / 暂停 / 续播 / 停止 / 换代 / 有界收尾跑通（十六例全绿），但证据只到 WS 发送层 —— 板端 jitter buffer、自播残留与「停在中途」的实际听感仍未验；三语口令（B5）与板端收音相关的结论更谈不上。
- 暂停点的误差只有设计口径与组件实测：`offset_ms = pushed_ms - 在途 - 500 ms`，**板端 jitter buffer 与 AEC 自播残留不在本机可控范围**（设计 §7 列的三项待真机量）。
- 板端没有任何 `pause/resume` 原语（方案 B 本批不做）：停声靠 purge + `stop_sending()`/`reset()`，板端播放器缓冲里的残留可能比云端慢一点才停 —— **真机听感待验**（这也是误差不达标时的升级路径）。
- 英文口令（stop / go on / next）与三语话术**未做**：`parse_request` 仍只对 `language == "zh"` 生效（设计 §3.5 的英文部分留给 §5 口令体系）。
- 段文件删除口径（第二版改）：不再有 `SEG_KEEP_FILES` 这类数量旋钮 —— 交给 provider 的段在**读完那一刻**由观察层删（`release_after_read` / `_unlink_when_read`），从没交给 provider 的切片在交付 `finally` 里删，始终没被读完的（回合被换代丢掉）留给 `sweep()` 按 mtime 兜底（1 h）。有界，但**不是**立刻回收。
- 续播只支持「最近一次暂停」：连按两次暂停会覆盖前一个续播点（偏移单调不减，取最后一次，符合设计 §3.6 的边界行）。
- 进程被强杀时母本可能留在 `<tts.output_file>/aitoy-music/`（正常路径都会删：completed / failed / 停止 / 换一首 / 断线 / 续播点过期）。

## 10 本单剩余

大项 4/5（暂停续播 + 完整播放）：候选、四套离线装置、独立核对、**容器门禁（gate 1 九套 + gate 2 十六例）全绿** ✅ 本项完成（证据 `evidence/b4b5-container-gate.txt`）。剩余：按负责人 2026-10-15「独立核对后」单 §3 增补**新媒体路径**探针（>30 s 多段连续播放 / 暂停保偏移 / 同曲续播不重选 / 彻底停止清续播点 / 换曲 / 曲终只收尾 / producer 背压实测），并给固件侧清单与统一真机操作单 ⇒ 之后才做**唯一一次**真机试听（总单 §3）。本批**不部署**下一版。
