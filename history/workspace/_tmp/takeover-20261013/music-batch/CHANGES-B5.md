# B5 交付说明（总单 §5：播放中口令体系）

日期：2026-10-15（Asia/Shanghai）。来源：`发给主Harness_音乐总批_收口与第二批_20261015.md` §5（5 条需求）；方案 `DESIGN-VOICE-COMMANDS.md`（105 行，状态=待确认，§8 三条待负责人拍板）。
状态：**候选已产出（第二版：跟着 B4 的第二版重生成，口令块本身一字未改）、五套离线装置 + 独立核对全绿、容器门禁 gate 1/2 全绿（见 §6）、未部署**；口径待改项见 §10。

## 1 一句话

把「暂停 / 继续 / 停止 / 换一首」做成**播放中就能说的口令层**：在 `parse_request` **之前**判定四个动作，命中就把 `req["kind"]` 指定成同一套动作、走同一批 handler（不新开分支、不新开语义）；中文用「整句 / 结尾」命中、英文用「整句 token 相等」命中、西语复用英文表；否定式（不要停 / 别暂停）、转述式（他说换一首）、引用讨论（你说的暂停）、说的不是音乐（继续刚才的话题）**一律不接管**并交回角色 LLM。候选 `4c66bb94…` 与生产 `96ddf454…`（R12-FINAL）隔离，改动是**纯增量 +236 / -0**（相对 B4 第二版）；五套离线装置（148 / 541 / 28 / 212 / 264 项）与 243 项独立核对全绿。

## 2 候选与生产隔离

