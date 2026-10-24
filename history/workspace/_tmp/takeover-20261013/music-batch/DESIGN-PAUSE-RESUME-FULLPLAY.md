# 大项 §2-4 / §2-5 实施方案：暂停·续播 + 完整播放（供确认；未动生产）

对象：`music-batch/code/aitoy_music_route.B3-CLOSE.py`（本批底子）与现役 `music-merge-final/code/aitoy_music_route.R12-FINAL.py`（`96ddf454…`，线上在跑）。
本文只出方案与需求变更成文，不写代码、不改生产。

量测：实现前四项量测已完成三项，装置与数字见 `music-batch/evidence/PREFLIGHT-PAUSE-RESUME.md`（生产同版本容器内只读实测，生产 sha `96ddf454…` 跑前跑后未变）。本文 §3 里的成本/时延/空档数字已按实测回填，未实测的项在 §7 明确标注。

## 0. 一句话
把「音乐 = 一条整曲 wav 一次性交给框架、30 秒截止、停止即丢弃」改成「**分段流式交付 + 静默暂停可续播 + 整曲播完**」：云端侧零固件依赖，板端只需配合 §5-2 的播放期收音/回声问题（另列清单）。

## 1. 需求变更成文（请负责人确认这 6 条）
1. **时长上限**：`HARD_MAX_SECONDS` 由 30 s 改为整曲口径 —— 单曲上限 `AITOY_MUSIC_MAX_SECONDS` 默认 **300 s**、硬上限 **600 s**（Jamendo 常见曲长 3–5 分钟）；下载上限与超时随之调整（§3.4）。
2. **三分语义**（替换今天「停/暂停不分」）：**停** = 停声且丢弃续播点；**暂停** = 停在中途且保留续播点；**换一首** = 停当前 + 新查询。
3. **「继续放/接着放」**：有未过期暂停记录时**真的续播**；没有记录时保持今天的如实回答（绝不假装在放）。
4. **暂停有效期**：默认 TTL **600 s**；过期后「继续放」如实说「刚才那首已经过去了，想听再点一首」。
5. **归词确认**：「停一下 / 先停一下」归 **暂停**（语义可续），「停止播放 / 别放了 / 不听了 / 关掉音乐」归 **停**（丢弃续播点）。今天这两类都在 `STOP_PATTERNS`（`code/aitoy_music_route.B3-CLOSE.py:477-480`）里同义处理，本次要拆开。
6. **收尾**：整曲播完**不说话**（自然收尾），台账记 `actual_seconds` 与 `ended_reason ∈ {completed, stopped, paused, failed}`；若负责人想要一句结束语，加开关默认关。

## 2. 现状链路（已核对事实 + 行号，方案全部建立在这些事实之上）
- **交付**：往 `conn.tts.tts_text_queue` 放一条 `TTSMessageDTO(sentence_type=SentenceType.MIDDLE, content_type=ContentType.FILE, content_file=<wav>)`（模块头 `code/aitoy_music_route.B3-CLOSE.py:34-37`）；框架 `core/providers/tts/base.py:393-399` → `_process_audio_file_stream` → `audio_to_opus_data_stream`。opus 参数 24000/单声道/16bit/60ms 由框架负责（`base.py:307-313`、`core/handle/sendAudioHandle.py:16`）。
- **节拍与缓冲**：已交付的帧由 play 线程按 60 ms 间隔灌进 `conn.audio_rate_controller`（`_purge_playing_audio` 文档串，模块 `:2889-2896`）；设备侧预缓冲 `PRE_BUFFER_COUNT = 5`（= 300 ms，`core/handle/sendAudioHandle.py:17`）。
- **sid 即丢弃规则**：`sendAudioMessage` 开头 `if sentence_id is not None and sentence_id != conn.sentence_id: return`（`sendAudioHandle.py:23-25`）⇒ 轮换 sid 就能让旧音频作废；这也是续播必须**换新 sid** 的依据。
- **现役停止三步**：① `_purge_playing_audio`（模块 `:2887-2926`）= `rc.stop_sending()` + `rc.reset()`，因为 `clear_queues()` 清不到 controller 内部队列（round12 实测：不做这步 stop 后旧音乐还放 **7.9 s/133 帧**）；② `_bounded_stop`（`:2929-2962`）= 有界 `send_tts_message(conn,"stop",None)`，超时改直发 `{"type":"tts","state":"stop"}`；③ sid 轮换 + `clear_queues()`（`core/handle/abortHandle.py:9-19`、`core/connection.py:1686-1697`）。
- **文件生命周期**：框架在**流完后**删掉交付文件（`base.py:541-547`，条件 `delete_audio_file` 且文件在 `output_file` 下）⇒ 暂停后要续播，模块必须**自己留母本**，交给框架的只能是每段副本。
- **现状硬上限**：`trim_to_wav` 的 `-t min(seconds, HARD_MAX_SECONDS)`（`:1835`）、`HARD_MAX_SECONDS = 30`（`:194`）、`max_seconds()` 夹到 30（`:3810-3813`），`DEFAULT_MAX_SECONDS = 30`（`:193`）；下载 `MAX_DOWNLOAD_BYTES = 6 MiB`（`:198`）、`DEFAULT_DOWNLOAD_TIMEOUT = 12.0`（`:197`）。
- **现状口令**：`STOP_PATTERNS`（`:477-480`）含「暂停音乐/暂停播放」（今天 = 停，无续播；「暂停」单独**不在**表里，`_is_stop_request` `:821-824` 是整句/后缀匹配）；`NEXT_PATTERNS`（`:481-483`）；续播侧只有「如实拒绝」：`RESUME_PATTERNS`（`:871-874`）、`RESUME_CONTEXT_TTL = 300.0`（`:870`）、`_is_resume_request`（`:882-902`）、拒绝实现（`:3887+`）。`parse_request` 只做中文：`language != "zh" → None`（`:739-740`）。
- **帧计数现成**：交付期每帧都过模块包装（`_note_file_frame_bytes` `:2497`、`_note_first_file_frame` `:2508`）⇒ 已发时长 = 帧数 × 60 ms，可直接用作续播偏移。

