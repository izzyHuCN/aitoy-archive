# B7-PAUSE 音乐修复合并版 —— 部署评审包

日期：2026-10-15（Asia/Shanghai）　评审对象：`code/aitoy_music_route.B7-PAUSE.py`（B1→B7 累积）
来源：`发给主Harness_音乐总批_收口与第二批_20261015.md` §1-§5；各阶段交付说明 `CHANGES-B2.md`…`CHANGES-B7.md`。
状态：**候选已产出、离线 + 容器门禁全绿、未部署**；生产仍是 R12-FINAL `96ddf454…`。

## 0. 结论摘要

1. **可部署件是单文件**：`music-batch/code/aitoy_music_route.B7-PAUSE.py` = `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef`（271171 B / 5191 行）。本次只替换这一个模块文件，hook `45652540…` 不变；`docker-compose.cloud.yml` **不由本批修改**（现为 `553b9ec2…`，2026-10-15 22:13 被机器狗 TTS 变更漂移，音乐接线逐条未变，见 §6 步骤 3）；`.env` 不改，gain 0.25 不动。
2. **生产锚点**：R12-FINAL `96ddf454…` 已于 2026-10-15 18:05:47 按上一版评审包（`music-merge-final/DEPLOY-REVIEW-R12-FINAL.md` §6）部署，记录 `_deploy-20261015/MUSIC-R12FINAL-DEPLOY-20261015.md`（`DEPLOY_RESULT=PASS`）；本轮 ssh 只读复核：宿主与容器内 `patches/aitoy_music_route.py` 均为 `96ddf454…`、容器 `Up (healthy)`、healthz 8000/8002 = 200、环境五键未变。
3. **本批覆盖**：文案全面打磨（B1）、风格/特点全量校准（B2）、close 后不再新起下载（B3）、整曲完整播放 + 暂停/续播（B4）、播放中口令体系（B5 → B6 重写判定 → B7 尾部持有）。
4. **验证**：五套离线装置 148 / 541 / 28 / 212 / 436 项全 `FAILURES=0`；独立核对 `B7_VERIFY_CHECKS=81 FAILURES=0 PASS`；容器门禁 gate8 五套件全 PASS、**矩阵 11/11 rc=0**、跨模式对照 rc=0、门禁前后生产锚点各核一次均为 `96ddf454…`、候选与探针哈希逐项复核 `COMPILE_OK`。
5. **唯一遗留**：music-path 探针 S5 三条（播放中说「换一首」时音乐没换成）已定性为**既有缺陷（B6 候选同败 18 条，S5 三条逐字相同）**，根因在容器的 LAST 等待占住共享播放线程，修法不在 B7；见 §3.3。**不视为发布阻断项**，但必须如实抄进试听记录。
6. **待负责人**：① 部署放行——驱动 `tasks/_host_deploy_b7.sh` 已就位，只读预检 `--check` 跑通（`DEPLOY_CHECK=OK`、`GATE_FAIL` 0 次），放行后 `--apply` 按 §6 落盘；② 部署后按 `OPERATE-B6.md` 做**唯一一次**真机试听（九条，§7）。回滚见 §5。

## 1. 交付物（哈希 / 大小 / 位置）

相对 `takeover-20261013/`；行数为 LF 归一化后的行数（与各 `CHANGES-B*.md` 一致）。