| 角色 | 文件 | SHA256 | 字节 |
| --- | --- | --- | --- |
| 本批候选 | `code/aitoy_music_route.B5-CMD.py` | `4c66bb94b3719635bd95e5ccd620ce04e6159adad6d30636bdc0876b9846779c` | 262185 |
| 上一批基线（= B4 候选**第二版**，部署时即回滚点） | `code/aitoy_music_route.B4-MEDIA.py` / `prev/B5-PREV-B4MEDIA.py` | `56c155db0c82bd6b430feee6f4dd3444b660be2d8e8ff132554995b5a058f74f` | 248098 |
| 生产（线上仍为 R12-FINAL；本批一次没写） | `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |

候选是 **LF**（5049 行；B4 为 4813 行，本批净增 236 行；B4 第二版比第一版多 77 行 ⇒ 本版行数整体下移 77）；`prev/B5-PREV-B4MEDIA.py` 与 B4 候选逐字节相同。
**订正记录（2026-10-15）**：本表原先填的是 B4 **第一版**（`28c467cb…`/243515 B）；B5 的实际基线自始是第二版（`56c155db…`/248098 B）——生成器 `make_command_candidate.py` 的 `B4_SHA`/`B4_BYTES` 与 `prev/B5-PREV-B4MEDIA.py` 一直是第二版，`evidence/b4-to-b5.diff` 也是对着第二版生成的。回滚点**以本表为准 = 第二版**；第一版不再被任何清单引用。
本项**不改 env、不改 compose、不改挂载、不改 gain、不动固件**；B2 的 14 步、B3 的 5 步、B4 的 27 步原样保留（含 B4 第二版的两处回归修复）。
生成器 `make_command_candidate.py` 是唯一入口：重建候选 + 派生五套测试 + 两个 diff + 20 行清单（见 §7）。

## 3 改了什么（生成器 3 步；净 +236 行、删 0 行）

| # | 变更 | 落点（B5 行号） | 净行数 |
| --- | --- | --- | --- |
| 1 | 插入 `blocks/B5-COMMANDS.py.txt`（222 行，末行为空行；插在「主路由」三行横幅注释**之前**，生成器锚点 `BLOCK_ANCHOR` 是那三行、唯一）：口令层常量与判定函数全在这一块 —— `COMMAND_NEGATION_ZH` `:3429`、`COMMAND_QUOTE_WORDS` `:3437`、`COMMAND_ZH` `:3441`（= 老四表 + 新词形，次序 pause > stop > next > resume）、`COMMAND_ZH_EXACT` `:3449`、`COMMAND_ZH_STOP_NEGATED` `:3456`、`COMMAND_OFF_TOPIC_ZH` `:3464`、`COMMAND_EN` `:3470`、`COMMAND_LATIN_FILLERS` `:3497`、`COMMAND_ES_WORDS` `:3500`、`COMMAND_ES_FILLERS` `:3506`、`COMMAND_NEGATION_EN` `:3510`、`COMMAND_QUOTE_WORDS_EN` `:3511`；函数 `_command_probe_zh` `:3514`、`_command_tokens` `:3519`、`_match_command_kind` `:3536`（含语言闸）、`_command_blocked` `:3568`、`match_music_command` `:3590`、`_command_ready` `:3613` | `:3410-3631` + 横幅 `:3632-3634` | +222 |
| 2 | 主路由接线（前半）：`command, suppressed = match_music_command(text, language)` -> `if suppressed: return False` -> 再走老 `parse_request` -> `if command is not None and _command_ready(...): req = {"kind": command, ...}` | `:3650-3659` | +9 |
| 3 | 主路由接线（后半）：新增 `if req["kind"] == "resume": return await _handle_resume(conn, text, state, call, agent=agent)`，**排在 `client_id_or_none()` 判空之前**（与 B4 的 pause 同理：续播不发 HTTP） | `:3688-3692` | +5 |
| 4 | **不动的**：老四表 `STOP_PATTERNS` / `PAUSE_PATTERNS` / `NEXT_PATTERNS` / `RESUME_PATTERNS` 一个字没改（B5 表是它们的超集）；`RESUME_BLOCK_WORDS` / `NEGATED_REQUEST_WORDS` / `TAIL_PARTICLES` / `MUSIC_TALK_MARKERS` / `MUSIC_NOUNS` / `MUSIC_NOUN_MASKS` / `NEXT_MUSIC_ONLY` / `NEXT_CUE_RE` / `QUOTED_SPEECH_RE` / `SPECULATIVE_MARKERS` 同样逐字未改；`parse_request` 逐字未改（非 zh 仍直接 `return None`）；B4 的 14 个冻结常量未动（`TARGET_MAC` / 300 / 600 / `FRAME_MS=60` / gain 0.25 / `PAUSE_ACK_BOUND=2.0` / `PURGE_MARGIN_MS=500` / `DEFAULT_RESUME_TTL=600` / `RESUME_CONTEXT_TTL=300` / 段 2..30 s / 预取 2 / `MAX_DOWNLOAD_BYTES=16 MiB`） | 冻结契约 | 0 |

总 diff：**+236 / -0**（= 5049 - 4813，与上表逐行相加一致；三个 hunk 分别是 `@@ -3459,4 +3459,226 @@`、`@@ -3476,5 +3698,14 @@`、`@@ -3505,4 +3736,9 @@`）。

## 4 为什么（先看真实行为，再动手）

- **今天的三处越权不是「漏判」，是「误抢」**：① 「不要换一首」「他说换一首」会被 `_is_next_request` 按**结尾命中**当成一次换曲；② 「不要继续放了」会被 `_is_resume_request` 子串命中「继续放」当成**续播**（用户说「别放了」，音乐反而继续）；③ 「我们继续刚才的话题」同样被 `_is_resume_request` 认成「继续刚才」当成续播，放着音乐时抢走一次闲聊。口令层的 suppressed 语义就是为这三条设的：**明确判定「这不是口令」时，连老判句一起拦住**（`if suppressed: return False`）。
- **命中即执行、且不新开语义**：本层只把 `req["kind"]` 指定成四个动作之一，后面仍是 `route_music_command` 里同一条分派路径 —— 同一个回合快照（`_new_turn`）、同一套台账、同一批 `_handle_pause` / `_handle_resume` / `_handle_stop` / `_handle_next`。**没有新 handler、没有新状态键、没有新 HTTP**。
- **中文用「整句 / 结尾」，英文用「整句 token 相等」**：中文是尾重语序（「音乐停一下」），结尾命中才不会漏；英语动词前置、宾语可变（stop / stop it / stop the music），逐条列全整句比模糊前缀安全得多。两义读数写死在词形差别上：裸 `stop` = 停止、`stop for a moment` = 暂停（所以拉丁填充词里**不能**去掉冠词 a / the）。
- **硬口令只认整句**：裸「继续 / 接着」在闲聊里太常见（「我们继续」），按结尾命中会把普通对话吃成续播 ⇒ 归入 `COMMAND_ZH_EXACT`（整句才算）；「停下」同理。
- **非中文必须有音乐上下文**：`_command_ready` 对非 zh 先要 `_resume_context_active`（在途音乐 / 有效暂停点 / 最近一次音乐交互在 `RESUME_CONTEXT_TTL=300 s` 内）；`resume` 还要真有可续之物（在放 或 有有效暂停点，只有 `last_music_at` 不算）。英文裸 `stop` 这种日常词在外面被接管，就是灯控口令验收标准里最忌的「劫持闲聊」。
- **语言闸（本批真缺陷之一，套件抓到）**：`match_music_command("pause", "ja")` 起初会返回一次命中 —— 任何非 zh 语言都掉进拉丁分支。已在 `_match_command_kind` 顶部加闸：只有 `zh` / `en` / `es`（西语复用英文表）才进判定。本模块今天连 zh 以外都不进 `parse_request`，口令层不能比主路径更宽。
- **保守性**：`COMMAND_ES_WORDS` 只映射 13 个词，未映射的词**原样保留**（宁可不命中，也不靠猜）；否定 / 引用 / 转述 / 非音乐对象四种情况一律 fail-closed 交回角色 LLM；口令层不改任何播放状态，只调 B4 已有的四个动作。

## 5 离线证据（真实退出码）

| 装置 | 结果 | 证据文件 |
| --- | --- | --- |
| `tests/test_b5_offline.py`（R12-FINAL 基础离线套件，CAND 指 B5） | `CHECKS=148 FAILURES=0 RESULT=PASS`，RC=0 | `evidence/b5-offline-suite.txt` |
| `tests/test_b5_tags.py`（B2 校准套件 541 项） | `B5_TAG_CHECKS=541 FAILURES=0 TAGS_RESULT=PASS`，RC=0 | `evidence/b5-tags-suite.txt` |
| `tests/test_b5_close.py`（B3 的 close 语义套件） | `B5_CLOSE_CHECKS=28 FAILURES=0 CLOSE_RESULT=PASS`，RC=0 | `evidence/b5-close-suite.txt` |
| `tests/test_b5_media.py`（B4 的媒体套件 212 项：验证 B5 没把 B4 的交付/暂停/续播碰掉，含第二版新增的 C6/C7） | `B5_MEDIA_CHECKS=212 FAILURES=0 MEDIA_RESULT=PASS`，RC=0 | `evidence/b5-media-suite.txt` |
| `tests/test_b5_commands.py`（**本项新增**：口令矩阵 + 上下文守卫 + 路由接线，264 项） | `B5_CMD_CHECKS=264 FAILURES=0 CMD_RESULT=PASS`，RC=0 | `evidence/b5-commands-suite.txt` |
| `evidence/b5_verify.py`（**独立核对 243 项**，不复用上面五套断言） | `B5_VERIFY_CHECKS=243 FAILURES=0 B5_VERIFY_RESULT=PASS`，RC=0 | `evidence/b5-verify.txt` |

驱动 runner：`evidence/_run_b5_suites.py`（末行 `SUITES=5 FAILED_RC=0`）、`evidence/_run_b5_verify.py`（末行 `B5_VERIFY_EVIDENCE_WRITTEN=b5-verify.txt bytes=325`）。
候选里的口令块由 block 文件原样落盘（独立核对用「块首行定位 + 逐行相等 + `in SRC` 含末尾换行」三重断言）：`blocks/B5-COMMANDS.py.txt`（222 行 = 候选 `:3410-3631`）、`blocks/TESTB5-COMMANDS.py.txt`（= `tests/test_b5_commands.py` 逐字节相同）。

### 需求变更导致的断言更新

**本批没有弱化任何既有断言。** B2/B3/B4 四套套件在新生成器里只有版本串替换（候选路径、`import test_b5_offline`、标签名），独立核对 G 段用「先归一化版本串、再求 unified diff」实测四对派生套件的差异**为空**；`blocks/TESTB2-TAGS.py.txt`、`blocks/TESTB3-CLOSE.py.txt` 一个字节没动（`blocks/TESTB4-MEDIA.py.txt` 在 B4 第二版里改过 10 处，见 `CHANGES-B4.md` §3.5；B5 生成器只是原样派生，没再碰它）。

### 新增单测覆盖（`tests/test_b5_commands.py`，264 项）

- A 组表与形状：老三表是 B5 超集的子集、次序 = 今天 `parse_request` 的判句次序、en 形状合法、es 值域只落四个动作。
- B/C/D 组 zh：四动作 × ≥9 种自然说法正例；普通聊天提到口令词一律不接管（含 `我暂停一下工作`）；否定 / 转述 / 引用 / 说的不是音乐 ⇒ suppressed（含三条越权修复的原句）。
- E/F 组 en/es：四动作正例、英文两义（`stop for a moment` ⇒ pause、裸 `stop` ⇒ stop）、es 最小映射复用 en 判定并标注**未单独校准**。
- G 组 `_command_ready`：非中文无音乐上下文一律 False；`resume` 必须真有可续之物；zh 的 pause / stop 照旧交给 handler 自带守卫。
- H 组路由接线：命中即执行（只走对应 handler、不落 `_handle_play`）、未命中与被压制一律 False 且不触发任何动作。

### 独立核对的覆盖（`evidence/b5_verify.py`，243 项，A..I 段）

- A 产物（SHA / 字节 262185 / 5049 行 / LF / `compile` / 六个 SHA 常量）；B 口令层常量（zh 表次序与超集、pause∩stop 与 resume∩stop 皆空、硬口令表内容、反向说法表 >= 8 条、非音乐对象表以 `RESUME_BLOCK_WORDS` 打底、es 值域与 `para→stop`、en 四动作齐全）+ **14 个老表逐字未改** + **14 个冻结常量 + `MAX_DOWNLOAD_BYTES=16 MiB`**。
- C 结构：口令块逐行嵌入且恰好一次、`parse_request` 只调一次、superseded 早于 `parse_request`、`_command_ready` 早于 `if req is None:`、stop < pause < resume < `client_id_or_none()` < next < `_handle_play`、六个新函数定义都早于主路由、`parse_request` 与 B4 逐字相同。
- D 判句矩阵（**自己的样本，不复用套件词表**）：zh 正例 15 条 + 硬口令 2 条 + 反向说法 1 条 + 负例 6 条 + 压制 6 条；en 正例 13 条 + 负例 3 条；es 正例 5 条 + 负例 2 条；语言闸 `ja`/`fr`/`de`/`ru` + 空串。
- E 路由真跑（桩掉五个动作，只验谁被调到）：18 个用例，含 en 两义、被压制两条、无上下文两条、以及「总开关关」「MAC 不是目标设备」两条外层闸。
- F diff 范围：**防空转**（hunk 头解析必须 > 0）、3 个 hunk、**-0 纯增量**、新增行 owner 全在白名单内、模块级新增只落在插入区间（含块后横幅注释）、插入区之外只属于 `route_music_command`。
- G 派生文件与 20 行清单：口令套件与块文件逐字节相同、四套派生套件复用同一加载器且不指向 B4 候选、四对派生套件只差版本串、清单 20 行逐行核对哈希与字节、runner 覆盖五套。
- H 无降级标记（无 TODO/FIXME/XXX/HACK、无 `NotImplementedError`）+ 填充词与未映射词的真实行为（不去冠词、es 未映射词原样保留）。
- I 五份套件证据各自含 PASS 标记与计数，且去掉 `FAILURES=0` 后不含 FAIL。

## 6 容器门禁证据（gate 1 九套 + gate 2 十六例，全绿）

与 B4 同一台主机、同一套脚本、同一次运行（`tasks/_host_b4b5_gate1.sh` / `_host_b4b5_gate2.sh` / `_host_b4b5_pull.sh`）：

- **staging**：`4c66bb94…`（B5 候选）、`56c155db…`（B4 候选）、`96ddf454…`（R12-FINAL 对照）在宿主与容器内 SHA 与本地逐字节一致。
- **gate 1**：B5 五套（offline 148 / tags 541 / close 28 / media 212 / commands 264）**全部 rc=0、失败 0**，计数与本地一致；B4 四套同样全绿。
- **gate 2（B5 九例，全部 rc=0）**：`b5-close-inflight`、`b5-playing-switch`（3 轮 `--require-recovery`）、`b5-stop`、`b5-normal`、`b5-race`、`b5-never-finish`、`b5-late-first`、`b5-normal-lateeos`、`b5-entry-fault`、`b5-entry-stop`、`b5-entry-late-first`（后三例为 entry 探针；共 11 例含 B5）。跨播放换代轮证据：`STRICT_RECOVERY_RESULT … file_ws=500 subtitles=1 first_sent_for=<本回合 sid>`；停止用例 `STOP_RESULT … playing=false` 与 `STOP_SENTENCE spoken=true bounded_failure=false`。
- **只读生产**：跑前跑后生产路由 SHA 都是 `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`；零真实上游调用。
- 证据：`evidence/b4b5-container-gate.txt`（含 B5 十一例逐例关键行）。

**本批口令层当时的口径与负责人 2026-10-15「独立核对后」单 §2 不一致的地方**（已在 §10 列为待改，未改动本版）：裸 `stop` 被判为彻底停止；`language=es` 会接受英文 `stop / go on / next`。
## 7 diff 与 SHA

- `evidence/b4-to-b5.diff` = `9b5026e77fe0d96b323a7567153aa4a1e75da74daf6a5e2d684ce7ca95625e2d`（15189 B，3 hunk，+236 / -0）—— 基线是 B4 **第二版**（`56c155db…`）
- `evidence/r12final-to-b5.diff` = `cd405f7df286752f1918400a875c72abc12a0ad6ccaab81a00a10957cb370a97`（110321 B）—— 部署评审用（直接对比线上 R12-FINAL）
- `blocks/B5-COMMANDS.py.txt` = `f0e086b0354b029b2adb367950a24ca27a6eb587f0ff7f49589c3eb8da7c43e7`；`blocks/TESTB5-COMMANDS.py.txt` = `f144dfb673d557591d6444155002e8bd8829220a179b32eca4bea6d752f3f07c`
- `SHA256SUMS-B5.txt`：**20 行** —— 生成器产物 18 件（候选、prev、两个 diff、五套测试、suites runner、B4 候选、四套 B4 测试、R12-FINAL、两个 block 文件；其中 R12-FINAL 那一行的相对路径在 `music-merge-final/`，其余都在 `music-batch/`）+ 核对装置 2 件（`evidence/_run_b5_verify.py` = `88ba04cd…`/997 B、`evidence/b5_verify.py` = `5252f066…`/31408 B）。
- 两个 diff 由 difflib 生成、行尾自带换行 ⇒ 文件里段落头之后各有一行空行（人读与核对脚本解析都正常；**`git apply` 不适用**，回滚请用 `prev/B5-PREV-B4MEDIA.py` 整文件替换）。
- **顺序铁律**：核对装置两件也在清单里，`b5_verify.py` 会连自己的哈希一起校验 —— 改过核对脚本必须**重跑生成器**刷新那两行，再重跑核对与五套套件。

## 8 回滚口径

- 本项**未部署**，无需回滚。
- 若日后部署后要回滚：单文件替换回 `prev/B5-PREV-B4MEDIA.py`（= B4 候选；部署前先把线上模块备份到 `/opt/xiaozhi/backup/`），只 recreate voice 容器，核对宿主 / 容器内 SHA；compose、env、挂载、gain 一律不动。
- 口令层是**纯新增判定 + 分派**（+236 / -0，没有改任何既有行）⇒ 回退到 B4 候选即回到逐字相同的行为；B4 的时长 / 分段旋钮（`AITOY_MUSIC_MAX_SECONDS`、`AITOY_MUSIC_SEGMENT_SECONDS`、`AITOY_MUSIC_PREFETCH_SEGMENTS`、`AITOY_MUSIC_RESUME_TTL`）不受本批影响。

## 9 已知限制（如实，不硬凑）

- **口令层的容器证据是「旧口径」的**（见 §6）：gate 2 的 stop 用例验证的是「裸 `stop` = 彻底停止」，与负责人 2026-10-15「独立核对后」单 §2 的要求（裸 `stop` 保留暂停点、显式 `stop playing` 才结束）不一致；语言隔离（`language=es` 不得接受英文口令）同样未做，见 §10。
- **西语未单独校准**：只做 13 个词的最小映射并复用英文判定与守护（`DESIGN-VOICE-COMMANDS.md` §8 第②条待确认；如需独立口令，随 es 批另开）。
- **板端（固件）本批不动**：设计 §5 已列清单 —— 「播放期关上行音频（`input=false`）**必要**」「播放期不检测唤醒词必要（AEC 前提下可放开）」「ASR 断流是上一行的后果」，以及待板侧量化的三个值（额外 CPU / 功耗、自播残留到 ASR 的量级、说出口令到云端收到音频的端到端时延）。**云端证据不能替板端结论**。
- **播放中能否听见口令**（总单 §5 第 2 条的核心）因此仍是待验：本批交付的是「听见之后一定能正确执行」，不是「板端一定听得见」。
- **`DESIGN-VOICE-COMMANDS.md` §8 三条待负责人确认**：① 英文裸 `stop` = 停、`stop for a moment` = 暂停；② 西语本批复用英文判句；③ 板端是否允许用半双工（检测到人声临时降音量）作为 AEC 未落地前的过渡。
- **裸「停」仍不是口令**（与 B4 一致）：既不在停止表也不在暂停表，交回角色 LLM；“停”单字歧义太大，本批不动。
- **非中文口令必须有音乐上下文**（`RESUME_CONTEXT_TTL=300 s`）：上下文过期后说英文 `stop` 不接管，这是刻意的保守选择。

## 10 本单剩余

总单 §2 六项：小项 2 / 3、项 1、大项 4/5、§5 均已有候选、离线证据与**容器门禁**（gate 1 九套 + gate 2 十六例全绿） ✅。

按负责人 2026-10-15「独立核对后」执行单，口令层还需一次**口径修订**（下一版候选 B6）：

1. **裸 `stop` 语义**：用户口径是「暂停→stop，继续→go on，换→next」⇒ 裸 `stop` / `stop for a moment` = 暂停（保留续播点）；只有显式 `stop playing` / `stop the music` 才彻底停止并丢弃续播点；无音乐上下文的普通聊天不接管。
2. **语言隔离**：现在 `language=es` 会接受英文 `stop / go on / next`。改成共享算法 + **按语言的词表 / 否定 / 引用规则**：西语正例、英文反例都要有测试；`es` 按灯控现行规则（或随 es 批给独立表），不得把「es 复用 en」写成已验三语。
3. 跟着更新：命令块与其继任生成器、派生套件（新增 stop 语义与语言隔离用例）、独立核对，以及容器探针的**语言反例**。
4. 媒体路径侧另需新探针（见 `CHANGES-B4.md` §10）：>30 s 多段连续播放、暂停保偏移、同曲续播不重选、彻底停止清续播点、换曲、曲终只收尾、producer 背压（FILE / text / before_stop backlog）。

之后按总单 §3 做**唯一一次**真机试听（9 条，含「播放中口令三连」）；固件侧清单与统一真机操作单随下一版一起交。本批**不部署**下一版。
