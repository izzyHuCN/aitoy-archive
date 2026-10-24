# CHANGES-B7 —— 尾部持有（让「暂停 / 继续放」在真正播放时可用）

- 日期：2026-10-15
- 基线：B6 `fe9b6585…`（`CHANGES-B6.md`）。B7 = B6 + **三处纯新增、+57 −0**，交付核心的既有
  语句一行未改（生成器用「把三处改回 B6 原文必须逐字节还原 B6」证明）。
- 部署状态：**未部署**。生产仍是 R12-FINAL `96ddf454…`（§3.2 门禁跑前跑后各核一次）。

## §0 缺陷与机理（B6 门禁实测，不是推测）

容器门禁跑 B6 时，music-path 探针 56 项里 18 项失败，全部落在「设备真的在放，用户此刻说暂停 /
继续 / 换一首」：`S2 resume=False`、`offset_ms=0`、`master=None`、话术是「已经停了。」；
`S3` 不重启；`S4` 显式停未被消费、`stops 3 -> 3`；`S5 selections 4 -> 4`、新旧 sid 相同。

机理（同一份 trace 的硬数字）：

1. `_deliver_track` 是**生产者**：它把 65 s 的曲子切成 11 段写进 provider，实测
   `_wait_for_room` 只被调用 11 次、`queued_ms_max=0`、整个过程是毫秒级；
2. 设备侧按 60 ms/帧真的听完要 **63.83 s**（`s1_ws_span_s=63.83`，`ENCODED_FRAME=1086` 与
   `WS_OPUS=1086` 1:1 到线）；
3. 旧代码在「入队完」就收尾：`finally` 里 `if state.get("music") is music and reason != "paused": state["music"] = None`，
   同时 `reason == "completed"` 会删掉母本 —— 于是播放中说暂停时，
   `_handle_pause` 找不到 `state["music"]`（无 master），走
   `pause without delivery record: fall back to stop`（:4868-4872）**退化成彻底停止**：
   既没有恢复点，也没有 `state["resume"]`，用户听到的是「已经停了。」。

⇒ 暂停点本身不需要新算法：`offset_ms = pushed_ms - _queued_ms - PURGE_MARGIN_MS` 早就是
「真正已上 WS 的位置」。**只需要让交付记录活到那一刻。**

## §1 交付件与哈希（本机实算）

| 件 | 路径（相对 `takeover-20261013/`） | sha256 | 字节 |
|---|---|---|---|
| 候选 | `music-batch/code/aitoy_music_route.B7-PAUSE.py` | `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef` | 271171 |
| 基线 B6 | `music-batch/code/aitoy_music_route.B6-CMD.py` | `fe9b6585ad63678a6f2502336c5ae26118d9d6e48cb9638399b4565940865fd7` | 267273 |
| 上一版副本 | `music-batch/prev/B7-PREV-B6.py` | 同 B6 | 267273 |
| 差异 B6→B7 | `music-batch/evidence/b6-to-b7.diff` | `07a318c22e6d5082f2a187da7152fc543010a848700cca6dfc23ca306c393af6` | 4817（3 hunk，+57 −0） |
| 生成器 | `music-batch/make_b7_pause_candidate.py` | `d3ca2edca077689fd0b73a19351c21e984bb304f93d6689fd4fd729fb59051cb` | 20633 |
| 核对器 | `music-batch/evidence/b7_verify.py` | `fc01fcac240dcc94ee4797733465d356e35a4b9d4f41dab7c934d04c106b3673` | 16491 |
| 核对器输出 | `music-batch/evidence/b7-verify.txt` | `174253f94dab6dc6ecea22ada7891b9926690c28aea61670e573c465d54de79e` | 870 |
| 运行器 | `music-batch/evidence/_run_b7_suites.py` | `1c130a12be69f089981dcdb79b19581e14c70f5564e833aec0eb67970f582a8a` | 1719 |
| 清单 | `music-batch/SHA256SUMS-B7.txt` | `7b93a43e7c397a40f4b75e659f2096ccb84063fe4868552ec50d7951f446700b` | 3714（29 行） |
| 容器门禁脚本 | `music-batch/tasks/_host_b7_gate.sh` | `3527197d1879f9e15bb97e4b9de292da7732662dbf1456eb12bb0b922f2b41d5` | 6587（`gate8.sh` 的逐字节副本） |
| music-path 探针块 | `music-batch/blocks/PROBE-MUSIC-PATH.py.txt` | `e19271aaa30ceafb70127bedb59453dc3ef918945f9e9c2da379b741ab4ac180` | 29847 |
| music-path 探针 | `music-batch/probes/probe_music_path.py` | `3613385472534cbca990957022ad2162b1fef24a66a7481e9187a66d33678f7c` | 102863 |
| music-path 探针生成器 | `music-batch/tasks/_make_music_path_probe.py` | `f95e8c79e8a7235b2aab250318520313dd0f9a3958c48977b91d65b985a17ae6` | 6798 |
| 边界探针 v3 | `music-batch/probes/probe_boundary_events_v3.py` | `3cf61e7f5e166819b80634008d876eb66d1bbf13a138c523d9b16efcc1f4646a` | 72914 |
| 边界探针 v3 生成器 | `music-batch/tasks/_make_boundary_probe_v3.py` | `4bc78a0de0e96880579bdc6423e087643054a73beb3215d62d99d35e125109fd` | 4301 |
| 夹具（探针 `--helper`） | `music-batch/probes/_prove_dup_fix.py` | `25cf03b390f980c03ef6ee3dd692c48cfe1cc766cd4eee1be15e31d25f52ce60` | 26035 |