| 阶段 | 文件 | sha256 | 字节 | 行 |
|---|---|---|---|---|
| B1 文案 | `music-batch/code/aitoy_music_route.B1-COPY.py` | `e574825b897e8f204c631ea345dfe85b29432fc38370ec1a67509c84a3b2ac79` | 196133 | 3792 |
| B2 校准 | `music-batch/code/aitoy_music_route.B2-CALIB.py` | `2856383202833ba3c151bde979c49fa4251e72c2cfaf56af397b3433169f1694` | 204774 | 3976 |
| B3 close | `music-batch/code/aitoy_music_route.B3-CLOSE.py` | `e6400cbf5a5a3d9e881d5d34accf093fed31e75255498a5d67f03f9cc85ba4dc` | 206713 | 4008 |
| B4 整曲/暂停 | `music-batch/code/aitoy_music_route.B4-MEDIA.py` | `56c155db0c82bd6b430feee6f4dd3444b660be2d8e8ff132554995b5a058f74f` | 248098 | 4813 |
| B5 口令 | `music-batch/code/aitoy_music_route.B5-CMD.py` | `4c66bb94b3719635bd95e5ccd620ce04e6159adad6d30636bdc0876b9846779c` | 262185 | 5049 |
| B6 口令重写 | `music-batch/code/aitoy_music_route.B6-CMD.py` | `fe9b6585ad63678a6f2502336c5ae26118d9d6e48cb9638399b4565940865fd7` | 267273 | 5134 |
| **B7 尾部持有（可部署件）** | `music-batch/code/aitoy_music_route.B7-PAUSE.py` | `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef` | 271171 | 5191 |
| 生产现役（= 回滚点） | `music-merge-final/code/aitoy_music_route.R12-FINAL.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 | 3788 |

相邻差异（每步都可单独复现）：

| 差异 | 文件 | sha256 | 字节 |
|---|---|---|---|
| R12-FINAL→B1 | `evidence/copy-r12final-to-b1.diff` | `7aa95d27…` | 5413 |
| B1→B2 | `evidence/b1-to-b2.diff` | `21a9036a…` | 23556 |
| B2→B3 | `evidence/b2-to-b3.diff` | `22234a81…` | 3513 |
| B3→B4 | `evidence/b3-to-b4.diff` | `7454522a…` | 65794 |
| B4→B5 | `evidence/b4-to-b5.diff` | `9b5026e7…` | 15189 |
| B5→B6 | `evidence/b5-to-b6.diff` | `fcd444eeeb78522fe6e940269fcc42df2eb5ac845e0cbb4a9b1c1e95328f8ba4` | 14859 |
| **B6→B7** | `evidence/b6-to-b7.diff` | `07a318c22e6d5082f2a187da7152fc543010a848700cca6dfc23ca306c393af6` | 4817（3 hunk、+57 −0） |

与现役生产直连（评审用；本批这些直连件**不入任何清单**，与 `evidence/_b5v.tmp.txt`、根目录 `copy-*.txt` 同类）：

| 直连 | 文件 | sha256 | 字节 |
|---|---|---|---|
| R12-FINAL→B2 | `evidence/r12final-to-b2.diff` | `2a23461f…` | 28600 |
| R12-FINAL→B3 | `evidence/r12final-to-b3.diff` | `71ef6dff…` | 31607 |
| R12-FINAL→B4 | `evidence/r12final-to-b4.diff` | `ba6dff8a…` | 95533 |
| R12-FINAL→B5 | `evidence/r12final-to-b5.diff` | `cd405f7d…` | 110321 |
| R12-FINAL→B6 | `evidence/r12final-to-b6.diff` | `a3573e53dabc34479ad41e110836378694c1c410fb8e92643e8e56ae1aacbf41` | 115494 |
| **R12-FINAL→B7（本轮新建）** | `evidence/r12final-to-b7.diff` | `231bb899fcb96566a8b202e6e55b4273fb0022fe865d5beae715e8e494863d2a` | 119451（2045 行 / 40 hunk / +1574 −171） |

`r12final-to-b7.diff` 与既有直连件同口径生成（`difflib.unified_diff(…, n=2)` 后按换行 join 并补一个尾换行）；保真校验：其**前 30 个 hunk 与 `r12final-to-b6.diff` 逐字相同**（第 31 个起不同，因为 B7 的 +57 行落在 R12 第 3327 行以后的区段）；行数守恒 3788 + 1574 − 171 = 5191 = B7。

清单（`music-batch/SHA256SUMS-*.txt`，全部条目本轮逐条复核 sha + 字节一致）：

| 清单 | 行数 | 说明 |
|---|---|---|
| `SHA256SUMS-PREFLIGHT.txt` | 10 | 实现前实测（仅 sha） |
| `SHA256SUMS-B1.txt` | 7 | 含 `evidence/COPY-TABLE-B1.md`（18 条文案对照 + 承诺词机检） |
| `SHA256SUMS-B2.txt` | 10 | |
| `SHA256SUMS-B3.txt` | 14 | |
| `SHA256SUMS-B4.txt` | 17 | |
| `SHA256SUMS-B5.txt` | 20 | |
| `SHA256SUMS-B6.txt` | 21 | `4e498f16…`/2717 |
| `SHA256SUMS-B7.txt` | 29 | `7b93a43e7c397a40f4b75e659f2096ccb84063fe4868552ec50d7951f446700b`/3714 |

`SHA256SUMS-B7.txt` 除候选/生成器/核对器/五套件/探针外，还固定了 `DEP-KNOWN-DEPS.md`、`FIRMWARE-B6.md`、**`OPERATE-B6.md`（`e462b75f…`/5009，即 §7 试听单）**与门禁脚本入树副本 `tasks/_host_b7_gate.sh`（`3527197d…`/6587，与 `C:\AITOY\_tmp\gate\b8-gate\gate8.sh` **逐字节相同**）。本评审包与 `CHANGES-B*.md` 一样**不在清单内**（改文档不破坏任何清单）。

**部署驱动与部署前置证据**（本轮新增；与本文一样**不入任何清单**）：`tasks/_host_deploy_b7.sh`（`cae69720299a197a9ead912dab3bbe0cfd4b7da7f81cbfc223b3497334b3e1f3`/11040 B，`--check` 零写入 / `--apply` 写入，含候选 sha 闸、空闲门、compose 期间不变断言与自动回滚）；`evidence/deploy-b7/`（只读预检日志 `b7-deploy-check-20261015.log` `23ed62068faeeb835213c1bb6e0e5315914494304fc80d2a9dddedca6be3a8a8`/4567、compose 漂移记录 `compose-drift-20261015.txt` `13bb1fcb70bd7aed29fcfb044c991f08582b071dc25079706ec3051273dd4a7f`/3251、`README.txt` `8d63a1354b1eab6c861231dbbbfcac548d02dcd6c05bec189987b03bae88f75b`/1972）；`evidence/gate8/`（远端门禁 22 件逐字节归档 + `PROVENANCE.md` `d594165a5105525b28fe48c9669f93a5a7fc763c55e025958ca3f94140ce0a8b`/5910 + `SHA256SUMS-gate8.txt` `f11a196d3896ee081cd0bd91d793fa1c17684dc03fd4a491fb97b4f46cdb90d0`/3017）。

## 2. 变更内容

| 阶段 | 一句话 | 关键点 | 明确不动 |
|---|---|---|---|
| **B1 文案** | 18 个对外文案常量全面去承诺化 | `ALL_RECENT_ZH`「等会儿再换个新的给你」→「这些先不放了，想听别的再跟我说」等；对照表 `evidence/COPY-TABLE-B1.md`（18 条 + 承诺词机检） | 逻辑、词表、节奏 |
| **B2 校准** | 8 个未校准槽位真 key 只读校准 ⇒ **14 曲风 / 12 情绪全 `verified=True`** + 自然说法别名表 + 空页补偿探测 | 兜底标签 `(pop, easy listening)`（含空格、非法标签、必然查空）→ `(pop,)`；国风 `[chinese, traditional]`（AND 语义必空）→ `[guzheng]`；`chill` → `chillout`；新增 hiphop/country/pop/blues/reggae/children；空页 +2 次重试（`AITOY_MUSIC_EMPTY_RETRY=0` 关闭，`HARD_MAX_PROBE=5`、预算 18 s）；台账新增 `kinds/empty_retry_*` | `probe_total_budget()` 公式、`offset_sequence` 两行、`JAMENDO_MIN_INTERVAL`、`MAX_TITLE_CHARS`、发送节奏、8 s 字幕门、gain、B1 的 18 个常量 |
| **B3 close 后新起下载** | 把「连接已关闭」并入**下载与发布路径** | 新增 `_conn_closed(conn)`（`stop_event` 为 None 或异常一律 `False`，宁保守）；`_current()` 判据并入 `and not _conn_closed(conn)`；下载前显式判活（日志 `download skipped: connection closed` + `state["download_skipped_for"]`） | B2 的 14 步、30 s 上限、`STOP_PATTERNS`、发送节奏 |
| **B4 整曲 + 暂停/续播** | 30 s 一次性 → **整曲分段交付 + 暂停/继续/停止三分语义** | `DEFAULT_MAX_SECONDS` 30→300、`HARD_MAX_SECONDS` 30→600、`MAX_DOWNLOAD_BYTES` 6→16 MiB（300 s/128 kbps 实测 4,801,140 B）；6 s 一段、同一 `sentence_id`、只转一次母本；`PAUSE_ACK_BOUND=2.0`、`PURGE_MARGIN_MS=500`、`DEFAULT_RESUME_TTL=600`；暂停保留续播点、续播换新 sid 从 `offset_ms` 续、停/换曲丢弃、整曲放完不说结束语只落 `playback_end` | env/compose/挂载/gain、B2+B3 全部改动 |
| **B5 口令层** | 播放中可直接说「暂停/继续/停止/换一首」 | 判定插在 `parse_request` **之前**，命中只指定 `req["kind"]` 走同一批 handler（**+236 −0**，纯增量）；中文整句/结尾命中、英文整句 token 相等、西语复用英文表；否定式/转述式/引用讨论/非音乐话题 fail-closed 交回角色 LLM；老四表逐字未改 | `parse_request` 本体、B4 的 14 个冻结常量、老四表与全部既有守卫 |
| **B6 口令重写** | 裸停 = 暂停、显式停 = 彻底停止、zh/en/es 三语 | 只改 `match_music_command` 及词表/守卫（`blocks/B6-COMMANDS.py.txt`，18,050 B）；其余路径逐字节未动 | 交付/播放/下载/转码/文案/看门狗/入口恢复 |
| **B7 尾部持有** | 让「暂停 / 继续放」在**真正播放时**可用 | 三处纯新增 **+57 −0**：常量 `AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND`（默认 5.0 s、上限 30 s）与 `TAIL_SLACK_MS=1500`；`_await_playback_tail()`（等本曲**首个 FILE 帧**发给设备，再持有到「首帧 + 本曲时长 + 1.5 s」）；调用点在 `_put_last_action` 之后 | 交付核心既有语句一行未改（生成器用「三处改回 B6 必须逐字节还原」证明）；无观察证据时自动退化为 B6 行为 |

B6→B7 的三处新增落点：常量 `code/aitoy_music_route.B7-PAUSE.py:4024-4031`、`_await_playback_tail` `:4229-4271`、调用点 `:4356-4359`。

## 3. 验证记录

### 3.1 本机（`music-batch/`）

- `python evidence/_run_b7_suites.py` ⇒ `SUITES=5 FAILED_RC=0`：offline `RC=0`；`B7_TAG_CHECKS=541 FAILURES=0 PASS`；`B7_CLOSE_CHECKS=28 FAILURES=0 PASS`；`B7_MEDIA_CHECKS=212 FAILURES=0 PASS`；`B7_CMD_CHECKS=436 FAILURES=0 PASS` —— **与 B6 逐项相同**（离线无真 WS ⇒ 尾部持有自动退化、行为不变，正是设计意图）。
- `python evidence/b7_verify.py` ⇒ `B7_VERIFY_CHECKS=81 FAILURES=0 B7_VERIFY_RESULT=PASS`（含局部化证明、五套件派生反向证明、`SHA256SUMS-B7.txt` 逐行复核；证据 `evidence/b7-verify.txt` `174253f9…`/870）。
- 关键字面检查：`r12final-to-b7.diff` 前 30 个 hunk 与 `r12final-to-b6.diff` 逐字相同（§1）；行数守恒通过。

### 3.2 容器门禁（`bash /tmp/b8-gate/gate8.sh`；入树副本 `tasks/_host_b7_gate.sh`）

| 项 | 结果 |
|---|---|
| staging 哈希（宿主 13 件 + 容器内复核） | 与本地逐项一致；`PROBE_SHA_OK` / `FIXTURE_SHA_OK` |
| `py_compile`（候选 + 探针 + 夹具，容器 python 3.10.21） | `COMPILE_OK` / `COMPILE_RC=0` |
| offline / tags / close / media / commands | `CHECKS=148` / `541` / `28` / `212` / `436`，**`FAILURES=0` + `RESULT=PASS` 五项全绿** |
| 矩阵 11 例（boundary 4 / layer2 4 / entry 3；**未传任何 bound env = 模块默认参数**） | **11/11 rc=0**；TRACE 行数 49 / 6698 / 3412 / 3313 / 3296 / 1577 / 3292 / 3292 / 4042 / 3412 / 3315 |
| 跨模式对照 `b8-cross-b6-baseline`（B6 候选，cross-playing 3 轮 `--require-recovery`） | rc=0 / 6750 TRACE 行 |
| music-path 探针（`--fixture-seconds 65`） | B7 `b8-music-path` **rc=4**：`MUSIC_PATH_CHECKS=58 FAILURES=3`（全在 S5，§3.3）；B6 对照 `b8-music-b6-baseline` **rc=4**：`CHECKS=58 FAILURES=18`（S5 三条与 B7 逐字相同）⇒ B7 净改进 |
| 门禁整体退出码 / 产物快照 | runner 汇总 `GATE8_RC=True`（rc=0）、日志末行 `GATE8_DONE`；`/tmp/b8-gate-out.tgz` `82e10be98f870f85699c53c1f9e4ef1223fe3a45edfc55edd5103a9efcf52fc3`（`b8-music-path.txt` 15477 行 `c8f96f4d…`、`b8-music-b6-baseline.txt` 13798 行 `61cbd7c6…`） |
| 生产锚点 跑前 / 跑后（容器内 + 宿主各一次） | 四次读数全部 = `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（`ANCHOR_EXPECT` 同值） |

