# 音乐在线点播 · 第五轮修复报告（双请求竞态闭环 + 取证措辞收窄）

- 日期：2026-10-14（本轮修改窗口 12:0x–12:2x）
- 范围：只改一个文件 `patches/aitoy_music_route.py`（音乐模块）；**未部署**、**音乐开关仍为关**、**未调用任何付费接口**、**未新增任何 env**
- 任务书：`C:/AITOY/_tmp/takeover-20261013/发给Harness_天气新闻放行与音乐复审_20261014.md`（m01878 §1 竞态、§2 措辞收窄）
- 被测文件：`patches/aitoy_music_route.py` = **95274 B / sha256 `2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba`**
- 最小 diff 的 A 侧（第四轮候选）：`_verify/patches/aitoy_music_route.py` = **85165 B / sha256 `9c72f5df0e48c20b71a42beefc8b68c6c4aaf27cf85155be6e2d05a86bc5e255`**
- 反向对照：真实 PREV `patches/aitoy_music_route.py.PREV` = **71704 B / sha256 `b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6`**（改动前的候选本体，不是合成文件）

## 0. 一句话结论

复审点名的双音乐请求竞态**已修**：回合快照不再寄存在会被后来请求覆盖的共享 `state["shared_gen"]` 上，而是**每请求独占**（asyncio `ContextVar` 承载的不可变 dict，受理时一次拍定），所有 await 之后只与它自己拍的世代比较；`_supersede` 的清理按「任务归属 + gen 复核」收手，等待期间接管的新请求不被旧请求删任务/删文件/重置状态。Codex 的复现脚本由**失败转通过**（`stt_order=['NEW']`、`old_overwrote_new_sid=False`），并新增 41 项交错复现测试（R4-5a…R4-5ao）双向对照：当前候选 72/72 全绿，PREV 上 35/72 失败（其中 18 项就是 R4-5）。同时按复审 §2 收窄了 fullcount 取证措辞，并把短页推出的曲库总数降级为**当次推断**（记时刻、可作废）。

## 1. 缺陷④：两个音乐请求之间的竞态

### 1.1 时序（旧实现为什么必然中招）

1. 旧请求 O 受理：`_claim_shared_gen` 把当时的共享世代写进 **共享** `state["shared_gen"]`；随后 O 进入 `_supersede`（`task.cancel()` + `await task` + `kill_all_procs` + 删临时文件，多个 await）。
2. 新请求 N 受理：它也调 `_claim_shared_gen`，把**同一个 dict 键**覆盖成 N 当时的世代；N 随后自己走完 `_open_reply`、发 STT、建新任务、登记新临时文件。
3. O 从 `_supersede` 的 await 醒来，继续 `_open_reply`：它读到的 `state["shared_gen"]` 已经是 N 的快照 ⇒ O 认为自己仍是当前回合 ⇒ **改写 `conn.sentence_id`、再发一次旧 STT**，把 N 的回复顶掉；更早的版本还会顺手清掉 N 的任务/文件、重置 N 的播放状态。

Codex 复现脚本（`review_concurrent_claim_repro_codex.py`，1324 B / sha256 `723ea642171a2f7aeff692a1701d5cb5043efa9a603d315a045d0b4fb8dd7667`，零网络、真 route→decline→open_reply，只把第一条 `_supersede` 挂住）：修复后 `stt_order=['NEW']`、`old_overwrote_new_sid=False`；PREV 上 `AssertionError: 旧请求复活并覆盖了新回复`。

### 1.2 修法一：回合快照请求独占（不再依赖共享 state）

| 件 | 位置 | 作用 |
| --- | --- | --- |
| `_TURN_CTX` | :1317 | `contextvars.ContextVar("aitoy_music_turn", default=None)`：每个请求的任务各有副本，后来的请求覆盖不到正在挂起的旧请求 |
| `_current_turn()` | :1322 | 读本请求快照（无则 None，一切判据 fail-open） |
| `_new_turn(conn)` | :1350 | 受理时拍定**不可变** dict：`{"id": uuid4, "gen": None, "shared_gen": 受理当刻的主链世代}`；写一次即只读，不含任何 state 引用 |
| `_turn_stale(conn, turn)` | :1364 | 只读快照自己拍的 `shared_gen`；主链没有共享世代或快照缺失 ⇒ 返回 ""（fail-open） |
| `_claim_shared_gen(conn, state)` | :1338 | **降级为诊断值**（台账/排查用），注释里明写「不再是回合判据」 |
| `_shared_stale(conn, state)` | :1383 | 只留给旧调用点的兜底；请求路径一律优先 `_turn_stale` |
| `_current(conn, state, gen, sid, *, turn=None)` | :1417 | **保持 4 参位置签名**（自测 F3c/F3d 直接调用）；给了 turn 就以 turn 为唯一世代依据 |
| `_stale_after_await(conn, state, sid, *, turn=None)` | :1398 | 长 await 之后的复核（closed / superseded / aborted / shared_gen） |
| `_open_reply(..., *, turn=None)` | :1482 | 入口先查（:1501-1509：快照失效 ⇒ 不覆盖新 sid、不清 abort、不发 STT，直接按「已受理但被淘汰」返回）；`await send_stt_message` 之后再查一次（:1514-1518） |