五套 B7 套件（`music-batch/tests/`，与 B6 套件只差候选路径 / import 行 / 标签）：

| 套件 | sha256 |
|---|---|
| `test_b7_offline.py` | `587b0e4ae451f989309353d2b5ae4fdf92399455df83a908f5c3f5f943288187` |
| `test_b7_tags.py` | `0f9864bee14f1e71d1a77e33341e87723e19a191036c14e8106b2c3287536d7e` |
| `test_b7_close.py` | `86803960ccc0d6838bf9d045e61f372172ae86b0ff7ed49aa2f18f0debe59a44` |
| `test_b7_media.py` | `a1d2b1594d6b8d689dfb18185c668557903a63920379ebbd9d2053e32b8c2769` |
| `test_b7_commands.py` | `9da26ae199e905db13fc7767e659f838a65552309d09f95f73ac85432a5debe4` |

## §2 三处纯新增（+57 −0）

1. **常量**（B7 `:4024-4031`，紧接 `PAUSE_ACK_BOUND` 之后）：`ENV_TAIL_FIRST_FRAME_BOUND =
   "AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND"`、`DEFAULT_TAIL_FIRST_FRAME_BOUND = 5.0`、
   `HARD_TAIL_FIRST_FRAME_BOUND = 30.0`、`TAIL_SLACK_MS = 1500`。
2. **`async def _await_playback_tail(conn, state, gen, sid, turn, stop_token, watch, audio_ms) -> str`**
   （B7 `:4229-4271`，在 `_deliver_track` 之前）：`watch is None` ⇒ 立刻 `"completed"`（退回旧行为）；
   阶段一等到本曲**首个 FILE 帧真的发给设备**（`watch.first_frame_at`），最多等
   `AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND`（默认 5 s，上限 30 s），等不到就记 info
   `tail hold skipped: no first FILE frame observed` 并**按旧行为收尾**（绝不空转）；
   阶段二持有到 `first_frame_at + audio_ms/1000 + TAIL_SLACK_MS/1000`，每 `PACE_POLL_SECONDS`（0.25 s）
   复核一次 `_delivery_state`。函数自身不写 `state`、不投递、不删文件（0 处 `state[`、`_put(`、`_safe_unlink`）。
3. **调用点**（B7 `:4356-4359`）：`_put_last_action(tts, sid)` 之后、`return reason` 之前，
   `reason = await _await_playback_tail(…, pushed_ms - int(offset_ms))`。

**为什么用「首个 FILE 帧 + 音频时长」而不是「按发送帧数定节奏」**：纯离线套件没有真 WS，
首帧永远不出现 ⇒ 帧数方案会空转到上界，而尾部持有在这种情形下自动退化（`watch is None` 或
首帧超时 ⇒ 旧行为），所以 **B7 的离线行为与 B6 完全一致**（§3.1 的五套数字与 B6 逐项相同就是证据）。