### 3.3 music-path 的 S5 三条：既有缺陷（B6 同败），修法在容器侧

失败原文（B7，`ded81feb…`）：`S5 next selected a new track selections 4 -> 5`、`S5 the new track owns a new delivery sid old=… new=…`、`S5 the old track stopped leaving for the device old frames 120 -> 270`。
机制（逐条对回 TRACE）：整轨音乐经 TTS 音频通道下发，一个 FILE 的最后批次走 `sendAudioMessage(..., LAST)`，容器在该分支等 `queue_empty_event`，**占住共享播放线程** —— 本轮实测 `SEND_MESSAGE_BEGIN sentence=LAST` 426010.877806 → `SEND_MESSAGE_END` 426027.149459 = **16.27 s**（同轮其它 LAST 等待 0.42 / 3.94 / 5.73 / 7.52 / 65.2 s ⇒ 架构常态）；新曲引导语 FIRST 批次 `AUDIO_QUEUE_PUT` 426018.054930 → `AUDIO_QUEUE_GET` 426027.149761 = **9.095 s**（成功回合仅 0.12–0.25 ms），超过 `DEFAULT_INTRO_BOUND = 8.0` ⇒ `_await_intro_subtitle` 返回 `late` ⇒ 按 round12 设计**一个音乐帧都不进队列**，改说「开场的话没送到设备上，这次先不放音乐了。」。
⇒ 表现是「说换一首 → 旧曲多放约 9 s → 音乐没换成」。**B6 候选在同一探针下同样失败、S5 三条逐字相同**，故不是 B7 引入的回归；B7 的取舍是把这次迟到如实说出来（有界放弃 + 诚实提示）。修法在容器侧（LAST 等待可打断，或引导语不排在其后），**不在本批范围**。

