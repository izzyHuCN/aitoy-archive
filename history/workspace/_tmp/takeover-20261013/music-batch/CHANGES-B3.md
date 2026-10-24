# B3 交付说明（总单 §2 第 1 项：close 之后不再新起下载）

日期：2026-10-15（Asia/Shanghai）。来源：`发给主Harness_音乐总批_收口与第二批_20261015.md` §2-1。
状态：**候选已产出、离线全绿、容器门禁全绿、未部署**（部署与真机试听按总单 §4：全部修复项完成后的唯一一次试听）。

## 1. 一句话

把「连接已关闭」真正纳入音乐的**下载与发布路径**：`stop_event` 并入发布判据 `_current()`，并在下载前显式判活 —— 
close 之后不再新起 HTTP 下载、不再往已关闭的队列排文本/音频。候选 `e6400cbf…` 与生产 `96ddf454…`（R12-FINAL）隔离；
三套离线装置 + 独立核对 + 容器 23 例矩阵全绿，生产哈希前后未变。

## 2. 候选与生产隔离

| 角色 | 文件 | SHA256 | 字节 |
| --- | --- | --- | --- |
| 本批候选 | `code/aitoy_music_route.B3-CLOSE.py` | `e6400cbf5a5a3d9e881d5d34accf093fed31e75255498a5d67f03f9cc85ba4dc` | 206713 |
| 上一批基线（= B2 候选） | `code/aitoy_music_route.B2-CALIB.py` / `prev/B3-PREV-B2CALIB.py` | `2856383202833ba3c151bde979c49fa4251e72c2cfaf56af397b3433169f1694` | 204774 |
| 生产（线上仍为） | `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |

候选是 **LF**（4008 行，与 B2/R12-FINAL 一致）；`prev/B3-PREV-B2CALIB.py` 与 B2 候选逐字节相同（回滚用）。
本项**不改 env、不改 compose、不改挂载、不改 gain**，B2 的 14 步改动原样保留。

## 3. 改了什么（生成器 5 步替换；B2→B3 共 5 个 diff 变更区、61 行）

| # | 变更 | 落点（B3 行号） | 增/删行 |
| --- | --- | --- | --- |
| 1 | 头部变更记录加一条 B3 说明 | `:3` | +5 / -0 |
| 2 | 新增 `_conn_closed(conn) -> bool`：`event = getattr(conn, "stop_event", None)`，None 或 `is_set()` 抛异常一律 `return False`（宁可保持旧行为，也不误杀正常播放） | `:2095` 起（插在 `def _current(` 之前） | +19 / -0 |
| 3 | `_current` 的判据说明串 `abort/close` -> `abort/close/stop_event` | `:2119` | +1 / -1 |
| 4 | `_current` 返回式在 `and not getattr(conn, "close_after_chat", False)` 之后并入 `and not _conn_closed(conn)`（含一行注释） | `:2132` | +2 / -0 |
| 5 | 下载前显式判活：`if _conn_closed(conn):` + 注释（前一道判据在 probe 复核处，close 可能正好落在两者中间）+ `logger.info("[aitoy music] download skipped: connection closed sid={}", sid)`（`:3610`）+ `state["download_skipped_for"] = sid`（`:3611`）+ `return` | `:3607-3612`，其后紧接 `t_dl0 = time.monotonic()`（`:3613`）与 `download_bytes = await asyncio.wait_for(`（`:3614`） | +6 / -0 |
| 6 | **不动的**：B2 的 14 步全部保留（词表/别名/空页补偿/kinds/台账）、30 s 上限、`STOP_PATTERNS`、`probe_total_budget()`、发送节奏、8 秒字幕门、gain、18 个文案常量 | 冻结契约（独立核对 15 条带计数逐条断言） | 0 |

## 4. 为什么（先看生产事实，再修）

- **`stop_event` 的生产事实**（只读核对，宿主 `/opt/xiaozhi/patches/connection.py` 与容器内 `/opt/xiaozhi-esp32-server/core/connection.py`，80544 B，两者一致）：
  `core/connection.py:124 self.stop_event = threading.Event()`（每个连接自带）；**置位点只有三处** —— `:1622-1623`（`close()` 里「触发停止事件」）、
  `:1683-1684`（`close()` 的 finally「确保停止事件被设置」）、`:1756-1759`（`_check_timeout()` 超时关闭）；
  **正常回合结束不置位**（那种情况靠 `client_abort` / `close_after_chat` / `sentence_id` 判）⇒ 把它并进发布判据不会误伤正常播放。
  另：`stop_event` 在 B2 候选里**一次都没出现**（模块从不看它），这就是本项之前「close 后还能新起下载」的根因。
- **现象（容器夹具，同一探针同一轮）**：R12-FINAL 对照 RC=4，红行 `AssertionError: ... CLOSE: a new background download started after real close`，
  `CLOSE_POST_WORK_V2{new_downloads:1, in_flight_finishes:1, teardown_queue_puts:3, last_activity_ms:8894.0}`；
  夹具里合成下载**在真实 close 之后**才开始（`FAKE_DOWNLOAD_BEGIN/END` +0.699/+0.820，旧 sid），随后 intro-late 分支在 +8.889 往（已关闭的）队列排 3 条 `TEXT_QUEUE_PUT`（新 sid），+12.893 才收尾。
- **修法取两层**：① 判据层 —— `_current()` 覆盖发布/存活路径的每个检查点（13 个 `_current(` 调用点），关闭后不再排文本、不再记交付；
  ② 落点层 —— 下载前显式判活，保证 close 恰好落在「probe 复核」与「下载」之间时也**绝不发起新 HTTP**（本项红线的字面要求）。
- **保守性**：`_conn_closed` 只在「属性存在且 `is_set()` 为真」时返回 True；没有该属性（离线假连接）、属性为 None、`is_set()` 抛异常 ⇒ False。
  这也是三套离线套件（148 / 541 / 28 项）在 B3 下仍全绿、行为零漂移的原因。

## 5. 离线证据（真实退出码）

| 装置 | 结果 | 证据文件 |
| --- | --- | --- |
| `tests/test_b3_offline.py`（R12-FINAL 基础离线套件，CAND 指 B3） | `CHECKS=148 FAILURES=0 RESULT=PASS`，RC=0 | `evidence/b3-offline-suite.txt` |
| `tests/test_b3_tags.py`（校准套件，541 项；含确定性修复） | `B3_TAG_CHECKS=541 FAILURES=0 TAGS_RESULT=PASS`，RC=0 | `evidence/b3-tags-suite.txt` |
| `tests/test_b3_close.py`（**本项新增**：close 语义与下载前判活） | `B3_CLOSE_CHECKS=28 FAILURES=0 CLOSE_RESULT=PASS`，RC=0 | `evidence/b3-close-suite.txt` |
| `evidence/b3_verify.py`（**独立核对**：不复用上面三套断言） | `B3_VERIFY_CHECKS=181 FAILURES=0 B3_VERIFY_RESULT=PASS`，RC=0 | `evidence/b3-verify.txt` |

三套装置的驱动 runner：`evidence/_run_b3_suites.py`（末行 `SUITES=3 FAILED_RC=0`）、`evidence/_run_b3_verify.py`（末行 `B3_VERIFY_EVIDENCE_WRITTEN=…`）。
`tests/test_b3_close.py` 由 block 文件 `blocks/TESTB3-CLOSE.py.txt` 落盘（两份逐字节相同）。
B3 派生的校准套件在确定性修复后**8 连跑 0 失败**（修复说明见 `CHANGES-B2.md` 的补记：只改测试工具、B2 模块 SHA 未变）。

### 新增单测覆盖（`tests/test_b3_close.py`）
- C1 `_conn_closed` 5 种语义（无属性 / None / 未置位 ⇒ False，置位 ⇒ True，清除后再判 ⇒ False）。
- C2 关闭判据并入 `_current`：未置位 True → 置位 False → 清除 True；且 `client_abort` / `sentence_id` / `gen` 旧判据未被削弱。
- C3 close 落在 `music_dir` 钩子（= probe 复核之后、下载之前）⇒ `_http_download` 零调用、`download_skipped_for == sid`、`state["files"]` 空、目录无残留、日志含 `download skipped`、**没有** drop stale probe（证明落点正确）。
- C4 正例（未关）⇒ 恰好 1 次下载（判活不误杀正常播放）。
- C5 close 落在 probe 内 ⇒ `cancelled_seen == [False, True]`、不发下载、一个字不说、日志为 drop stale probe。

### 独立核对的覆盖（`evidence/b3_verify.py`，181 项）
- 13 件产物 SHA + 字节；LF / 结尾换行 / 内存 `compile` / AST（`_conn_closed` 1 参、1 个 `getattr`、3 个 `return`、1 个 `except`）。
- 15 条冻结串**带计数**（含 `("            nxt = 0", 2)` 这种重复项）；7 条新代码串；`_conn_closed(` 出现 3 次、helper 在 `def _current(` 之前、判活块落在 `state["files"].add(str(wav))` 之后且在 `download_bytes = await asyncio.wait_for(` 之前。
- `_current` 块内 6 条旧判据逐条在位、关闭判据只并入一次；B2 的别名/词表/空页补偿/kinds 接线仍在；模块数据 `HARD_MAX_PROBE=5`、`max_probe()=3`、`empty_retry()=2`、`probe_total_budget()=18.0`、`DEFAULT_MAX_SECONDS=30`、所有条目 `verified is True`。
- parse 行为 6 例、`_conn_closed` 6 例、`_current` 8 例（含关闭置位后 False、清除后 True）。
- diff 恰好 5 个 hunk（增/删行 `5/0、19/0、1/1、2/0、6/0`）、唯一被删的行含 `abort/close`、新增行不碰任何冻结契约；派生文件指向 B3、close 单测与 block 逐字一致、两套 tags 副本都含确定性修复串；无 `verified=False`；三份离线证据文件在位且含通过行。

## 6. 容器门禁证据（新增：close-inflight 对照 + 23 例回归矩阵）

装置与隔离（只读生产；staging 在容器 `/tmp/codex-merge-final/`）：

| 角色 | 容器内 SHA256 |
| --- | --- |
| 候选 | `e6400cbf5a5a3d9e881d5d34accf093fed31e75255498a5d67f03f9cc85ba4dc`（与本地逐字节一致） |
| 边界探针 `probe_boundary_events_v2.py` | `43207b1c7172ee810c7c013cc82a8de6013157487329ad85ad0e35d49fb29988` |
| 夹具 helper `_prove_dup_fix.py` | `25cf03b390f980c03ef6ee3dd692c48cfe1cc766cd4eee1be15e31d25f52ce60` |
| `_probe_layer2_cand_two_turns.py`（f16 装置） | `2bfa5625f59a10b6e018a2f1bc602f805edaf35952cce480114acc8a4c87d5f7` |
| `probe_entry_recovery.py`（入口装置） | `3fb6d019441bf9294f79e3310125339c2ac08ccfd26c594e5c054e98fbdfb4fe` |
| 生产 `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（跑前跑后都是它，本轮一次没写） |

### 6.1 close-inflight 对照（同一容器、同一探针、只换 `--music` / `--expect-sha`）

| 被测 | RC | `REAL_CLOSE_DONE` | `CLOSE_POST_WORK_V2` |
| --- | --- | --- | --- |
| **B3（本项候选）** | **0** | `stop_event=true` | `new_downloads:0, in_flight_finishes:0, teardown_queue_puts:0, last_activity_ms:0.0, limit_ms:20000.0, max_queue_puts:6` |
| R12-FINAL（对照，今天线上） | **4** | `stop_event=true` | `new_downloads:1, in_flight_finishes:1, teardown_queue_puts:3, last_activity_ms:8894.0` + `AssertionError: ... CLOSE: a new background download started after real close` |

红仍然可复现地红在对照上、绿是新候选的表现 ⇒ 本项修复在容器门禁上由红转绿。证据：`evidence/b3-close-inflight-b3.txt`、`evidence/b3-close-inflight-r12final-control.txt`、退出码 `evidence/b3-close-inflight-quick.exit.txt`（`close-inflight-b3 0` / `close-inflight-r12final-control 4`）。

### 6.2 回归矩阵 23/23 rc=0（只读生产）

| 组 | 例（全部 rc=0） |
| --- | --- |
| boundary（5） | playing-switch、stale-protocol、stale-protocol-b、stale-protocol-c、**close-inflight** |
| f16（9） | race-f16、neverfinish-f16、stop-b1-f16、stop-b2-f16、latefirst-f16、lateeos-f16、normal-f16、defaultbounds-f16（无 bounds）、introlate-f16 |
| entry（5） | intro-late、late-first、fault-recovery、stop-normal、stop-fault |
| default（4） | never-finish、stop-normal、stop-fault、normal（全部 `--entry-auto-abort`、无 bounds） |

boundary/f16/entry 组按历史脚本口径带 short bounds（`SETTLE/CANCEL/STOP_BOUND=3`、`ANNOUNCE_BOUND=4`），default 组无 bounds。
证据：`evidence/b3-container-gate.txt`（含 staging 与生产哈希、每例关键行、四组退出码）、`evidence/b3-container-matrix.exit.txt`、`evidence/b3-container-census.txt`。

**帧流量佐证**（防「全绿是因为什么都没发生」）：`b3-container-census.txt` 逐例统计 `ENCODED_FRAME` / `WS_OPUS` / `AUDIO_QUEUE_PUT` —— 例如 f16-normal `506/506/511`、boundary-playing-switch `1506/524/1512`、entry-fault-recovery `1010/510/517`；只有 close-inflight 是 `0/0/0`（设计如此：close 发生在音频之前）。

## 7. diff 与 SHA

- `evidence/b2-to-b3.diff` = `22234a81744b5fe517c1f8860a146b93c5c47d09e51772d39b00a93dda4ccac3`（3513 B，61 行，5 个 hunk，已逐行核对 = 恰好上面 5 个变更区）
- `evidence/r12final-to-b3.diff` = `71ef6dff75b572472b2090306fd2aad3589d7d600087fbead542ace96bf1fdf3`（31607 B）——部署评审用
- `SHA256SUMS-B3.txt`：候选、prev、两个 diff、三套测试、两个 runner、block、B2 代码、B2 两套测试、R12-FINAL 共 14 件

## 8. 回滚口径

- 本项**未部署**，无需回滚。
- 若日后部署后要回滚：单文件替换回上一版（`prev/B3-PREV-B2CALIB.py` 即 B2 候选；部署前先把线上模块备份到 `/opt/xiaozhi/backup/`），
  只 recreate voice 容器，核对宿主/容器内 SHA；compose、env、挂载、gain 一律不动（B3 也不改这些）。

## 9. 已知限制（如实，不硬凑）

- helper 与 `def _current(` 之间只留 1 个空行（PEP8 E302 风格小瑕疵，功能无碍，未改以免为 1 行格式扩大 diff）。
- 判活是「读取即判」：close 恰好落在判活语句与 asyncio 调度之间（微秒级窗口）时下载仍可能发起；这种极窄情况下结果会被后续 `_current` 判据丢弃，不再排文本/音频（与本项之前的丢弃口径一致）。
- 容器夹具覆盖的是**显式 close** 路径（`close()` 的两个置位点）；`_check_timeout()` 超时关闭（`:1756-1759`）用的是同一个 `stop_event`，未单独造夹具。
- 边界/回归模式跑的都是假 TTS / 假下载（证据「只到 WS 发送」），真机音频链路未验证（本批不部署）。
- 板端（收音/AEC）不在本项范围，清单随 §2-5 交付。

## 10. 本单剩余

小项 1（close 后新起下载）✅ 本项完成 → 大项 4/5（暂停续播 + 完整播放）：方案与需求变更点已成文 `DESIGN-PAUSE-RESUME-FULLPLAY.md`（sha `4fc9bf0ec8d71cf5a32f0f9f86a13ffcb9d068b5cdc3754d707b842838032a65`），**待确认后实现与验证** →
§5 口令体系（灵敏 / 播放中可用 / 三语 / 板侧清单）⇒ 全部完成后再做**唯一一次**真机试听（总单 §3）。