`route_music_command`（:1557-1558）：`call = {"sent": False, "turn": _new_turn(conn)}` 之后 `_TURN_CTX.set(call["turn"])` —— 回合快照随请求生灭，深层调用（含 `_supersede`）不需要额外参数就能看到它。

**为什么用 ContextVar 而不是给 `_supersede` 加一个 turn 参数**：`_supersede(conn, state)` 的两参签名是既有桩点契约（Codex 复现脚本与 `test_music_round4.py` R4-3c 都直接包装它），加参数会 TypeError → 被 `route` 的 `except Exception` 静默吞掉 → 复现脚本卡在 `entered.wait()`（本轮实测踩过：pwsh 40 s 无输出、run_code 120 s 超时）。

### 1.3 修法二：清理的归属与收手（旧清理不许碰新请求）

`_supersede(conn, state)`（:1576，**仍是两参**）现在有三道保护：

1. **入口**（:1590）：本请求快照已失效（新输入早一步进来）⇒ 立刻收手，一个字节都不动。
2. **归属**（:1596-1602）：只取消/摘掉「上一代的任务」（`state["task_gen"]` 记归属；`_handle_play` :1707 登记 `task_gen`）；`await task` 期间新请求能登记自己的任务。
3. **复核**（:1609 / :1613）：`await task` 与 `kill_all_procs` 之后各复核一次 `state["gen"]`，已前进 ⇒ 立即收手，绝不删新请求的文件、也不重置新字段。

三个 `_open_reply` 调用点与后台任务：

- `_decline` :1636（清理 await 后复核）+ :1649（`state["playing"] = False` 移到确认本回合仍有效之后，旧请求不再重置新请求）；
- `_handle_play` :1676（复核后再动 `genre`）+ :1689-1692（`not ok` ⇒ 不出声、不建任务）+ :1707（`task_gen` 归属）；
- `_handle_stop` :1936（进函数就复核，不许碰新请求的 `stop_counter`）+ :1945（清理 await 后复核，不 abort 连接、不重置新 `playing`）；
- `_play_after_intro` 全程带 `turn=`（:1738 / :1764 / :1769 / :1774 / :1856 / :1916），`_fail_once(..., turn=)` 也在 `_current` 里带上它（:1911-1917）。

### 1.4 兼容边界（不得回退）

- `_supersede(conn, state)` 保持两参；`_current(conn, state, gen, sid)` 保持 4 参位置签名（`turn` 是 keyword-only）。
- 离线自测/旧主链没有 `_aitoy_lighting_generation` ⇒ `_shared_gen` 返 `(None, False)`，`_turn_stale` 返回 ""，**fail-open 不拦截**（263 项自测因此全绿）。
- 共享 state 仍保存播放状态（`gen/sid/task/task_gen/playing/mood/genre/files/procs/stop_counter/failed_for`…），只是**不再承担回合判据**。

## 2. 取证措辞收窄（复审 §2，不新增任何 API 轮次）

沿用第四轮两次授权 GET 的**同一份证据**（`evidence/jamendo-fullcount-round4-20261014.txt` / `.json`），只把口径改准，四处落地（行号为当前文件）：

1. `_probe_state` 增两键：`total_exact_at`（推断时刻 epoch 秒）、`total_void_reason`；`total_exact` 的注释改为「非 0 offset 短页的**当次**推断，不是永久库总数」。
2. `_record_observation`：短页写 `total_exact_at = time.time()` 且清空 `total_void_reason`；**满页越过旧推断**（`prev_exact is not None and floor > int(prev_exact)`）时作废 `total_exact/total_basis/total_exact_at`、写 `total_void_reason="full_page_past_short_page_total"` 并记日志 `"[aitoy music] total_exact voided by full page: floor=%s prev=%s"`（防曲库变化后上界被永远锁小）；空页与短页推断矛盾时同样作废，原因 `"empty_page_contradicts_short_page_total"`。
3. `probe_play` 的 meta 增 `total_basis / total_exact_at / total_void_reason`。
4. 新助手 `_iso_utc(ts)`（`time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(float(ts)))`，异常返回空串）插在 `ledger_path()` 之前；台账 `sampling` 增 `total_basis / total_exact_at`（ISO-8601 UTC 当次推断时刻）`/ total_void_reason` 三键（:1809-1814）。