### 3.4 门禁第一次（gate7）两例 rc=4：全部在探针侧，候选一行未改

gate7 的 `b7-playing-switch` 与 `b7-music-path` 各 rc=4。逐条对回 TRACE 后确认是**探针前提被 B7 的尾部持有推翻**：
- 边界探针 v2 的 cross-playing 用 `await asyncio.wait_for(state["task"], timeout=35)` 等本轮的交付任务返回（B6 时该任务入队完就返回，B7 时活到播放结束）⇒ abort 从未发出（`ENTRY_ABORT_BEGIN/END=0`、`WS_OPUS=1506`；B6 对照 2/2、516）。改法：等「本轮交付 sid 变成新值」——`probes/probe_boundary_events_v3.py`（`3cf61e7f…`，仅一处，v2 逐字节派生）。
- music-path 探针在下达口令的同一拍读 `state["music"]` / `state["queued_for"]`，而 `_handle_play`（B7 `:3986`）与 `_handle_resume`（B7 `:5094`）都只是 `create_task` 就返回（交付记录约 0.3 s 后才出现）⇒ S3 读到 `None`、S5 读到上一首。改法：被动包一层 `module._deliver_track` 只打 `DELIVER_BEGIN/END`，S3 等新 `DELIVER_BEGIN`、S5 等 `len(SELECTIONS)` 增长且 `queued_for` 换 sid、旧曲尾巴改为先等帧数冻结再计数（阈值 5 → 60 帧）。
两处修正都只动探针：候选 `a4d907e3…` 逐字节未变，本机与容器内套件数字均未变。