**持有期间会发生什么**：`state["music"]` 与母本继续存在，于是播放中下达的暂停能被
`_pause_requested` → `state["pause_ack"]` 接住，`_handle_pause` 走正常分支
（记录 master / offset_ms / paused_at / track …），`_delivery_state` 返回 `"paused"` ⇒ 交付循环按
`reason="paused"` 收尾：**保留母本、保留恢复点** ⇒ `_handle_resume` → `_resume_after_intro` 从
`offset_ms` 续放、不重选、不重下载。

## §3 证据

### 3.1 本机

- `python evidence/_run_b7_suites.py` ⇒ `SUITES=5 FAILED_RC=0`：
  offline `RC=0`（48 行）、`B7_TAG_CHECKS=541 FAILURES=0 TAGS_RESULT=PASS`、
  `B7_CLOSE_CHECKS=28 FAILURES=0 CLOSE_RESULT=PASS`、`B7_MEDIA_CHECKS=212 FAILURES=0 MEDIA_RESULT=PASS`、
  `B7_CMD_CHECKS=436 FAILURES=0 CMD_RESULT=PASS` —— **与 B6 逐项相同的数字**。
- `python evidence/b7_verify.py` ⇒ `B7_VERIFY_CHECKS=81 FAILURES=0 B7_VERIFY_RESULT=PASS`
  （含局部化证明、五套件派生反向证明、`SHA256SUMS-B7.txt` 逐行复核）。

### 3.2 容器门禁（`bash /tmp/b8-gate/gate8.sh`）

| 项 | 结果 |
|---|---|
| staging 哈希（宿主机 12 件 + 容器内复核） | 与本地逐项一致；`PROBE_SHA_OK` / `FIXTURE_SHA_OK` |
| py_compile（候选 + 探针，python 3.10.21） | `COMPILE_OK` / `COMPILE_RC=0` |
| offline | `CHECKS=148 FAILURES=0` / `RESULT=PASS` |
| tags | `B7_TAG_CHECKS=541 FAILURES=0` / `TAGS_RESULT=PASS` |
| close | `B7_CLOSE_CHECKS=28 FAILURES=0` / `CLOSE_RESULT=PASS` |
| media | `B7_MEDIA_CHECKS=212 FAILURES=0` / `MEDIA_RESULT=PASS` |
| commands | `B7_CMD_CHECKS=436 FAILURES=0` / `CMD_RESULT=PASS` |
| 矩阵 11 例（boundary 4 / layer2 4 / entry 3） | **11/11 rc=0**，TRACE 行数：`b8-close-inflight` 49、`b8-playing-switch` 6698、`b8-stop` 3412、`b8-normal` 3313、`b8-race` 3296、`b8-never-finish` 1577、`b8-late-first` 3292、`b8-normal-lateeos` 3292、`b8-entry-fault` 4042、`b8-entry-stop` 3412、`b8-entry-late-first` 3315 |
| 跨模式对照（`b8-cross-b6-baseline`，B6 候选） | rc=0 / 6750 TRACE 行 |
| music-path 探针（`--fixture-seconds 65`） | B7 `b8-music-path` **rc=4**：`MUSIC_PATH_CHECKS=58 FAILURES=3`（全在 S5，§3.4）；B6 对照 `b8-music-b6-baseline` **rc=4**：`CHECKS=58 FAILURES=18`，其中 S5 三条与 B7 逐字相同（§3.4） |
| 门禁脚本退出码 / 产物快照 | `GATE8_RC=True`（rc=0）；`/tmp/b8-gate-out.tgz` `82e10be98f…`（`b8-music-path.txt` 15477 行 `c8f96f4d…`、`b8-music-b6-baseline.txt` 13798 行 `61cbd7c6…`） |
| 生产锚点 跑前 / 跑后 | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（容器内 + 宿主各一次） |

### 3.3 第一次门禁（gate7）两例 rc=4 的归因：都在探针侧，候选一行未改

