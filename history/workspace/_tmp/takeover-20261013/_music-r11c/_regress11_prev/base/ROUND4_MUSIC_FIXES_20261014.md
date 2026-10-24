# 音乐在线点播 · 第四轮修复报告（三缺陷闭环）

- 日期：2026-10-14（本轮修改窗口 11:5x–12:2x）
- 范围：只改一个文件 `patches/aitoy_music_route.py`（音乐模块）；**未部署**、**音乐开关仍为关**、**未调用任何付费接口**
- 任务书：`C:/AITOY/_tmp/takeover-20261013/发给Harness_天气新闻放行与音乐复审_20261014.md` §2（三缺陷）、§3.5（真实 PREV）
- 被测文件：新候选 `patches/aitoy_music_route.py` = **85165 B / sha256 `9c72f5df0e48c20b71a42beefc8b68c6c4aaf27cf85155be6e2d05a86bc5e255`**
- 反向对照：真实 PREV `patches/aitoy_music_route.py.PREV` = **71704 B / sha256 `b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6`**（不是合成文件，就是改动前的候选本体）

> ⚠ **本文件是第四轮的历史记录，sha 已被第五轮取代**：模块现为 **95274 B / sha256 `2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba`**（第四轮的 `9c72f5df…` 见 `_verify/patches/aitoy_music_route.py`），整功能 diff 请用 `round5_full_vs_prev.diff`，测试数由 31 项增至 72 项。最新一轮（双请求竞态 + 取证措辞收窄）见 `ROUND5_MUSIC_RACE_FIX_20261014.md`。

## 0. 一句话结论

| 缺陷 | 旧行为（PREV） | 新行为 | 双向证据 |
| --- | --- | --- | --- |
| ① 抽样范围 | 上界硬编码 40/120；对外口径靠一句「不是全库随机」，没有分页证据可依 | 冷启动 40 → **真实分页观察驱动**扩张/收窄（硬上限 2000）；**绝不发 fullcount**；台账如实记 range_basis / 已验证下界 / 短页定出的总数 | 新候选 263/263 + R4-1/R4-2 全绿；PREV 在 R4-1/R4-2 上 **7 项失败** |
| ② 共享输入 generation 与 STT await 窗口 | `_open_reply` 发完 STT 后不复核共享世代：旧输入的结果照样出声、建后台任务、发 GET、落台账；`_supersede` 期间还会覆盖新 `sentence_id` 并补发 STT/FIRST | 受理时拍下共享世代，入口与 `await send_stt_message` **之后**各复核一次；失效即静默作废（不覆盖 sid、不发 STT、不出声、不建任务、不发 GET、不落台账），**已受理一律 return True** 防回落给角色 LLM | 新候选 R4-3 全绿；PREV **8 项失败**（含「出声 + 3 次 GET + 落台账」「覆盖 sid + 发 STT」） |
| ③ 取消转码 kill+wait | `trim_to_wav` 被取消时只摘登记不杀 ffmpeg ⇒ 孤儿进程继续写 wav、残留 `.src.mp3` | `except asyncio.CancelledError` 先 `kill()` + `wait_for(proc.wait(), 5.0)` 再 `raise`；未交付的 wav 生成即登记、交付成功立刻摘登记，取消/异常只删「没交付出去」的文件 | 新候选 R4-4 全绿；PREV **3 项失败**（kill_calls=0、wait_calls=1、残留 `.src.mp3`） |

回归与对照（两条都是可复跑命令，见 §4）：

- 既有 263 项自测：**SELFTEST PASS 263/263**（新候选）
- 本轮新增失败复现测试 `test_music_round4.py`（31 项）：新候选 **ROUND4 PASS 31/31**；PREV **ROUND4 FAIL 12/31（19 项检查失败）**
- `round4_music_fix.diff`：20 hunk / +252 −42；**双向 apply 后字节一致**（反向得到 PREV，正向得到新候选，APPLY_BACK_IDENTICAL=True）