## 4. 未覆盖与遗留（随包带上）

1. **板端未测**：容器证据只到「WS 发送」，不证明板端何时出声 / 何时停声；`FIRMWARE-B6.md` 的板端四项（含播放期收音）若未落地，试听第 ④/⑨ 条须按「板端未落地」记录，**不得**写成「播放中喊口令已可用」。
2. **S5 既有缺陷**（§3.3）：探针三条断言保持 rc=4，不视为发布阻断项；实际表现见 §9。
3. **交付节奏闸**在「毫秒级入队完」尺度上失效（`_wait_for_room` 读到的 `_queued_ms` 恒为 0；真积压峰值在 `provider_q_max / arc_q_max / before_stop_max`）；B7 的尾部持有**不依赖**该闸，也未修它。
4. **探针是合成夹具**：65 s 正弦 + 假上游协议（`probes/_prove_dup_fix.py`），节奏为夹具 60 ms/帧，不是板端实测节奏。
5. 续播点 TTL 仍为 `DEFAULT_RESUME_TTL = 600` s：暂停超过 10 分钟说「继续放」得到 `RESUME_GONE_ZH`（既有行为）。
6. 西语兼容英语口令（`COMMAND_EN_COMPAT_LANGS=("es",)`）是**用户 2026-10-15 晚裁定**的正例，不是缺陷。
7. **R12 定稿独立复审单（`R12定稿_独立复审与下一执行单_20261015.md` 的 8 条）覆盖情况**：其中①②③⑤（独立恢复探针、真实入口 generation+speaking abort、受控恢复组/故障组、以首 FILE WS 发送为触发点的「已被超车」用例）由本批新探针一并覆盖 —— `probe_entry_recovery.py`（3 例，含 `--fail-round 2 --require-recovery`）、`probe_boundary_events_v3.py --entry-auto-abort`（`b8-playing-switch` 3 轮 `--require-recovery` + `CROSS_AT_FIRST_FILE / ENTRY_ABORT_BEGIN / ENTRY_ABORT_END / OLD_SID_AFTER_ABORT` 计数器）与 `_probe_layer2_cand_two_turns.py`（4 例：race / never-finish / late-first / 默认 bound 的 late-EOS）；④⑥⑦（`/tmp/_mv11/matrix-f16.exit` 原始数值留档、R12 早期候选 `8c9cd410` 的八套既有回归、`6c9f7b51` 旧回归不可移植）针对 R12 早期候选的收口，与本批 B1..B7 的部署门禁无关，本批**未做**；⑧（默认 bound 的 never-finish / 双永挂 / 故障后恢复墙钟验证）本批**部分覆盖**（矩阵 11 例未传任何 bound env，含 never-finish 与 `--require-recovery` 的故障恢复行；「双永挂」专项用例名未出现）。