台账 `note` 全文（保留复审要求的两处子串「全库均匀随机」「fullcount」，自测 E26 / R4-1e 断言依赖）：

> 实际抽样范围 = offset ∈ [sample_min, sample_max]（有界 offset 探测），不是全库均匀随机，也拿不到库总数。取证只覆盖一次具体请求：带 fullcount=true&limit=1&offset=0 的那次请求没有返回 results_fullcount、且该次 results 为空（evidence/jamendo-fullcount-round4-20261014.txt）——不能据此推断「该凭据不支持 fullcount」或「fullcount 必然清空结果」；生产路径因此不再发送 fullcount，退化为「冷启动上界 40 + 真实分页观察驱动扩张」（满页 ×2 扩张 / 非 0 offset 短页只作当次查询末尾推断 / 空页收窄）。total_exact 是当次推断（含推断时刻），不是永久钉死的曲库总数：后续满页越过它或空页与它矛盾时即作废（total_void_reason 留痕）。

两份文档同步收窄：`README_MUSIC.md` §10.2 / §12、`RANDOM_SELECTION_DESIGN.md` §2.1（并新增 §11 第 8 条：双请求竞态只在离线复现里验证过）、`ROUND4_MUSIC_FIXES_20261014.md` §1.1/§1.2 已加「第四轮 sha 已被取代」抬头与收窄句。

## 3. 验证记录（本轮实跑；两测试文件共用 `_selftest_tmp`，**顺序**执行）

| 命令 | 结果 |
| --- | --- |
| `python selftest_music.py` | `SELFTEST PASS 263/263`，exit 0 |
| `python test_music_round4.py` | `ROUND4 PASS 72/72`，exit 0 |
| `python review_concurrent_claim_repro_codex.py` | `stt_order=['NEW'] old_overwrote_new_sid=False`，exit 0 |
| `$env:AITOY_MUSIC_MOD='patches/aitoy_music_route.py.PREV'` + round4 | `ROUND4 FAIL 35/72`，exit 1（18 项 R4-5 失败） |
| 同上 + 复现脚本 | `AssertionError: 旧请求复活并覆盖了新回复`，exit 1 |

新增 R4-5（41 项，四个交错场景，全部在**真实 `route_music_command` → `_supersede` → `_open_reply`** 路径上跑，零 HTTP）：

| 组 | 场景 | 断言要点 |
| --- | --- | --- |
| R4-5a…k（11 项） | 清理 await 窗口：play → play | 旧请求严格零 STT/TTS/GET/台账、不覆盖新 sid、`state['task'] is task_new`、新临时文件未删、播放状态不被重置 |
| R4-5l…t（9 项） | 清理 await 窗口：play → stop | 同上（新请求是停止） |
| R4-5u…ae（11 项） | STT await 窗口：stop → play | 旧请求的 STT 只出现 1 次、无第二次 STT/引导语、释放后 `server.calls` 不增、台账 sid 精确等于新 sid |
| R4-5af…ao（10 项） | STT await 窗口：play → play | 同上 |

PREV 上失败的正是「清理 await 窗口」一类（R4-5e/f/g/h/i/j、R4-5o/p/q/r/s/t）与两处 await 后复核项（y/ae、aj/ak/al/an）——说明这些断言确实指向被修的竞态，而不是实现细节。

证据文件（`evidence/final-round5-20261014/`）：`selftest-final.txt`、`round4-final.txt`、`repro-fixed-final.txt`、`round4-prev-final.txt`、`repro-prev-final.txt`；diff 双向应用证据 `evidence/final-round5-20261014/diff-verify.txt`。

## 4. 交付物与 sha256