## 1. 缺陷①：抽样范围 —— fullcount 拿不到数就如实退化

### 1.1 授权探针结论（2 次 GET 已用满，不再申请）

证据：`evidence/jamendo-fullcount-round4-20261014.txt`（1780 B，sha256 `D1FA237FBC94ED8B1FE7BEDBBFE1355599999ADF2597973B14DFA654B43E81FC`）、`...json`（1387 B，sha256 `DF2F208A0445EB71259629E374D45EB081859B516B89437C6A04006DD09B4520`）

| # | 查询 | 结果 |
| --- | --- | --- |
| GET#1 | `/tracks?fullcount=true&limit=1&offset=0&tags=happy` | HTTP 200 / status=success / code=0 / `REDACTED` / **响应头没有 `results_fullcount`** / `results` 空 |
| GET#2 | `/tracks?limit=2&offset=46&tags=happy` | HTTP 200 / success / `results_count=2`（1857622 Songwriterz CC BY-ND 3.0；1334807 ADDICT SOUND CC BY-NC-ND 3.0，`audiodownload_allowed=True`） |

结论（第五轮已按复审要求收窄措辞）：只能说「**该次** `fullcount=true&limit=1&offset=0` 请求**没有返回 `results_fullcount`、且该次 `results` 为空**」——**不能**据此推断「该凭据不支持 fullcount」或「fullcount 必然清空结果」（两次 GET 的 offset/limit 不同，变量未隔离）⇒ 生产路径因此**不再发送 fullcount**（round4 里有一条断言直接扫全部请求参数），改走「有界探索 + 如实标注范围与退化原因」。

### 1.2 修复语义（观察驱动，不靠硬编码猜测）

- 常量：`DEFAULT_OFFSET_CEILING = 40`（:143，**冷启动值**，不是库总数）、`MAX_OFFSET_CEILING = 2000`（:144，硬上限）、`GROWTH_FACTOR = 2`（:146）、`WIDEN_AFTER = 3`（:145，旧腿保留）；`max_offset_ceiling()`（:277）读 env `AITOY_MUSIC_MAX_OFFSET_CEILING`，夹在 [40, 2000]。
- `_record_observation(key, offset, has_results, raw_count=None, limit=None)`（:668）三条腿：
  1. **满页**（`raw_count == limit`）且 `offset + raw_count >= ceiling_now` ⇒ 上界至少 ×2（受硬上限与 `verified_total_floor` 约束）；
  2. **非 0 offset 的短页**（`0 < raw_count < limit`）⇒ `total_exact = offset + raw_count`（**当次查询的末尾推断，不是永久钉死的曲库总数**；第五轮补记推断时刻 `total_exact_at`），上界收窄到 `total_exact - 1`；
  3. **空页** ⇒ 老语义收窄 `ceiling = min(ceiling, offset)`；若新证据与既有 `total_exact` 矛盾则如实把 `total_exact` 作废。
- `sampling_range(key)`（:750）返回 `(0, ceiling, observed_max_offset)`；`_range_basis(key)`（:768）给出 `short_page_total | verified_floor | empty_narrowed | default_cold_start`。
- 台账 `sampling` 新增：`range_basis` / `verified_total_floor` / `total_exact` / `offset_ceiling_cap`（第五轮又补 `total_basis / total_exact_at / total_void_reason`）；`note` 仍含子串「不是全库均匀随机」，并写明**退化原因**（不再发送 fullcount + 冷启动 40 + 观察驱动扩张）与证据路径。
- 为什么不直接把 40 改大：无证据放宽＝假装覆盖更宽（本轮踩过：第一版「满页无差别 ×2」把上界抬到 80，直接打破既有 P14 的确定性序列 `[8, 4, 0]` ⇒ 17 出现）。**扩张必须由真实观察触发**，且要有可复跑的对照测试。

### 1.3 对应复现测试（`test_music_round4.py`）