## 5. 回滚

三档（按影响面从小到大；B7 **无数据面改动、无新文件落在服务目录**，回滚只是换回一个文件）：

1. **只闭嘴**：`.env` 置 `AITOY_MUSIC=0` + 重建语音容器（模块保留，随时可再开）。
2. **回滚到 R12-FINAL（= 现役）**：把 `music-merge-final/code/aitoy_music_route.R12-FINAL.py`（`96ddf454…`，192341 B）覆盖回宿主与容器内 `patches/aitoy_music_route.py`，按 §6 第 3-5 步重建并复核 sha = `96ddf454…`。
3. **回滚到 R11 前身**：`_rollback_music_r5.sh /opt/xiaozhi/backup/music-r12-final-20261015-180547`（该备份目录内的模块 = R11 `f05d7300…`/134595，另有 `BACKUP-SHA256.txt`、`docker-compose.cloud.yml`、`env.backup`、`receiveAudioHandle.py`）。

复现本批证据：

```
cd takeover-20261013/music-batch
python make_b7_pause_candidate.py      # B7_SHA / B6_TO_B7_* 必须与 §1 一致
python evidence/_run_b7_suites.py      # SUITES=5 FAILED_RC=0
python evidence/b7_verify.py           # B7_VERIFY_CHECKS=81 FAILURES=0
```

容器：`scp b8-gate.tgz /tmp/` → 解包 → `bash /tmp/b8-gate/gate8.sh`（入树副本 `tasks/_host_b7_gate.sh`，与 `gate8.sh` 逐字节相同）。

## 6. 部署步骤（待放行后执行；只替换一个模块文件）

**驱动脚本**：`tasks/_host_deploy_b7.sh`（`cae69720299a197a9ead912dab3bbe0cfd4b7da7f81cbfc223b3497334b3e1f3`/11040 B；远端副本 `/tmp/b7-deploy/_host_deploy_b7.sh`）。默认 `--check` **零写入**，已跑通：`evidence/deploy-b7/b7-deploy-check-20261015.log` 末行 `DEPLOY_CHECK=OK`、`GATE_FAIL` 出现 0 次、退出码 0。`--apply` 才落盘，且把下面每一步都做成了脚本内硬闸（候选 sha/字节闸、空闲门、compose 期间不变断言、任一步失败自动回滚并 `DEPLOY_RESULT=FAIL`）；下列步骤即该脚本 `--apply` 的行为，供人工复核。