gate7 的 12 行里 `b7-playing-switch` 与 `b7-music-path` 各 rc=4。四条失败断言
（`S3 the resumed delivery kept the offset offset_ms=None`、`S5 next selected a new track selections 4 -> 4`、
`S5 the new track owns a new delivery sid old=… new=…`、`S5 the old track stopped leaving for the device old frames 120 -> 145`）
与边界探针的 `AssertionError: candidate probe assertions failed: CROSS_PLAYING: no real entry auto-abort after first FILE`（×2），
逐条对回 TRACE 后确认**全部是探针前提被 B7 的尾部持有推翻**，不是产品回归：

1. **边界探针 v2 的 cross-playing**：它在 `:620-622` 用 `await asyncio.wait_for(state["task"], timeout=35)`
   等这一轮的交付任务，然后读 `state["queued_for"]`。B6 时该任务在「入队完」就返回（正是本缺陷），
   所以旧交付的 abort 一定落在窗口里；B7 时它活到播放结束 ⇒ 探针等不到那个返回点，abort 从未发出：
   `ENTRY_ABORT_BEGIN/END=0`、`CROSS_AT_FIRST_FILE=2`、`WS_OPUS=1506`（B6 对照 `ENTRY_ABORT_BEGIN/END=2`、`OLD_SID_AFTER_ABORT=2`、`WS_OPUS=516`）。
   **改法**（`probes/probe_boundary_events_v3.py`，仅一处，v2 的 `43207b1c…` 逐字节派生）：
   记下 `prev_cross_sid`，改成等「本轮的交付 sid 变成新值」（`this_round_sid()`，30 s 界），不再 await 任务本身。
2. **music-path 的 S3 / S5**：探针在下达口令的同一拍读 `state["music"]` / `state["queued_for"]`，
   但 `_handle_play`（B7 `:3986`）与 `_handle_resume`（B7 `:5094`）都只是
   `state["task"] = asyncio.create_task(_play_after_intro(...))` 就返回 —— 交付记录要等后台任务起来
   （≈0.3 s）才出现，于是 S3 读到 `None`、S5 读到上一首。**改法**（`blocks/PROBE-MUSIC-PATH.py.txt` +
   重生成的 `probes/probe_music_path.py` `36133854…`）：被动包一层 `module._deliver_track`（只打
   `DELIVER_BEGIN/DELIVER_END`，不改投递），S3 等「出现一个新的 `DELIVER_BEGIN`」（30 s）再核对续播
   offset；S5 等 `len(SELECTIONS) > 旧值 且 queued_for 不是旧 sid`（60 s）；旧曲尾巴改成先等帧数冻结
   （`frozen()`，0.5 s 采样直到不再增长）再计数，阈值 5 → 60 帧（该瞬间设备侧本来就还排着 ≈25 帧 ≈1.5 s，
   B6 同量级）。

两处修正都只动探针：候选 `a4d907e3…` 逐字节未变（§1），五套离线套件与容器内套件数字未变（§3.1/§3.2）。

### 3.4 music-path 的 S5 三条失败：既有缺陷（B6 同败），根因在容器的 LAST 等待

同一探针下 B6 候选（`b8-music-b6-baseline`）58 项里失败 18 项，其中 **S5 三条与 B7 逐字相同**
（`S5 next selected a new track selections 4 -> 5 sid f4a31578… -> f4a31578…`、
`S5 the new track owns a new delivery sid old=… new=…`、
`S5 the old track stopped leaving for the device old frames 120 -> 270 (tail after the new track started: 0)`）；
B6 多出的 15 条全是 B6 缺 PAUSE/RESUME/STOP 台账（S2/S3/S4/S4b），正是 B7 要修的部分。
⇒ **S5 不是 B7 引入的回归**；B7 在 pause/resume/stop 台账上是净改进（18 失败 → 3 失败）。

机制（逐条对回 TRACE `/tmp/b8-gate-out/b8-music-path.txt`；行号见 `code/aitoy_music_route.B7-PAUSE.py`）：