## 3. 方案 A（推荐：云端实现，零固件改动）

### 3.1 分段流式交付（同时解决「完整播放」与「停得准」）
- 下载**一次**到模块自管目录、**转成一条整曲 wav 母本**（`<tts.output_file>/aitoy-music/<track_id>.wav`，24 kHz/16bit/单声道；实测一次 ffmpeg 把 300 s 源转完只用 **256.9 ms**、母本 14,400,078 B）；交付段 = 该母本的**字节切片**（6 s = 288,078 B），gain 滤镜在转母本那一次施加。
- 为什么不每段起一次 ffmpeg：实测 50 次 `-ss/-t` 切片合计 **3032.4 ms**（单次 p50 60.0 ms），而整曲只转一次只要 257 ms ⇒ 快一个量级、且不产生 50 次进程创建。
- 交付节奏：先交前 **2 段**打底，之后每段在「当前段播到一半」时切片下一段（单段成本 = 切片 ~ms 级 + 框架解码 **43.9 ms/100 帧**，合计 ≈ 50 ms，占 6 s 播放时间的 **0.8%**）。
- **预取是硬约束（实测）**：同一 sid 连续入队、每段在上一段排空前入队时，300 帧 Δp50 = 60.1 ms、Δmax = 61.2 ms、**零个 >80 ms 空档**；一旦让 controller 队列排空，每个边界就多出 **88–388 ms** 可听停顿，并随迟到量增长（迟到 300 ms ⇒ 660/359 ms；迟到 1.5 s ⇒ 1861/1557 ms）。机制查实：`add_audio` 仅在「队列空 + 空档 ≥ 1 帧」时重基时钟（`core/utils/audioRateController.py:59-71`）⇒ **空档原样变成听感空档、绝不追赶**。
- 每段一条 `ContentType.FILE` 消息、**同一 sid** 顺序入队（换 sid 会丢帧，见 §2）。
- 为什么不用「一条整曲 wav」：4 分钟 24 kHz/16bit 单声道 ≈ 11.5 MB wav，全量交给框架后**云端再也管不到播到哪里**，只能靠 controller/设备清队；分段把「停在哪、从哪续」变成云端可控量。
- 段长权衡：段越短 → 停得越准、但切片次数越多（实测每次切片+解码 ≈ 50 ms，3 分钟曲 30 段合计 ≈ 1.5 s CPU，摊在 180 s 播放期里）；6 s 是「停的精度（≤ 段内位置）」与「调用次数/CPU」的折中，若真机对空档敏感可把段长加到 10–12 s（预取余量更充裕）。