- R4-1（多页假服务端，每 offset 20 条）：`sampling_range()[1] >= 80`、`range_basis == "verified_floor"`、`verified_total_floor >= 44`、`offset_ceiling_cap == 2000`、note 同时含「全库均匀随机」与「fullcount」、**所有请求参数里没有 fullcount**。
- R4-2（单池 30 条，短页）：`fetch_page(offset=20)` 返回 10 条 ⇒ `total_exact == 30`、`range_basis == "short_page_total"`、`sampling_range()[1] == 29`。
- PREV 失败项：R4-1b/1c/1d/1e、R4-2b/2c/2d。

## 2. 缺陷②：主链共享输入世代 + STT await 窗口

### 2.1 旧行为（PREV 实测）

- 收到「我想听点轻快的音乐」后，`_open_reply` 先 `await send_stt_message(...)`；若在这段 await 或随后的取数期间，**主链的新一次用户输入**（灯控补丁 `aitoy_lighting.py` 维护的共享世代 `_aitoy_lighting_generation`）已经 +1，本模块仍按旧回合继续：**出声 + 建后台任务 + 发 3 次 GET + 落台账**。
- 更糟的一条：`_supersede` 被调用（新输入到来）时，`_open_reply` 会把**新 `sentence_id` 覆盖掉**并补发 STT/FIRST ⇒ 新回合还没开始就被旧回合作废。

### 2.2 修复

- `GEN_ATTR = "_aitoy_lighting_generation"`（:1279）；`_shared_gen(conn) -> (值, 是否存在)`（:1282，属性缺失/布尔/非整数 ⇒ 视为「无法判定」，present=False）；`_claim_shared_gen`（:1293，受理时拍进 `state["shared_gen"]`）；`_shared_stale`（:1300，recorded 为 None 或属性不存在 ⇒ False）；`_stale_after_await(conn, state, sid) -> str`（:1311，返回 `"closed" / "superseded" / "aborted" / "shared_gen" / ""`）。
- `_current(conn, state, gen, sid)`（:1324）**保持 4 参签名**（自测 F3c/F3d 直接调用），判据追加 `and not _shared_stale(...)`。
- `route_music_command`（:1428）在拿到 `state` 后立刻 `_claim_shared_gen(conn, state)`：本回合的「出厂世代」。
- `_open_reply(conn, text, state=None) -> (tts, sid, ok)`（:1383）：
  - 入口：若已 `_shared_stale` ⇒ `return tts, "", False`，**不发 STT、不覆盖 sentence_id、不删新回合的 abort 标记**；
  - `await send_stt_message(...)` **之后**：`_stale_after_await` 命中 ⇒ 记一行日志并 `return tts, sid, False`，**不写 dialogue、不装限流、不下发 FIRST**；
  - 三个调用点（`_decline` :1486 / `_handle_play` :1506 / `_handle_stop` :1764）在 `call["sent"]=True` 之后 `if not ok: return True` ⇒ **已受理但被淘汰的输入一律返回 True**，避免回落给角色 LLM 再被答一次。

### 2.3 对应复现测试

- R4-3a：把 `send_stt_message` 换成「先 bump 共享世代再转发」⇒ route 返回 True、**0 条待播**、无后台任务、**0 次 GET**、无台账行、STT 只发 1 条。
- R4-3b：假取数每页返回后 bump ⇒ 无 FILE、0 次下载、无台账。
- R4-3c：包 `_supersede`（bump 后调真身）⇒ `conn.sentence_id` 仍是 `"boot"`（**不被覆盖**）、`conn.stt == []`、无待播、0 GET。
- PREV 失败项：R4-3b/3c/3d/3e/3h/3i/3j/3l/3m。

### 2.4 诚实边界（重要）