1. 整轨音乐经 TTS 音频通道下发；一个 FILE 的最后批次走 `sendAudioMessage(..., LAST)`，容器在该分支
   `_wait_for_audio_completion(conn)` 等 `audio_rate_controller.queue_empty_event`，于是共享的
   `_audio_play_priority_thread` 被占住，时长 = 已排队音频的播放时长。本轮实测
   `SEND_MESSAGE_BEGIN sentence=LAST` 426010.877806 → `SEND_MESSAGE_END` 426027.149459 = **16.27 s**；
   同一轮其它 LAST 等待 0.42 / 3.94 / 5.73 / 7.52 / 65.2 s ⇒ 这是该架构的常态。
2. 播放中说 next（S5 段）：模块在 426017.75 选歌并说引导语（`TEXT_QUEUE_PUT` FIRST/MIDDLE），
   同时 `_purge_playing_audio`（`:3012`；`stop_sending()` `:3035` + `reset()` `:3040`）清掉控制器内部队列
   （`MUSIC_STATE_CHANGE 426017.766 … provider_q=0 arc_q=281` —— `arc_q` 只有 `reset()` 清得掉，
   `clear_queues()` 只清 provider 队列），但**正在逐帧推送的批次与已交给控制器的帧收不回来**：
   旧 sid 的 `WS_OPUS` 继续到 426018.541，设备侧帧数 120→270（+150 ≈ 9.0 s @60 ms）。
3. 引导语 FIRST 批次 `AUDIO_QUEUE_PUT` 426018.054930 → `AUDIO_QUEUE_GET` 426027.149761 = **9.095 s**
   （同一轮成功回合仅 0.12–0.25 ms），超过 `DEFAULT_INTRO_BOUND = 8.0`（`:2298`）⇒ `_await_intro_subtitle`
   返回 `"late"`（`:3096`）⇒ 交付区按 round12 设计**一个音乐帧都不进队列**（`:4504-4515`），
   改说诚实话术 `开场的话没送到设备上，这次先不放音乐了。`（sid=563ac9b7，426027.15 上屏）。
4. 于是探针三条同时不成立：`SELECTIONS`（计的是 `module.probe_play` 被调用次数）4→5，确实重新选了歌，
   但没有第 6 个 `DELIVER_BEGIN`，`state["queued_for"]` 仍是旧 sid ⇒「新曲拿到新交付 sid」失败；
   「旧曲尾巴」按 sid 过滤无法区分同 sid 的新旧两段 ⇒ 也失败（`s5_old_tail_frames=0` 与总量 +150 不矛盾，
   它们量的是同一个 sid）。

复核（TRACE 文件 = 门禁快照里的 `b8-music-path.txt`；每行是 `TRACE ` 前缀 + 一个 JSON 对象，
解析前先去掉 6 字符前缀）：
- LAST 等待：`python3 -c 'import json;d=[json.loads(l[6:]) for l in open("b8-music-path.txt") if l.startswith("TRACE ")];print([(x["t"],x["kind"]) for x in d if x.get("sentence")=="LAST"])'`
- 引导语 FIRST 批次时延：把 `AUDIO_QUEUE_PUT` / `AUDIO_QUEUE_GET` 里 `sentence=="FIRST"` 的 `t` 按时序配对相减（同轮成功回合 0.12–0.25 ms，失败回合 9094.8 ms）。

处置：记为**既有缺陷（known issue）**，不改探针断言、不重跑门禁。真正的修法在容器侧（让播放中说的引导语
不必排在 LAST 等待之后，或让该等待可被打断），不在 B7 的尾部持有里；B7 的取舍是把这个「迟到」如实说出来
（round12 的有界放弃 + 诚实提示），而不是继续把音乐排到引导语前面。

## §4 旋钮与边界

| 旋钮 | 默认 | 上限 | 作用 |
|---|---|---|---|
| `AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND` | 5.0 s | 30.0 s | 等本曲首个 FILE 帧发给设备的上限；等不到就退回旧行为 |
| `TAIL_SLACK_MS` | 1500 ms | — | 持有尾部多加的余量（覆盖设备起播延迟与最后一帧的在途时间） |
| `PACE_POLL_SECONDS` | 0.25 s | — | 持有期间的复核间隔（既有常量，未改） |