### 3.2 暂停（静默，不换话术）
1. 触发：新 kind `pause`，在路由层短路（不进 LLM、不产生闲聊 TTS）。
2. 记录：`paused = {track_id, offset_ms, sid, master_path, license, query, at}`（放 `state`，随连接生命周期）。
3. 动作：`_purge_playing_audio` → `_bounded_stop`（设备侧 `tts stop`，丢弃设备已缓冲的 ~300 ms）→ 轮换 sid。
   实测（容器内真 `AudioRateController`，播放 2.0 s 时停）：`stop_sending()` + `reset()` 之后 **0 帧**再发出（`frames_after_stop=0`、`queue_after_reset=0`），云侧停止是瞬时的、无残留帧；听感上的「停→真静音」只受**板端缓冲**限制（云端预缓冲 5 帧 = 300 ms 已实测，板端 jitter buffer 待真机量，见 §7）。
4. 说话：**不说**（唯一例外：设备侧 stop 未确认时按现役口径记一条诊断，绝不写「已暂停」当作已证实）。
5. 偏移：`offset_ms = frames_sent × 60 − 300（预缓冲）− 200（余量）`，下限 0。

### 3.3 续播
- 触发：新 kind `resume`；命中且暂停记录未过期、母本还在 ⇒ 新 sid + 从 `offset_ms` 起继续按 §3.1 交付到曲终。
- 记录不存在 / 已过期 / 母本已清 ⇒ 保持今天的如实回答（`:3887+`），不提「我在放」。
- 已在播放时收到「继续放」⇒ 不重起播放（避免重复），按 §1.3 口径一句最短确认。

### 3.4 完整播放：上限、带宽、版权、收尾
- 上限（§1.1）：母本按整曲下载，`MAX_DOWNLOAD_BYTES` 6 MiB → **16 MiB**（实测 300 s/128 kbps mp3 = 4,801,140 B，16 MiB 留足余量）；超时 `max(12, 曲长/4)` 秒（300 s 曲 ≈ 75 s 上限）；超过 600 s 的曲子按上限截断并在台账记 `truncated=True`。
- 收尾：最后一段交完后**不说话**；`state` 记 `total_frames / delivered_ms`；台账每首一行（现役字段 + `actual_seconds`、`ended_reason`、`truncated`）。
- 版权/带宽边界不变（模块头 `:60-64`）：仍然现取直链、不缓存音频、不做离线资源包；段文件流完即删、母本在停止/结束/断线时删。
- 长曲对现役机制的影响（**需装置复核**）：`DEFAULT_RELEASE_BOUND = 20 s`（`:2233`）只等首帧，不受曲长影响；但 `_bounded_stop` 的 `DEFAULT_STOP_BOUND = 5 s`（`:2237`，其内部 `_wait_for_audio_completion` 会等播放排空）在长曲下要复核是否总落到 raw-json 兜底。

### 3.5 口令词形（本方案配套；§5 会另出细表）
- `pause`：暂停 / 暂停播放 / 暂停音乐 / 先暂停 / 停一下 / 先停一下 / 停一会儿。
- `stop`（丢弃续播点）：今天 `STOP_PATTERNS` 的其余项（停止播放 / 停止音乐 / 别放了 / 不要放了 / 关掉音乐 / 关掉歌 / 不听了 / 别播了 …）。
- `resume`：今天 `RESUME_PATTERNS`（`:871-874`）+「继续 / 接着 / 接着来 / 继续听」。
- `next`：今天 `NEXT_PATTERNS`（`:481-483`）+「下一曲 / 换一首歌」。
- 英文 `stop` / `go on` / `next` 与中文同权（§5 要求）：`parse_request` 现在 `language != "zh" → None`（`:739-740`），需要放行 `en` 并加三张英文表；西语按灯控现行规则（复用英文口令）或随 es 批，建议见 §5。

### 3.6 边界矩阵（实现与验证都按这张表）
| 场景 | 期望行为 |
| --- | --- |
| 暂停 → 续播 | 从停处续上，不重复、不跳段（目标误差 ≤ 1 s） |
| 暂停 → 过期后继续 | 如实说「已经过去了」+ 清记录与母本，不假装在放 |
| 暂停 → 断线 | 连接关闭（`stop_event`）⇒ 清记录与母本；**不再新起下载**（B3 已保证下载前判活） |
| 暂停 → 换轮（说了别的） | 记录保留（TTL 内可续），当前不播、不抢答 |
| 播放中 → 停 | 与今天一致：停声 + 丢弃续播点 + 清母本 |
| 播放中 → 换一首 | 停当前 + 新查询（现役 next 分支，复核段机制下同样干净） |
| 播放中 → 再点一首 | 与 next 同口径（停旧起新），需负责人确认 |
| 暂停落在下载期 | 取消下载（B3 判活）+ 记「已取消」，不产生续播点 |
| 暂停落在引导语期 | 不交付音乐（现役 intro 门 `:3694-3713` 同口径）+ 记「未开始」 |
| 连续暂停两次 | offset 取最后一次（单调不减），不重复计 |
| 曲终 | 台账 `completed`；不追加话术 |
| 设备侧 stop 未确认 | 如实诊断，不写「已暂停」；记录仍保留，续播按 offset 继续 |