1. **备份**：宿主与容器内 `patches/aitoy_music_route.py`、`/opt/xiaozhi/patches/receiveAudioHandle.py`、`/opt/xiaozhi/docker-compose.cloud.yml`、`.env` → `/opt/xiaozhi/backup/music-b7-时间戳/`，写 `BACKUP-SHA256.txt`（记录当前 `96ddf454…` / `45652540…` / `553b9ec2…`）。
2. **装新模块**：宿主与容器内 `patches/aitoy_music_route.py` ← `aitoy_music_route.B7-PAUSE.py`（root:root 644），**两处 sha 必须 = `a4d907e3…` 且字节 = 271171**，不一致即中止。
3. **硬闸**：`docker compose -f /opt/xiaozhi/docker-compose.cloud.yml config -q` → 期望 `CONFIG_OK`；compose 文件 sha 仍须 = `553b9ec2…`（**注意与 R12 部署时代不同**：2026-10-15 22:13 该文件被机器狗 TTS 变更漂移，`6dfc590f…`→`553b9ec2…`，只多一行 `dog_r1_edge731.py` 只读挂载，音乐接线未变，见 `evidence/deploy-b7/compose-drift-20261015.txt`；驱动同时断言**部署期间 compose 不得再变**）。
4. **只重建语音容器**：`up -d --force-recreate --no-deps xiaozhi-esp32-server`（不动 web/redis/db）。
5. **复核**：容器 `Up (healthy)`、healthz 8000/8002 = 200、日志无 Traceback、`env | grep AITOY_MUSIC` 五键不变（`AITOY_MUSIC=1`、`AITOY_MUSIC_AGENT=ag_rabbit_r26_zh`、`AITOY_MUSIC_DIR`、`AITOY_MUSIC_LEDGER`、`AITOY_MUSIC_LICENSE_ALLOW=by,by-sa`）、容器与宿主模块 sha = `a4d907e3…`。
6. **任一步失败 → 立即按 §5 第 2 档回滚**，回报原始退出码与日志片段。

## 7. 真机试听（部署放行后**唯一一次**）

第 ⑧ 条（云侧只读对账）用现成驱动跑，不必手敲：`tasks/_host_listen_recon.sh`（只读，`bash /tmp/b7-deploy/_host_listen_recon.sh --expect b7 --since 30m --label after-listen`；末行 `RECON_RESULT=PASS|WARN`）。部署前基线已存档：`evidence/deploy-b7/listen-recon-baseline-20261015.log`（`10a3ea92…`/3706，`RECON_RESULT=PASS`、`module_is=r12`、healthy、env 五键齐、`established_800x=0`）——部署后与试听后各跑一次即可逐项对照。

按 `OPERATE-B6.md`（`e462b75f…`/5009；文件名遗留 “B6”，内容即总单 §3 的九条，且已在 `SHA256SUMS-B7.txt` 内 ⇒ 不可改）执行：① 第一首点歌→出声；② 紧接着第二次点歌→**必须出声**（记「说完→首帧」时延，对照 85.02 s 旧异常）；③ 整曲自然结束（记实际时长）；④ 暂停→继续（从停处续上、不重选歌）；⑤ 换一首×2 →「停止播放」→ 丢弃续播点 → 聊天正常；⑥ 至少 5 种风格/情绪连点（含 8 个原未校准槽位）；⑦ 话术通审（不得出现「等会儿 / 再找找 / 稍后再」）；⑧ 云侧只读对账（台账/许可/时延/无残留进程）；⑨ **播放中口令三连**（音乐响着：暂停 → 继续 → 换一首，全程不先停音乐）。

口径细节（最容易记错）：**裸「停一下 / 停 / 暂停」与英文裸 `stop`、西语裸 `para` 都是「暂停」（保留续播点）**；只有点出宾语的显式说法（「停止播放」/ `stop playing` / `stop the music` / `para la musica`）才是彻底停止并丢弃续播点。中文只认中文，英文只认英文，**西语模式同时接受西语与英语**。顺手验三句「不劫持」：「这首歌叫什么名字」/「我们继续刚才的话题」/「先别停」都不许被当成口令。

## 8. 口径纪律

- 证据**只到 WS 发送**；「板端何时出声」由试听记录回答。
- 未做第 ⑨ 条前，不得宣称「播放中喊口令已经可用」。
- gain 0.25 与其它功能（灯控/天气/新闻/三工具）不动；近期过滤 `6c9f7b51` 独立冻结；半双工（说话时音乐临时变轻）**尚未获批**，试听中若出现音量自动下降按现象记录。
- 需求变更点必须成文；本评审包与 `CHANGES-B*.md` 不在任何清单内，清单件一律不改。

## 9. 遗留风险与未验证项