- 共享世代判据**只在能读到该属性时生效**：灯控补丁未装、属性被改名、或值不是整数 ⇒ 记「无法判定」，**不拦截**（fail-open），回落到原有的 `gen + sentence_id + abort/close` 判据。这是刻意的：宁可少拦，不误杀正常回合。
- 判据只覆盖「本模块负责的回合」；主链其它补丁各自的回合有效性不在本模块范围。

## 3. 缺陷③：取消转码 kill+wait

- 旧行为：`_supersede`（:1466）取消 `_play_after_intro` 任务时，`trim_to_wav` 内的 ffmpeg 只被 `finally` 摘登记、**进程没被杀**，`kill_all_procs` 也找不到它 ⇒ 孤儿 ffmpeg 继续写 wav，`music_dir` 留下 `*.src.mp3` / 半成品 wav。
- 修复（两处）：
  - `trim_to_wav`（:1141）新增 `except asyncio.CancelledError`（:1165-1173）：先 `await kill_proc(state, proc)`（`kill()` + `await asyncio.wait_for(proc.wait(), 5.0)`，见 :1182），**再 `raise`**（不吞取消；清理期间再次被取消也尽力走完）；`finally` 的摘登记保留（幂等）。
  - `_play_after_intro`（:1557）：新增 `delivered = False`（:1569）；wav 生成即 `state["files"].add(wav)`（:1600，未交付登记）；`_put(tts, _dto_file(sid, wav))` 成功后立刻 `delivered = True` + `state["files"].discard(wav)`（:1668-1669，所有权移交框架）；`except asyncio.CancelledError`（:1678-1684）与 `except Exception` 的收尾都**只在未交付时** `_safe_unlink` + 摘登记。
- 对应测试 R4-4（SlowProc 计数）：停止播放后 `task.cancelled()`、`kill_calls >= 1`、`wait_calls >= 2`（初次 + kill 后收尾）、music_dir 无残留、台账 `delivered` 全 False。PREV：kill_calls=0、wait_calls=1、残留 `*.src.mp3`。

## 4. 验证记录（可复跑）

本机 Python：`C:/Users/26922/.dsh/dsh-runtimes/dsh-primary-runtime/dependencies/python/python.exe`（3.12.14，控制台需 PYTHONIOENCODING=utf-8）；工作目录 `C:/AITOY/_tmp/takeover-20261013/music-candidate`。

| # | 命令 | 结果 | 证据 |
| --- | --- | --- | --- |
| 1 | `python selftest_music.py` | `SELFTEST PASS 263/263` | `evidence/selftest-round4-20261014.txt` |
| 2 | `python test_music_round4.py` | `ROUND4 PASS 31/31` | `evidence/music-round4-repro-20261014.txt` |
| 3 | 置 AITOY_MUSIC_MOD=PREV 后 `python test_music_round4.py` | `ROUND4 FAIL 12/31`（19 项检查失败，覆盖三缺陷） | `evidence/music-round4-repro-reverse-20261014.txt` |
| 4 | 生成 diff 后双向 apply（包内独立 diff 应用器，不依赖 git） | 反向 ⇒ PREV sha、正向 ⇒ 新候选 sha，APPLY_BACK_IDENTICAL=True | `round4_music_fix.diff` |

全部离线：假 Jamendo 服务端 + 假 ffmpeg + stub 主链模块，**零网络、零真实 TTS、零付费接口**（唯一两次真实 GET 是另案批准的 fullcount 探针，证据见 §1.1）。

## 5. 交付物与 sha256

