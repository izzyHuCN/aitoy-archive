# R12-FINAL 音乐修复合并版 —— 部署评审包

日期：2026-10-15 ｜ 状态：**未部署**（本文档只提交评审，部署与真机试听等用户放行）
基准：生产音乐模块 = `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0`（R11，134595 B，10-14 18:21 上线）

## 0. 结论摘要

- 合并版 = **R12 音乐看门狗候选**（`8c9cd410…`，190714 B）+ **入口/会话映射修复**（`session-map-only.diff` `f2bba16e…`，4 hunk / +26 / −0）。
- 最终 SHA：**`96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`**（192341 B）；与 10-15 评审过的入口候选 `96ddf454…` 逐字节相同（即评审对象未变，本轮只补齐验证）。
- 本轮**在最终 SHA 上重跑**（不搬用任何旧 SHA 的全绿结论）：离线回归 8/8 套（契约 v2）、层二 f16 九例 9/9、入口五项 5/5、默认 bound 四例 4/4、本地三套单测（148 / 7 / 5 例）全绿。
- 门禁 ①②（播放中被超车 / 迟到回包 / 真实 `close()`）：装置 v1 三例全红，红因已定位为**断言比冻结契约严**（旧轮有界尾部 5 帧≈0.30 s；`close` 后的线程内收尾工作）。按契约重导的 v2（**修正跑步器漏传 `--entry-auto-abort`** 后重跑）结果：**超车绿**（尾部 5 帧 / 297.9 ms，配额 16 帧 / 1000 ms；严格恢复 500 帧）、**迟到回包绿 ×3**（注入后旧 sid `ws_json_frames=0`，末轮均 500 帧）、**`close` 侧 1 项红**：`close` 完成 +0.700 s 后候选仍**新起一次音乐下载**，其余（≤13.0 s 有界收尾、状态全清、发送被拒 3 次）均绿。裁定选项见 §4.4。
- 生产仍为 R11（`f05d7300`），hook `45652540`、compose `6dfc590f` 不变；本轮**未部署、未重启、未占板**。

## 1. 交付物（哈希 / 大小 / 位置）