| 风险 | 现状 | 处置 |
|---|---|---|
| 播放中说「换一首」：旧曲多放约 9 s 后音乐未换成（改说诚实提示） | **既有缺陷**，B6 同败（§3.3）；根因在容器 LAST 等待 | 本批不修；试听第 ⑨ 条如实记录；修法另立（容器侧） |
| 板端播放期收音 / 口令是否真的能听清 | `FIRMWARE-B6.md` 板端四项未落地 | 试听 ④/⑨ 按「板端未落地」记录 |
| 尾部持有是否让任何既有场景变慢 | 无观察证据即退化为 B6 行为；离线五套件与 B6 数字逐项相同 | `AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND` 默认 5 s（上限 30 s）可调小 |
| 整曲默认上限 300 s / 硬 600 s、单曲 16 MiB | B4 变更；300 s/128 kbps 实测 4.8 MB | 试听 ③ 记实际时长 |
| R12 定稿复审单 ④⑥⑦ 未做（§4-7） | 针对 R12 早期候选，与本批无关 | 若负责人要求，另行排期 |
| compose 于 2026-10-15 22:13 被机器狗 TTS 变更漂移（`6dfc590f…`→`553b9ec2…`，+1 行只读挂载） | 音乐接线逐条未变（§6 步骤 3） | 驱动按**当前**值设闸并断言部署期间不变；本批不改 compose |

## 10. 附录：证据清单

- **本批评审与交付说明**：`music-batch/DEPLOY-REVIEW-B7.md`（本文）、`CHANGES-B2.md`…`CHANGES-B7.md`、`evidence/COPY-TABLE-B1.md`（B1 的交付说明）、`DESIGN-PAUSE-RESUME-FULLPLAY.md`、`DESIGN-VOICE-COMMANDS.md`、`OPERATE-B6.md`、`FIRMWARE-B6.md`、`DEP-KNOWN-DEPS.md`。
- **套件证据**（`music-batch/evidence/`）：`b7-offline-suite.txt`、`b7-tags-suite.txt`、`b7-close-suite.txt`、`b7-media-suite.txt`、`b7-commands-suite.txt`、`b7-verify.txt`（各含 FAILURES=0 与 *_RESULT=PASS 尾行）。
- **差异**：`evidence/copy-r12final-to-b1.diff`、`b1-to-b2.diff`、`b2-to-b3.diff`、`b3-to-b4.diff`、`b4-to-b5.diff`、`b5-to-b6.diff`、`b6-to-b7.diff`；直连 `r12final-to-b2.diff`…`r12final-to-b6.diff` + 本轮新建 `r12final-to-b7.diff`。
- **清单**：`SHA256SUMS-PREFLIGHT.txt`、`SHA256SUMS-B1.txt`…`SHA256SUMS-B7.txt`（行数 10/7/10/14/17/20/21/29）。
- **门禁**：`tasks/_host_b7_gate.sh`（= `gate8.sh` 逐字节副本）、远端 `/tmp/b8-gate.log`（159 行）、`/tmp/b8-gate-out.tgz` `82e10be98f…` 及其中 `b8-music-path.txt` / `b8-music-b6-baseline.txt` / `matrix.exit` / `suites.exit`。
- **生产侧**：`_deploy-20261015/MUSIC-R12FINAL-DEPLOY-20261015.md`（`DEPLOY_RESULT=PASS`）、`music-merge-final/DEPLOY-REVIEW-R12-FINAL.md`（上一版评审包，§5/§6 回滚与部署步骤的出处）。
- **门禁原始归档**：`evidence/gate8/`（22 件 = `b8-gate.log` + 21 个结果件：`matrix.exit`/`suites.exit`/五个套件 txt/14 个 `b8-*.txt`）+ `PROVENANCE.md`（`d594165a…`/5910，含生产锚点与复算片段）+ `SHA256SUMS-gate8.txt`（`f11a196d…`/3017，22 行，实测逐条 MISMATCH 0）。
- **部署驱动与前置证据**：`tasks/_host_deploy_b7.sh`（`cae69720…`/11040）+ `evidence/deploy-b7/`（只读预检日志 `23ed6206…`/4567、compose 漂移记录 `13bb1fcb…`/3251、`README.txt` `8d63a135…`/1972）。
- **探针与生成器**：见 `CHANGES-B7.md` §1 表（探针 `probe_music_path.py` `36133854…`/102863、`probe_boundary_events_v3.py` `3cf61e7f…`/72914、`probe_entry_recovery.py`、`_probe_layer2_cand_two_turns.py`、夹具 `_prove_dup_fix.py` `25cf03b3…`/26035、生成器 `make_b7_pause_candidate.py` `d3ca2edc…`/20633）。

---

（本文件是评审文件，**不在任何 `SHA256SUMS-*.txt` 内**；与其被评的候选 `a4d907e3…` 一并交负责人裁定。）