| 件 | 字节 | sha256 |
| --- | --- | --- |
| `patches/aitoy_music_route.py`（本轮候选） | 95274 | `2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba` |
| `patches/aitoy_music_route.py.PREV`（真实 PREV） | 71704 | `b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6` |
| `_verify/patches/aitoy_music_route.py`（最小 diff 的 A 侧） | 85165 | `9c72f5df0e48c20b71a42beefc8b68c6c4aaf27cf85155be6e2d05a86bc5e255` |
| `round5_race_fix.diff`（25 hunk / +228 −47） | 29593 | `1d3d5fadacb78e7ef1ad98635a2f970929c67f9abe906998c675e9ae26d49a0d` |
| `round5_full_vs_prev.diff`（26 hunk / +457 −66，替代 round4_music_fix.diff） | 46808 | `760d7877de3d6e69ce5c693d95a40c7027f47d9ea99d45af1052971cb7a4a28d` |
| `selftest_music.py`（263 项，本轮未改） | 84022 | `73035d5a89cbdc3f55cf0b36033119dc308e56638e66b9ab3d0d8081882093d1` |
| `test_music_round4.py`（72 项，本轮加 R4-5） | 26012 | `239b6c15c4f71105f145f8b0ae0905469e6cf9cad6a0f3e20c0e23265b2b21ce` |
| `review_concurrent_claim_repro_codex.py`（Codex 复现脚本，清单外新增证据） | 1324 | `723ea642171a2f7aeff692a1701d5cb5043efa9a603d315a045d0b4fb8dd7667` |
| `_mk_round5_diff.py` / `_apply_round5_diff.py`（生成器 / 独立应用器） | 3112 / 3642 | `40a0980c86b5c147e7726f57d3bf6fd38225b58181ca3198e8a59cdb53050595` / `f7b7e8c7b8f8aeace896de0568412580c63e1cc3d73685f4d7701ac97b5111cc` |

**diff 双向验证**：`_apply_round5_diff.py` 不依赖 git，逐 hunk 校验上下文；两份 diff 各自 REVERSE→A 侧、FORWARD→本轮候选，结果 `APPLY_BOTH_WAYS_IDENTICAL=True`（`MK_EXIT=0` / `APPLY_EXIT=0`）。本机 `git apply` 是 rc=0 空操作（文件一字节不变），因此只作参考、不作证据。

完整冻结清单（含文档与全部证据）见包内 `SHA256SUMS.txt`（`_mk_sha256sums.py` 可复算；`--check` 应 0 mismatch）。

## 5. 部署（**本轮未执行**；等试听通过 + 逐项短审）

1. 本轮**没有**改任何 env、没有重启容器、没有动主链文件；音乐开关仍为关（`AITOY_MUSIC_ROUTE` 未设）。
2. 接入点仍与第四轮一致：现役 hook `receiveAudioHandle.py`（sha256 `ffc624e0…`）里 `core/handle/receiveAudioHandle.py:148` 之后加两行；compose 不新增服务（现役 `docker-compose.cloud.yml` sha256 `233ca922…`）。
3. **回滚注意（复审 §4 已点名）**：`patches/aitoy_music_route.py.PREV` 只是**改动前的候选本体**，线上此前**没有**音乐模块 ⇒ 回滚不是「还原成 PREV」，而是**还原 hook / compose 的唯一备份并只重建 voice**（备份目录 `/opt/xiaozhi/backup/` 下按部署单给的路径），或直接把音乐开关置 0。
4. 启用后仅 `63:d4 / 中文兔子` 命中（`TARGET_MAC`），许可白名单明确给 by / by-sa（而不是默认空表），随机种子不设；凭据仍从 `C:/Users/26922/.aitoy-secrets/jamendo.json` 私密读取、不打印。

## 6. 仍未验收 / 已知边界（**不得**据此声称「已上线」）

1. **真机出声**：整条链路（引导语 → TTS → 音频下发 → 设备真响）仍未在设备上跑过。
2. **30 秒收住**：容器内 ffmpeg **真转码**仍未跑过（沿用第四轮结论）。
3. **双请求竞态的真机窗口**：离线替身里的 `_supersede` await 是可控的；真机上「取消任务 + ffmpeg 退出 + 删文件」可能长得多，同一秒两条音乐指令未实测。
4. **聆听态恢复**、**与现役 `play_music` 的优先级**：未在真机确认（见 `README_MUSIC.md` §7）。
5. **抽样范围边界**：接口层面拿不到库总数，`observed_ceiling` 只能靠实际探测长出来；新进程里通常还是 40；`total_exact` 只是当次推断（可能被后续观察作废）。
6. **mood/genre 未校准项**：仍有 8 项 `verified: False`（民谣/国风/圣诞 + 专注/助眠/派对/伤感/浪漫）；「愤怒」是近似映射。