### 3.7 方案 B（备选，需板端）
板端提供 `audio pause/resume` 原语（本地缓冲保留，真正无缝、零段间空档）⇒ 需要 esp-spot 固件改动，本批**不做**；作为「真机试听对段间空档或续播误差不满意」时的升级路径，板侧交互见 §5。

## 4. 验证计划（与现役证据口径一致）
1. **离线**：新增 `tests/test_b4_pause.py`（判句 kind 三/四类与否定式、offset 计算（帧数×60−缓冲−余量、下限 0）、TTL 过期、母本生命周期、分段切片命令与最后一段边界、台账字段、话术不含承诺）——纯离线假件、真实退出码。
2. **容器装置**：给 `probe_boundary_events_v2.py` 加两个 mode：`pause-resume`（暂停后 200 ms 内不再下发帧、无新下载、offset 记账、续播后帧继续增长）与 `full-play`（帧数 ≈ 曲长/60、段间空档 ≤ 阈值、曲终收尾事件）；同一夹具跑 B4 与 R12-FINAL 对照（对照应红：今天没有 pause 能力）。
3. **真机**：试听单 ④（暂停→继续）与 ⑨（播放中口令三连），一次性试听里一起做。

## 5. 板端单列清单（§5-2，交板侧协同）
1. 播放期收音：AFE/唤醒在音乐播放期间保持可唤醒、可识别；核查 10-14 记录的「播放期收音关闭」哪些是必要防护、哪些可放开，给结论与最小改动。
2. AEC/自播参考消除：音乐自播不得触发唤醒，也不得压掉用户口令。
3. 方案 B 评估（仅当方案 A 的空档/误差不达标）：`audio pause/resume` 原语的固件代价。

## 6. 风险与回滚
- 段间空档/断续（最大风险）：预取 2 段 + 装置里实测空档；不达标则调段长或转方案 B。
- 长曲下载失败/超时：仍按现役「失败短而实、不承诺」处理；分段不改变失败口径。
- 队列压力：分段让单次交付体积更小（6 s ≈ 288 KB wav），controller 仍按 60 ms 消费。
- 回滚：单文件替换回上一版 + 只 recreate voice（现役口径）；`AITOY_MUSIC_MAX_SECONDS=30` 可把时长口径即时拉回旧行为。

## 7. 实现前量测（2026-10-15 容器内只读实测；原始输出 `music-batch/evidence/preflight-out.txt`，装置与解释 `music-batch/evidence/PREFLIGHT-PAUSE-RESUME.md`）
| # | 问题 | 实测结论 |
| --- | --- | --- |
| 1 | 设备侧 `tts stop` → 真静音时延 | 云侧已量：停后 **0 帧**再发出、`stop_sending()` 非阻塞、`reset()` 清空（队列里 961 帧 ≈ 57.66 s 全丢）⇒ 静音时延由**板端缓冲**决定。云端 5 帧预缓冲 = 300 ms 已实测；**板端 jitter buffer 仍需真机量** |
| 2 | 同一 sid 连续 FILE 的段间空档 | 提前入队 = **零空档**（Δp50 60.1 ms / Δmax 61.2 ms，300 帧）；排空一次 = 每个边界多 **88–388 ms** 停顿，随迟到量增长（300 ms ⇒ 660/359；1.5 s ⇒ 1861/1557）⇒ 预取是硬约束 |
| 3 | 5 分钟曲的分段成本/内存 | 整曲转 wav 一次 256.9 ms、母本 14.4 MB；每段 切片 ~ms + 框架解码 43.9 ms；进程峰值 RSS 65.8 MB；controller 队列深度 = 1 段（帧仅数十字节）⇒ **整曲 wav 一次 + 字节切片**，不要每段起 ffmpeg（50 次 = 3032.4 ms） |
| 4 | 交付期 `_bounded_stop` 是否落到 raw-json 兜底 | 未单独量；23 例容器矩阵（`music-batch/evidence/b3-container-gate.txt`）里 stop 路径全绿，兜底分支由离线套件覆盖 |
| 5 | 「播放中口令」的收音/识别 | 容器只能验云端判句（离线判句矩阵）；板端体验留真机（§5 清单与试听 ⑨） |