| 件 | SHA256 | 字节 | 本地路径（`C:/AITOY/_tmp/takeover-20261013/music-merge-final/`） |
| --- | --- | --- | --- |
| FINAL 模块 | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 | `code/aitoy_music_route.R12-FINAL.py` |
| PREV（回滚目标） | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0` | 134595 | `prev/aitoy_music_route.PREV-R11.py` |
| 冻结 R12（对照） | `8c9cd4102bb1e978078ed758c0edc77d3545436933add67ce2a04815f147071e` | 190714 | `ref/aitoy_music_route.PREV-R12-FROZEN.py` |
| 入口候选（评审版） | 同 FINAL | 192341 | `ref/aitoy_music_route.ENTRY-CAND-reviewed.py` |
| 增量 diff（R12→FINAL） | `f2bba16eb98deed1e4f9612722ad22d31efeb80bff14f0c0538cd59a15b3e72d` | 2878 | `evidence/r12-to-final.diff` |
| 全量 diff（R11→FINAL） | `d18cee385c2e5f2f6cad9b72698cd3b15a272d5f1f0009be2df07d81ab8bb71f` | 63839 | `evidence/r11-to-final.diff` |
| 合并报告 | `1e34662c752f5fca799548d2bf5785e845dc754d8bfb0b098a6e7ff36d6a1963` | 1047 | `evidence/merge-report.txt` |
| 生成器 | `116b75e78bfa29b83ad78eca9935a66ea953c69cae703dbf7ca3938926ef56cc` | 9020 | `make_merge_final.py` |
| 离线回归套件 | `6aca585d95aa8c2d191aaeae1947cb0c69022efcfb0ed57bc6309bebd864f9af` | 41803 | `tests/test_final_offline.py` |
| 映射单测 | `9a27c732ed65aa9e71abed0ee8052f227e87a2a3811fff3014d2fe216d9672b9` | 2132 | `tests/test_final_session_map.py` |
| 校验和清单 | — | — | `SHA256SUMS.txt` |

运行副本：容器 `xiaozhi-esp32-server:/tmp/codex-merge-final/`（模块 sha 已复核 = FINAL）；宿主 `8.138.210.26:/tmp/_mv11/`（证据与跑步脚本）。

## 2. 变更内容

`evidence/r12-to-final.diff`（+26 / −0，4 个插入点，src_lines 2098..2097 / 2140..2139 / 2249..2248 / 3095..3094）：

1. 实例字段 `self._orig_start_session = None`（`__init__` 区）。
2. `_process_before_stop_play_files` swap 之后，仅当 `self.tts` 有 `start_session` 时把本实例方法包装成 `_start_session_preserve_pending`（不碰全局类）。
3. 新方法 `_start_session_preserve_pending(session_id, ...)`：先 `await` 原方法；仅当「已安装」且 `conn.sentence_id == session_id` 且存在**未确认/未撤销/未过期** pending，且 provider 映射缺失时，经原 `store_tts_text` 写回（保留 150 字上限）；不额外发 FIRST、不覆盖已有 provider 文本。
4. 入口 `install_reply_limit(...)` 之后、FIRST `_put` 之前插 `_watch_for(conn, tts)`（只包当前 provider 实例）。

**未改**：全局 provider 类、gain 0.25、8 秒字幕门、路由白名单、近期过滤（`6c9f7b51` 继续独立冻结）、天气/新闻/灯控/三工具。
全量对照用 `evidence/r11-to-final.diff`（R11 线上版 → FINAL，+1141 / −5）。
合并双路径核对（`evidence/merge-report.txt`）：自写 diff applier（严格上下文比对）与 `difflib.SequenceMatcher` 独立覆盖核对一致 —— `changed regions=4 covered_by_hunks=4 adds=26 dels=0`（丢 hunk 无法通过）。

## 3. 验证记录（全部在 FINAL 上重跑）

### 3.1 层二 f16 九例（`final-f16.exit`：9 例全 0；短 bound：settle/cancel/stop=3 s、announce=4 s）

| 用例 | mode / 参数 | opus_sent | released_frames | subtitles | max_settle_ms | bound_sum | AssertionError |
| --- | --- | --- | --- | --- | --- | --- | --- |
| race-f16 | race, 3 轮, gap 0.5 | 506 | 500 | 1 | 33373 | 41.0 | 0 |
| neverfinish-f16 | never-finish, 3 轮 | 10 | 0 | 2 | 21723 | 41.0 | 0 |
| stop-b1-f16 | stop, 2 轮 | 16 | 0 | 1 | 2236 | 41.0 | 0 |
| stop-b2-f16 | stop + fail-round 2 | 8 | 0 | 2 | 5081 | 41.0 | 0 |
| latefirst-f16 | late-first, tts-delay 2 s | 506 | 500 | 1 | 32274 | 41.0 | 0 |
| lateeos-f16 | normal + 迟结束 2 s | 506 | 500 | 1 | 33269 | 41.0 | 0 |
| normal-f16 | normal, 2 轮 | 506 | 500 | 1 | 31261 | 41.0 | 0 |
| defaultbounds-f16 | normal, 2 轮，**无 bound env** | 506 | 500 | 1 | 31259 | **58.0** | 0 |
| introlate-f16 | intro-late, tts-delay 10 s | 4 | 0 | 0 | 13429 | 41.0 | 0 |

### 3.2 入口五项（真实入口 + entry-auto-abort，`final-entry.exit`：全 0，`MATRIX_RC=0`）

| 用例 | mode / 参数 | opus_sent | released_frames | max_settle_ms | 恢复断言 |
| --- | --- | --- | --- | --- | --- |
| intro-late | intro-late, tts-delay 10 s | 4 | 0 | 13423 | — |
| late-first | late-first + require-recovery | 506 | 500 | 32267 | `STRICT_RECOVERY_RESULT`（file_ws=500、subtitles=1、first_sent_for=queued_for） |
| fault-recovery | never-finish + fail-round 2 + require-recovery | 510 | 500 | 31375 | 同上 |
| stop-normal | stop, 2 轮 | 16 | 0 | 2237 | — |
| stop-fault | stop + fail-round 2 | 8 | 0 | 5073 | — |

### 3.3 默认 bound 四例（**无任何 bound env**，即生产默认，`final-default.exit`：全 0，`MATRIX_RC=0`）

| 用例 | mode / 参数 | opus_sent | released_frames | max_settle_ms | bound_sum |
| --- | --- | --- | --- | --- | --- |
| never-finish | never-finish + fail-round 2 + entry-auto-abort + require-recovery | 510 | 500 | 31381 | 58.0 |
| stop-normal | stop, 2 轮 + entry-auto-abort | 16 | 0 | 2236 | 58.0 |
| stop-fault | stop + fail-round 2 + entry-auto-abort | 8 | 0 | 14082 | 58.0 |
| normal | normal, 2 轮 + entry-auto-abort | 506 | 500 | 31266 | 58.0 |

⇒ 覆盖执行单第 4③ 条「默认 bound 的 never-finish / cancel / stop 墙钟」：四个异常/正常回合全部在默认 bound 内收口，无挂死。

### 3.4 本地套件（`music-merge-final/evidence/`）

| 套件 | 结果 | 证据文件 |
| --- | --- | --- |
| 离线回归（契约 v2，148 项） | `CHECKS=148 FAILURES=0 RESULT=PASS`（exit 0） | `final-offline-suite.txt` |
| 会话映射单测（7 例） | `SESSION_MAP_CASES=7 PASS`（exit 0） | `final-session-map-unit.txt` |
| 回滚失败注入演练（5 例） | `ROLLBACK_DRILL_CASES=5 FAILURES=0 ROLLBACK_DRILL_RESULT=PASS`（exit 0） | `final-rollback-drill.txt` |
| 8 套既有回归（`r12-entry-review/run_legacy_final.py`） | `LEGACY_FINAL_SUITES=8 PASS=8 LEGACY_FINAL_RESULT=PASS`（8 套 RC 0） | `r12-entry-review/evidence/legacy-final-*.txt` + `legacy-final-results.json` |

8 套回归的约束：两份 v2 契约文件哈希冻结（`base/selftest_music_loading.py` = `a96bacbbee2e1c15f0f58c2aecbffed641a6245cecdf16b610c4ffe4996057d8`、`intent7/selftest_music_intent.py` = `8892ed0e1540a9ceebaa503dca6162a5f031720b1fa4cd22009251921b7fa1ab`），并断言「v2 副本除这两份契约文件外与源目录逐字节相同」「源目录前后未变」「ENTRY-CAND 字节 == FINAL」。原红日志（L5a / H6）保留作对照。

### 3.5 与 R12 旧候选的行为对照（仅对照，不作为本轮结论）

- `neverfinish-f16`（纯 never-finish，不注入失败）：R12 候选 = released_frames 0 / subtitles 1 / 第三回合 9722 ms；FINAL = 0 / 2 / 21720 ms。两版 `AssertionError` 均 0、均在 bound sum 41 s 内；差异未定位（单次运行样本，属异常路径时序差异）。**注意**：R12 交付说明 §3 表把该例记作「音乐帧 500」，实为 `--fail-round 2` 恢复型例；本轮 FINAL 已分别覆盖「纯 never-finish」与「fail-round 恢复」两型。

## 4. 未覆盖门禁 ①②（播放中被超车 / 迟到回包 / 真实 close）

### 4.1 装置与触发保真度

`r12-entry-review/probe_boundary_events.py`（v1，sha `7976e0323b7cfdafda508c3722daa799c87245a5edf3f2f571d3fec0237222ae`，宿主/容器同哈希）：

- 超车**不是**固定间隔触发：`cross-playing` 等**真实首个 FILE WS 帧**（条件 `WS_OPUS` 且 `source_sid==queued_for` 且 `source` 以 `FILE:` 开头）后才触发真实入口自动中止；
- `--inject-stale` 在**同一条保留的上游 socket** 上注入真实协议帧（PCM + SessionFinished，旧 sid），记录 `same_socket: true`；TTS 观测 sid 取真实协议 sid，不把迟到 PCM 贴到当前 sid 上；
- `close-inflight` 用 AST 抽出并执行**真实** `close()`（`/opt/xiaozhi-esp32-server/core/connection.py`，`connection_sha=4419df1d…` 与生产一致）。
- 触发真实中止要求跑步器传 `--entry-auto-abort`：不传时真实 `startToChat` 根本不会执行，`ENTRY_ABORT_*` 事件数为 0，超车断言必然拿不到中止点，`close` 例也会走另一条发歌路径。v1 跑步器传了该开关；**v2 首轮漏传 ⇒ 该轮结果作废**（证据以 `-noflag` 后缀保留），修正后重跑见 §4.3。

### 4.2 v1 结果：三例全红（`final-boundary.exit`：4 / 4 / 4，`MATRIX_RC=1`）

- `playing-switch`（超车 ×2）：旧 sid 在 `ENTRY_ABORT_END` 之后各 5 帧，间隔 ~60 ms（+0.055 / +0.116 / +0.177 / +0.237 / +0.297 s，`source=FILE:<old_sid>:5..9`），尾长 ≈0.30 s，随后停止；断言原文「abort 后零帧」→ 红。同轮其余全绿：`unmapped_frames 0`、`subtitles 1`、`subtitle_duplicates 0`、`subtitle_orphans 0`，末轮严格恢复绿（file_ws=500）。
- `stale-protocol`：唯一红因是同一句尾帧断言；**迟到协议帧本身未产生任何新问题**（未复活旧 sid、无 unmapped、无 subtitle orphan/duplicate，注入确认 `same_socket=true`）。
- `close-inflight`：`close` 后共 5 个事件 = 1 次合成下载（`FAKE_DOWNLOAD_BEGIN` 在 `REAL_CLOSE_DONE` **之后 +0.700 s** 才发生，+0.824 s 完成 —— 与 v2 重跑计时一致；旧读法「close 前已在飞」已按时间戳纠正）+ 本回合自身有界收尾的 3 次显示兜底入队（+8.90 s）；收尾在 +13.0 s 结束，快照 `task_done=true, queued_for=null, files=0, release_alive=false, settle_alive=false`；断言原文「close 后零 download/queue 事件」→ 红。close 后的两次发送被夹具拒收并如实记录（`SEND_AFTER_CLOSE_REJECTED`）。

**定位**：R12 冻结契约承诺的是**有界收尾**（settle / cancel / stop 界内），从不承诺 abort 瞬间硬停；v1 断言（零帧、零事件）比契约严。

### 4.3 v2 断言（按契约重导）与结果

`r12-entry-review/make_boundary_probe_v2.py`（消费 v1 字节，不改 v1）→ `probe_boundary_events_v2.py` sha **`43207b1c7172ee810c7c013cc82a8de6013157487329ad85ad0e35d49fb29988`**（宿主 `/tmp/_mv11/` 与容器 `/tmp/codex-merge-final/` 同哈希）。

v2 相对 v1 的改动（仅断言口径，触发布局不变）：

- 超车侧：尾部配额 **≤16 帧且 ≤1000 ms**，**超过配额任意一帧即失败**（跑飞仍会被抓住）；仍要求「每次超车都由真实首帧触发」「真实入口自动中止存在」。
- 迟到侧：新增断言「注入后不得有旧 sid 的 WS 帧被复活」并记录 `STALE_AFTER_INJECTION`。
- close 侧：**禁止 close 后开始新的下载**；本回合有界收尾上限 **≤20000 ms**、显示兜底入队 **≤6 次**；快照断言（task_done / files=0 / 无存活 release·settle 任务）不变。

结果（修正跑步器后重跑，`final-boundary-v2.exit` = `probe 43207b1c7172ee81` / playing-switch **0** / stale-protocol **0** / stale-protocol-b **0** / stale-protocol-c **0** / close-inflight **4** / `MATRIX_RC=1` / `BOUNDARY_V2_DONE`）：

- **超车（playing-switch）绿**：两次超车均由真实首帧触发；旧 sid 尾部 `OLD_SID_AFTER_ABORT{frames:5, tail_ms:297.9, late_frames:0}` 与 `{frames:5, tail_ms:294.4, late_frames:0}`（配额 16 帧 / 1000 ms）；末轮 `STRICT_RECOVERY_RESULT{file_ws:500, subtitles:1, first_sent_for=own sid}`。
- **迟到回包（stale-protocol）绿 ×3**：三次注入均 `same_socket=true`，注入后 `STALE_AFTER_INJECTION{ws_json_frames:0}`（旧 sid 未复活、无 unmapped、无字幕重/孤），三次末轮均 `file_ws:500, subtitles:1`。⇒ 首轮 v2 的「159/500 帧」是**装置侧漏传开关所致，非候选缺陷**（重复三次不复现）。
- **`close`（close-inflight）红，唯一红因**：`CLOSE: a new background download started after real close`；`CLOSE_POST_WORK_V2{new_downloads:1, in_flight_finishes:1, teardown_queue_puts:3, last_activity_ms:8901.9, limit_ms:20000.0, max_queue_puts:6}`。时间线：`REAL_CLOSE_DONE`(t=406879.870, stop_event=true) → `FAKE_DOWNLOAD_BEGIN`(t=406880.570 = **+0.700 s**) → `FAKE_DOWNLOAD_END`(+0.824 s) → 3 次显示兜底入队(+8.9 s) → `CLOSE_BACKGROUND_SNAPSHOT{task_done:true, queued_for:null, files:0, release_alive:false, settle_alive:false}`(+13.006 s)；`SEND_AFTER_CLOSE_REJECTED` 3 次。⇒ 除「关闭后仍新起一次下载」外，全部落界内且状态全清。
- 代码侧定位：候选全程不读 `conn.stop_event`（`grep stop_event` = 0 命中），其有效性判据 `_current(conn, state, gen, sid, turn=…)`（`code/aitoy_music_route.R12-FINAL.py:1906-1926`）含 `gen` / `conn.sentence_id` / `client_abort`，**不含连接已关闭**；下载只在完成后复检（`aitoy_music_route.R12-FINAL.py:3403-3406`），故 `close` 后仍会发出请求。
- 装置过程记录：v2 首轮（无 `--entry-auto-abort`）三例全红，其中 `playing-switch`/`stale-protocol` 因真实入口未执行而无 `ENTRY_ABORT_*` 事件，`stale-protocol` 还出现末轮 159/500 帧 —— 均为**装置/跑步器侧错误**，证据按 `-noflag` 后缀原样保留，不当作候选结论。

### 4.4 请裁定的选项（只剩一项行为待定：`close` 后新起下载）

契约口径下超车与迟到回包已绿；唯一未绿的是 **`close` 完成 +0.700 s 后候选仍开始一次音乐下载**（夹具瞬时完成；生产环境是真实网络拉取 + 转码），其余行为均已界、状态全清。

- **A（推荐，零代码改动）**：接受为「有界多余工作」——`close` 后 ≤13.0 s 收尾、文件清空、无残留任务、发送被拒并如实记录；写进验收口径，不阻塞部署。代价：生产上设备挂断后仍会白跑一次真实下载（带宽/CPU/台账噪声）。
- **B（需改代码 + 重跑全套）**：在发布路径加连接存活判据（把 `conn.stop_event` 纳入 `_current`，并在 `_http_download` 前先判一次）。产出新 SHA 后须重跑 8 套回归 / f16 九例 / 入口五项 / 默认四例 / 门禁 v2；本轮不做，另排期。
- **C（混合）**：先按 A 部署用于真机试听，把 B 列为下一版项，同时把「`close` 后新起下载」记入遗留风险（§9-3）。

## 5. 回滚

三档（按影响面从小到大）：

1. **只闭嘴**：`.env` 置 `AITOY_MUSIC=0` + 重建语音容器（模块保留，随时可再开）。
2. **回滚到 R11**：把 `prev/aitoy_music_route.PREV-R11.py`（`f05d7300…`，134595 B）覆盖回 `/opt/xiaozhi/patches/aitoy_music_route.py`（宿主与容器同路径），重建语音容器，回读 sha = `f05d7300…`。
3. **完全移除**：`_rollback_music_r5.sh <备份目录>`（还原 hook / compose / `.env`、删 `patches/aitoy_music_route.py`、重建）。

回滚演练（`tests/rollback_drill.py`，`ROLLBACK_DRILL_CASES=5 FAILURES=0 ROLLBACK_DRILL_RESULT=PASS`，证据 `evidence/final-rollback-drill.txt`）：D1 正对照证明能检出残留 wrapper；D2 正常卸载全还原；D3 注入 `__delattr__` 后 best-effort 卸载 —— `_process_before_stop_play_files` 与 `_process_audio_file_stream` 两处还原失败时**残留我们这一层**，但 `installed=False` 且 `_restore` 清空、不阻断进程；D4 幂等/重复卸载；D5 与 `verify()` 交互。

**本次部署只替换一个模块文件**：hook `45652540…` 与 compose `6dfc590f…` 均不变（仅纳入备份与硬闸比对），`.env` 不改。

## 6. 部署步骤（待放行后执行）

1. 备份：`/opt/xiaozhi/patches/aitoy_music_route.py`、`/opt/xiaozhi/patches/receiveAudioHandle.py`、`/opt/xiaozhi/docker-compose.cloud.yml`、`.env` → `/opt/xiaozhi/backup/music-r12-final-<ts>/`，写 `BACKUP-SHA256.txt`（记录 `f05d7300` / `45652540` / `6dfc590f`）。
2. 装新模块：宿主 `/opt/xiaozhi/patches/aitoy_music_route.py` ← FINAL（root:root 644），sha 必须 = `96ddf454…`（不一致即中止）。
3. `docker compose -f /opt/xiaozhi/docker-compose.cloud.yml config -q` → 期望 `CONFIG_OK`；compose 文件 sha 仍须 = `6dfc590f…`。
4. 只重建语音容器：`up -d --force-recreate --no-deps xiaozhi-esp32-server`（不动其它服务）。
5. 复核：容器 healthy、healthz 8000/8002 = 200、日志无 Traceback、`env | grep AITOY_MUSIC` 五键不变（`AITOY_MUSIC=1`、`AITOY_MUSIC_AGENT=ag_rabbit_r26_zh`、`AITOY_MUSIC_DIR`、`AITOY_MUSIC_LEDGER`、`AITOY_MUSIC_LICENSE_ALLOW=by,by-sa`）、容器内模块 sha = FINAL。
6. 任一步失败 → 立即按 §5 第 2 档回滚，回报原始退出码与日志片段。

## 7. 30 秒真机试听操作单（用户/板侧执行；主 Harness 只做云侧只读对账）

| # | 动作 | 期望 | 现场核对 |
| --- | --- | --- | --- |
| 1 | 「我想听点歌」 | 短引导 ≤8 s 内确认，≤30 s 真实音乐（FILE 投递不占 150 字上限） | 引导语与音乐先后顺序、首帧 WS 发送时刻 |
| 2 | **【本轮新增】** 紧接着第二次点歌 | 第二次**必须出声**；记录「说完 → 首个 FILE 帧 WS 发送」时延 | 对照 10-14 18:33「第二次点歌 85.02 s 才出声」异常；本次修复目标即此场景 |
| 3 | **【本轮新增】** 播放中改口（「下一首」/直接说新歌名） | 旧曲在约 0.3 s 内有界停止，新轮正常出声 | 旧曲尾部是否可闻、新轮引导语 |
| 4 | 「停止播放」 | 停声（有界收尾），之后对话不受影响 | 停声时延、后续一句聊天是否正常 |
| 5 | 随便聊一句 | 对话恢复，无残留进程/临时文件 | `ps` 无 ffmpeg、`data/aitoy_music` 无 mp3/wav |
| 6 | 云侧对账 | 每首歌都有台账 | `data/aitoy_music_ledger.jsonl`（许可 id / 作者 / 来源 URL / `range_basis` / note）；`AITOY_MUSIC=1` 只对 63:d4 生效 |

## 8. 口径纪律（沿用 R12 交付说明 §5）

- 证据只到 **WS「已发送 / 未发送」**，绝不写「用户已听到」；
- `intro-late` 收尾句只到**显示兜底**（`announcement NOT confirmed as spoken (display fallback=…)`），不作「收尾句必达」宣称；
- 上游空集如实记 `no_result`，不重试刷结果；
- 异常路径本轮只在 3 s / 4 s 短 bound 下跑过一轮，正常路径在生产默认 bound 下整轮跑过（§3.3）；
- 容器日志插值问题照旧看台账。

## 9. 遗留风险与未验证项

1. 生产 **37 s 上游 RTT** 的真实等待仍缺证据（需真机点歌期间观测上游时延；本轮只有合成延迟）。
2. 板端引导语与音乐的实际播放顺序未测（只到 WS 发送顺序）。
3. **`close` 后新起一次音乐下载（+0.700 s）**：契约口径下的唯一未绿项，待 §4.4 裁定；其余 `close` 后行为（≤13.0 s 有界收尾、文件清空、无残留任务、3 次被拒发送）均已界。
4. 超车尾部 ≈0.30 s（5 帧 / 297.9 ms）有界音频：v2 配额内为绿，但仍是「abort 后旧轮还有一小段音频」，属**契约接受的有界噪声**。
5. 门禁 ①② 只在 **3 s / 4 s 短 bound** 下跑过；未在生产默认 bound 下跑门禁（f16/入口/默认四例已在生产默认 bound 下跑过，见 §3.3）。
6. `neverfinish-f16` 与 R12 旧候选的回合时长差异未定位（§3.5，异常路径单次样本）。
7. 本轮未做真机（板侧）动作，全部为容器内装置与云侧只读核对。
8. 装置过程教训：门禁跑步器曾漏传 `--entry-auto-abort`，导致 v2 首轮三例假红（作废证据按 `-noflag` 保留）；门禁任何复跑必须先核对跑步器开关与本文件的触发表述一致。

## 10. 附录：证据清单

- 退出码：`final-f16.exit`（9 例全 0）、`final-entry.exit`（5 例全 0 + `MATRIX_RC=0`）、`final-default.exit`（4 例全 0 + `MATRIX_RC=0`）、`final-boundary.exit`（v1：4 / 4 / 4 + `MATRIX_RC=1`）、`final-boundary-v2.exit`（v2 修正版：`probe 43207b1c7172ee81` / playing-switch 0 / stale-protocol 0 / -b 0 / -c 0 / close-inflight 4 / `MATRIX_RC=1` / `BOUNDARY_V2_DONE`）、`final-boundary-v2-noflag.exit`（作废的首轮 v2：因跑步器漏传 `--entry-auto-abort`，仅作过程记录）。
- v2 作废证据（保留对照）：`/tmp/_mv11/ev-final-boundary-v2-<name>-noflag.txt`；装置日志 `final-boundary-v2fix.log`（修正版）与 `final-boundary-v2.log`（首轮）。
- 装置与跑步器：`r12-entry-review/make_boundary_probe_v2.py`（生成器）→ `r12-entry-review/probe_boundary_events_v2.py`；`r12-entry-review/run_final_boundary_v2.sh`（跑步器，含本轮修正）；三者均已上传宿主 `/tmp/_mv11/`，probe 另在容器 `/tmp/codex-merge-final/`。
- 本地摘要：`music-merge-final/evidence/final-boundary-v2-summary.txt`（门禁 v2 全部关键行 + 作废记录）。
- 逐例证据：`/tmp/_mv11/ev-final-<name>.txt`（含 `SUMMARY` / `TRACE` / `LAYER2_CAND_DONE`，`AssertionError` 命中 0）、`ev-final-boundary-<name>.txt`、`ev-final-boundary-v2-<name>.txt`。
- 日志：`final-all.log`（`ALL_MATRICES_DONE` 17:39:33）、`final-boundary.log`、`final-boundary-v2.log`。
- 跑步脚本（本地 `music-merge-final/tasks/`，已上传宿主）：`run_final_f16.sh`、`run_final_entry.sh`、`run_final_default.sh`、`run_final_boundary.sh`、`run_final_boundary_v2.sh`、只读分析器 `_host_boundary_analyze2.py`。