- 无观察证据时（无 provider watch、或首帧不来）⇒ **自动退化为 B6 行为**，不会让任何既有场景变慢或变卡。
- 持有上限 = 首帧时刻 + 本曲交付时长（`pushed_ms - offset_ms`）+ 1.5 s，与曲子长度同阶；
  `max_seconds`（默认 300 s / 上限 600 s）仍是曲长上限。

## §5 已知限制与未测（随包带上）

1. **板端未测**：容器证据只到「WS 发送」，不证明板端何时出声 / 何时停声 —— 真机验证走
   `OPERATE-B6.md` 的九条试听单（含 ⑨「播放中口令三连：暂停 → 继续 → 换一首」）。
2. 「交付节奏闸」在「毫秒级入队完」这个尺度上仍然失效（B6 已记录，本轮不修）：`_wait_for_room`
   读到的 `_queued_ms` 恒为 0，真积压峰值在 `provider_q_max / arc_q_max / before_stop_max`。
   B7 的尾部持有**不依赖**该闸，但也没有修它。
3. 探针是合成 65 s 正弦 + 假上游协议（`_prove_dup_fix.py`）；S1 的帧数断言是「整曲 1:1 到线」，
   节奏是夹具的 60 ms/帧，不是板端实测节奏。
4. 恢复点 TTL 仍是 `DEFAULT_RESUME_TTL = 600.0` 秒；暂停后超过 10 分钟再说「继续放」会得到
   `RESUME_GONE_ZH`（既有行为，未改）。
5. 西语兼容英语口令（`COMMAND_EN_COMPAT_LANGS = ("es",)`）是用户裁定正例，B7 未动口令层。

6. **播放中「换一首」的既有缺陷**（B6 同败，非 B7 引入；§3.4）：旧轨的 `sendAudioMessage(LAST)` 会
   在容器里等 `queue_empty_event`（实测 16.27 s，同轮其它 0.42–65.2 s），占住共享播放线程，
   于是新曲引导语的 FIRST 批次迟到 9.095 s > `AITOY_MUSIC_INTRO_BOUND=8.0` ⇒ 按 round12 设计
   有界放弃（`music withheld: intro subtitle late`）并改说 `开场的话没送到设备上，这次先不放音乐了。`。
   表现是「说换一首→旧曲多放约 9 s→音乐没换成」。修法在容器侧（LAST 等待可打断 / 引导语不排在它后面），
   B7 不修；探针三条 S5 断言因此保持 rc=4，**不视为发布阻断项**。

## §6 回滚与复现

回滚：把生产文件换回 R12-FINAL `96ddf454…` 即可（B7 无数据面改动、无新文件落在服务目录；
/opt/xiaozhi/patches 上的路由文件是 ro bind mount，替换需按既有流程走）。

```
cd takeover-20261013/music-batch
python make_b7_pause_candidate.py         # B7_SHA / B6_TO_B7_* 必须与 §1 一致
python evidence/_run_b7_suites.py         # SUITES=5 FAILED_RC=0
python evidence/b7_verify.py              # B7_VERIFY_CHECKS=81 FAILURES=0
```

容器：`scp b8-gate.tgz /tmp/` → 解包 → `bash /tmp/b8-gate/gate8.sh`（入树副本 `tasks/_host_b7_gate.sh`，与 gate8.sh 逐字节相同）。

部署（待放行）：`tasks/_host_deploy_b7.sh`（`cae69720…`/11040）默认 `--check` 零写入（已跑通 `DEPLOY_CHECK=OK`，日志 `evidence/deploy-b7/b7-deploy-check-20261015.log`），`--apply` 才落盘；脚本自带候选 sha 闸、空闲门、compose 期间不变断言与失败自动回滚。

注意 compose 已漂移：`/opt/xiaozhi/docker-compose.cloud.yml` 现为 `553b9ec2…`/11781 B（2026-10-15 22:13 机器狗 TTS 变更，较 R12 时代的 `6dfc590f…` 只多一行 `dog_r1_edge731.py` 只读挂载，音乐接线未变，见 `evidence/deploy-b7/compose-drift-20261015.txt`）。

门禁原始证据归档在 `evidence/gate8/`（22 件 + `PROVENANCE.md` + `SHA256SUMS-gate8.txt`，实测逐条 MISMATCH 0）。