| 文件 | 字节 | sha256 |
| --- | --- | --- |
| `patches/aitoy_music_route.py`（新候选） | 85165 | `9c72f5df0e48c20b71a42beefc8b68c6c4aaf27cf85155be6e2d05a86bc5e255` |
| `patches/aitoy_music_route.py.PREV`（真实改动前） | 71704 | `b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6` |
| `round4_music_fix.diff` | 29975 | `58a5eacf7beffd77fcb03119203a30704c01658e89e53f365367f2f8d5af5a9b` |
| `test_music_round4.py` | 14204 | 见 SHA256SUMS.txt |
| `selftest_music.py`（既有 263 项） | 84022 | `73035d5a89cbdc3f55cf0b36033119dc308e56638e66b9ab3d0d8081882093d1` |
| `_mk_round4_diff.py`（diff 生成器，包内） | 见清单 | 见 `SHA256SUMS.txt` |
| `_apply_round4_diff.py`（独立 diff 应用器，包内） | 见清单 | 见 `SHA256SUMS.txt` |
| `evidence/round4-diff-verify-20261014.txt` | 见清单 | 见 `SHA256SUMS.txt` |
| 完整清单 | — | `SHA256SUMS.txt`（本轮重算，0 mismatch；自 sha 见交付说明） |

本轮同步更新的文档：`README_MUSIC.md` §10.2 / §10.7 / §10.8 + 新增 §11；`RANDOM_SELECTION_DESIGN.md` §2 / §2.1 / §3 / §4 / §5（把 fullcount 实测结论写进规格，行号锚点按 1813 行的本候选重核）。

`round4_music_fix.diff` 的用法（路径按包根 `music-candidate/` 解析）：

- 正向（PREV → 新候选）：把 PREV 放到 `patches/aitoy_music_route.py`，在包根执行 `git apply -p1 round4_music_fix.diff`；
- 反向（新候选 → PREV）：在包根执行 `git apply --reverse -p1 round4_music_fix.diff`。

（本轮字节一致性验证用的是**包内**独立统一 diff 应用器：`_apply_round4_diff.py` —— 不依赖 git，逐 hunk 校验上下文并按累计行差应用；`_mk_round4_diff.py` 按当前 PREV/新候选**重新生成** diff，可复现同一 sha。`git apply` 在本机环境执行后文件一个字节都不变（rc=0 的空操作），故不拿它当证据。）

验证记录：`evidence/round4-diff-verify-20261014.txt`（先 apply → 再 mk 重生成 → 再 apply，三段输出；含「本机 git apply 是空操作」的实测标注）。

## 6. 部署（**本轮未执行**；等试听通过 + 逐项短审）

1. 上传 `patches/aitoy_music_route.py` → `/opt/xiaozhi/patches/`（PREV 一并留档）。
2. 按 `README_MUSIC.md` §5 第 2 步加**一行只读挂载**（`:ro`），第 3 步在 `receiveAudioHandle.py` 加**两行 hook**（import + `if await ...: return`）。
3. 给 env 与开关 → 重启容器 → 冒烟：30 秒出声、换曲、「停止播放」、随后恢复对话；同时观测台账 `sampling.range_basis` / `verified_total_floor` / `total_exact`。

回滚（30 秒）：`AITOY_MUSIC=0` → 撤 hook 两行 → 撤那一行挂载 → 重启；或直接把文件回滚到本包内 PREV（sha 见 §5）。

## 7. 仍未验收 / 已知边界

- [ ] 真机出声、≤30 s 收住、聆听态恢复、「换一首」听感：全部离线，需用户配合。
- [ ] 冷启动头几首仍偏头部区间（上界 40 起步），要靠**真实分页观察**顶大；部署后应看 `range_basis` 是否从 `default_cold_start` 走到 `verified_floor` / `short_page_total`。
- [ ] `total_exact` 只在「非 0 offset 短页」才写入 ⇒ 若某查询总在头部满页，只能靠扩张腿，宽度以硬上限 2000 为界（不是「全库」）。
- [ ] 共享世代判据依赖灯控补丁的属性名（见 §2.4），属性缺失时**不拦截**。
- [ ] 情绪/曲风映射的未校准项（`verified: False`）不变：**未校准不等于不可用，但不得对外说成已校准**。
- [ ] 「愤怒」仍是**近似映射**到 `aggressive`；每首歌 ≤3 次 GET 的配额影响未在真机观测。
- [ ] 容器内 ffmpeg 真身仍未真转码一次（沿用 README §7）。
