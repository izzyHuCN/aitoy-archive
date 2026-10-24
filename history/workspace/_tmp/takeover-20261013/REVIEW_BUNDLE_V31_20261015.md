# 2026-10-15 短审捆绑 **v3.1（最终稿）**：指定城市天气 + 新闻

> 上一份 `REVIEW_BUNDLE_20261014.md`（10-14 01:10 的 round1 稿）**已过期**，其天气模块 sha/行数/测试数（87/87、163 断言、37436 B）是修复前的值，请以本文件为准；两份文件并存只为留痕。
> 本文件只覆盖 **天气包 + 新闻包**。音乐包按你上一轮的裁定**单独审**，不在本次范围（见 §7）。

- 出包人：主 agent（Lead）。定稿时间：2026-10-15（Asia/Shanghai）。
- 状态：**两包都已按你上一轮的四项必修改完；离线全绿（零网络/零 LLM/零 TTS）；包内哈希自洽且经逐字节套用校验；均未部署、未上设备、未改核心。**
- 范围仍是：单板 **MAC `d0:cf:13:31:63:d4` / agent `ag_rabbit_r26_zh`**，中文先行，默认关闭（两道闸）。
- 不动：录音、灯控、三工具、caps/302/绑定/Intent/固件/语言、全量 177 角色；**core/ 一律不改**（`abortHandle.py` 只读核实，见 §1.3）。
- 请给结论：**通过 / 有条件通过（列出必须改的点）/ 打回**。

---

## 0. 一句话结论（给你快速定位）

| 你上一轮的要求 | 落点 | 证据 |
|---|---|---|
| 必修 1：已命中的过期请求**必须返回 True**（不回落聊天） | 天气 `patches/aitoy_city_weather.py:881`（`state["hit"]=True`）→ `:900/:910/:921/:927/:933` 全部 `return True`；新闻 `patches/aitoy_news.py:853`（`parsed=True`）→ `:873/:899/:904/:916/:927` 全部 `return True`，收尾 `:937` `return True if parsed else bool(state["sent"])` | §2.2 / §3.2；失败分支带 `discarded=<superseded|aborted|closed|send_failed|exception>` 一行日志 |
| 必修 2：跨路由共享「每次输入更新」的标记，入口不得更新 sentence_id | 共享世代 = `conn._aitoy_lighting_generation`（由 `patches/aitoy_lighting.py:287-289` 的 `invalidate_lighting_reply()` 在 `startToChat` 入口 +1）；两包都只**读**它，未新增任何天气/新闻专属全局计数 | §1.1、§1.2 |
| abort 边界：起点 `client_abort` 已 True → 等待期间再次 abort 必须能分辨 | v3.1「命中后、任何 await 之前**起点归一化**」：天气 `_normalize_stale_abort` `:828`（清零 `:838`），route 在 `:884→:887` 调用；新闻 `:716`（清零 `:727`），route `:859→:862` | §1.3、§2.3、§3.3；配套用例 f3/f4 |
| 验证：挂到与 `startToChat` 等价的调用顺序、覆盖六类、断言口径 | 天气 `integration_starttochat_city_weather.py` **16 例 205 断言**；新闻 `integration_starttochat_news.py` **92 checks**；断言只用 `sent/discarded/stt/台账`，**不用 `got is False`** | §2.4 / §3.4 |

**可自证**（§4 有完整命令）：`_final_check.py` 输出 `ALL_APPLY_IDENTICAL= True`（两份 diff 套到各自 PREV 与现行模块**逐字节相同**）、两包全部 `.py` `py_compile` OK。

---

## 1. 你上一轮点名的问题，逐条落到哪一行

### 1.1 回合标记为什么用「共享世代」，以及为什么入口不改 sentence_id
- 现役主链：`core/handle/receiveAudioHandle.py` 的 `startToChat` 每次进入（用户插话、换话题、叫停）都会经 `patches/aitoy_lighting.py:287-289` 调 `invalidate_lighting_reply(conn)` → `conn._aitoy_lighting_generation += 1`。这是「外面换回合了」唯一可靠的信号：`sentence_id` 只在真正开新回复时轮换，接不住「还在查询时用户又说话」。
- 两包都**只读**该属性（`_gen_of(conn)` 天气 `:787` 前段 / 新闻 `:664`），并用 `gen_present`（`gen is not None`）退化保护：conn 上还没有这个属性时，世代比较自动让位给 `sentence_id` 比较，不会误判。
- **入口不更新 `sentence_id`**：两包在命中后各自生成新 `sentence_id` 的时间点都在「确认要发声」之后（天气 `:912`，新闻 `:905-912` 段）。
- **没有**新增天气/新闻专属的「当前回合」全局计数（天气旧 `_TT` 那种只在自己命中时 +1 的写法已删除，属你点名的错误做法）。

### 1.2 复核点（`_turn_check` / `_turn_snapshot`）与返回值语义
| 包 | 快照 | 复核点 | 失效判据 |
|---|---|---|---|
| 天气 | `_turn_begin` `:787`（长 await 前）、`:917`（发声窗口前，换过 `sentence_id` 后重拍） | `:896`（取数后）、`:906`（发声前）、`:918`（发声窗口起点 abort 基线）、`_send_answer` 内部 `:738`/`:785` 两处 | `ok|superseded|aborted|closed`；`aborted` 只在「起点 False→复核 True」时成立 |
| 新闻 | `_turn_snapshot` `:685`（`:859` 长 await 前）、`:912`（发声窗口前，sid 已换） | `:871`（after_fetch）、`:902`（before_send）、`:912-916`（send_snapshot） | 同上；`_discard_turn` `:743` 统一「丢弃但不回落」 |

「丢弃」一律 = 不发 STT、不进 TTS、不写 dialogue、不动 `sentence_id`、**不清 `client_abort`**，并且 `return True`。

### 1.3 abort 机制（只读核实，改核心不在授权范围）
`core/handle/abortHandle.py:12-19` `handleAbortMessage`：`conn.close_after_chat = False`；`conn.client_abort = True`；`conn.clear_queues()`；发 `{"type":"tts","state":"stop",...}`；`conn.clearSpeakStatus()`。**没有递增的打断计数**；`core/connection.py` 里该字段只有 `:117` 初始化 False 与 `:1166`/`:1234` 两处布尔读取。
⇒ 起点已 True 时「等待期间又被打断」与「起点就是旧值」在布尔上不可区分；因为不能改核心加计数器，选择 **命中后、任何 await 之前的起点归一化**（`_normalize_stale_abort`：清 `conn.client_abort=False`，并把快照里的 `abort` 基线置 False），之后窗口内出现 True 就必定是**这一次**的新打断。归一化只在**命中之后**发生；未命中/未开启等早期 return 路径绝不碰 `conn.client_abort`。
与 v3.0 的差别：v3.0 在「发声前」顺手清 abort（会吞掉刚到的打断），v3.1 删除该清理，改成 `:917`/`:912` 的**发声窗口起点快照**——若此刻已是 True，说明正是「起点 True → 等待期间再次 abort」的现场，直接 `discarded=aborted` 并 `return True`。

### 1.4 接入顺序与「一条输入同时含两类」
nointent 链顺序按你的口径：`route_lighting_command` → `_aitoy_local_route` → **`route_news`** → **`route_city_weather`** → `handle_user_intent`。一条输入同时含新闻与天气时**按先匹配者处理**（新闻在前），不承诺一次执行两个工具；普通聊天两条路由都未命中 ⇒ 原链路完全不变。

---

## 2. 天气包：`C:\AITOY\_tmp\takeover-20261013\city-weather-candidate\`

### 2.1 v3.1 相对 round1/v3.0 改了什么
1. 新增 `_normalize_stale_abort` (`:828-843`) 与调用点 `:884-887`（起点归一化）。
2. 删除 v3.0 里「发声前清 abort」并加复核注释 `:904-905`；改为发声窗口起点快照 `:917-921`（起点 abort=True ⇒ `discarded=aborted`、`return True`）。
3. 返回值语义贯穿到底：命中后**任何**结局都 `return True`（`:900`/`:910`/`:921`/`:927`/`:933`），异常分支同样认领（`:934` 起 `except`：`discarded=exception` 后 `return True`）。未命中仍 `False`。
4. 用例增补 f3（起点遗留 abort → 取数途中再次 abort ⇒ 丢弃且**不清** abort）、f4（起点遗留 abort → STT await 期间再次 abort ⇒ 只发 STT、不写 dialogue/TTS/台账）；f2 改为断言「命中后、任何 await 之前已归一化」；o1–o4 改用 `AbortFlipConn(flip_at=…)` 精确打各分支（o2`flip_at=4` 走 send_snapshot 分支，o3/o4 由 6→5、7→6 对齐新行号）。

### 2.2 最终指纹（`SHA256SUMS.txt` `b6b965e36bd767b7c0a3ad32a110dad1bd355a403b83b66a46a014b1412600cc`，**32 条，含自身所在文档，逐个重算 32/32 一致**；清单不列自身）
| 文件 | sha256 | 大小 / 行数 |
|---|---|---|
| `patches/aitoy_city_weather.py` | `13fae9c1197d8544de4243fa7f7c6f0201a28c00b6855cba5ba4eb6bbef9eb28` | 46723 B / 940 |
| `patches/aitoy_city_weather.PREV`（**真实上一版**） | `0c32a6a4bb97179dee0b76261ebcb9776376d6f4d3bbb4fafcb993e282028ecc` | 37436 B / 803 |
| `round2.diff`（PREV→现行，8 hunks，+202/−65） | `e42055dbff0bfc8a54edb6d3577f152a3c07bbf2bfadeb3f7f7240fd51c2af30` | 20855 B / 343 |
| `integration_starttochat_city_weather.py` | `897634492701890bea5bcbf7e3bb1f67c220ba2a3226909193bdb6ba021f3c40` | 34593 B / 766 |
| `selftest_city_weather.py` | `2290d803db7156d1e4ce0c2ac6d1116143091a9874475ae0e260d5c240368b69` | 44218 B / 1136 |
| `README.md` | `085e5e4bee6efe5060dbde7c91e2a858a612a6860e1002f9b79acc673cf1b969` | 32067 B / 386 |
| `ROUND2_FIXES_20261014.md` | `357f9ab05815ea8378f544323c1cf40ba477e0ce70fb414e475279c950146fd3` | 19827 B / 316 |
| `FIXES_20261014.md`（round1 前后代码对照，历史） | `04a0b0e20d58c9d89487cbaad1c02ed418bab29206cfe4cec2a2b99d37f31de6` | 32805 B / 576 |
| `LEAD_VERIFY_20261014.md`（round1 独立复核，顶部已加过期横幅） | `77d1f756d93cd0163a898735a458f97bd6adad51ad4629c6ec5506faf0e2e8e7` | 8108 B / 71 |
| `evidence/selftest-output-round2-20261014.txt` | `71a49ffe4948c454b9096eadf1b89c144eb2cc82587839d27166d45ad6725072` | 2436 B / 92 |
| `evidence/integration-turn-20261014.txt` | `7342779e306ddea34914b12bc9977551c8030ea205108f608c9a1ce818e21bd1` | 764 B / 19 |
| `evidence/integration-turn-20261014-pre-fix-control.txt`（反向对照） | `14f69d3e8e63365c7757ab18fc561ac40ffd7f2adf6fb5f2a7f45ee9267094e3` | 2058 B / 19 |

> round1 的「没有字节级 diff」问题**已解决**：round2 先落 `.PREV` 再改，diff 由 `difflib.unified_diff(context=3)` 生成，并用独立的手写 applier 套回验证逐字节相同。

### 2.3 v3.1 的关键行（读代码时可直接对）
- `patches/aitoy_city_weather.py:881` `state["hit"] = True`（从这一行起 = 本模块认领该输入）
- `:884 turn = _turn_begin(conn)` → `:887 turn = _normalize_stale_abort(conn, turn)`
- `:896` 取数后复核 → 失效 `:900 return True`（`discarded=superseded|aborted|closed`）
- `:906` 发声前复核 → 失效 `:910 return True`
- `:912-913` 新 `sentence_id` → `:917 send_turn = _turn_begin(conn)` → `:918-921` 起点 abort=True ⇒ `discarded=aborted` + `return True`
- `:922` `_send_answer(...)`（内部 `:738`/`:785` 各一次复核）→ 未发出 `:924-927` `discarded=send_failed` + `return True`

### 2.4 复跑记录（我跑的，原始输出已存档）
| 用例集 | 命令（包根目录） | 结果 | 归档 |
|---|---|---|---|
| 单元自测 | `python -B selftest_city_weather.py` | `cases=89 pass=89 fail=0 asserts=177` **EXIT=0** | `evidence/selftest-output-round2-20261014.txt` |
| 集成（等价 `startToChat` 调用顺序） | `python -B integration_starttochat_city_weather.py` | `cases=16 pass=16 fail=0 asserts=205` **EXIT=0** | `evidence/integration-turn-20261014.txt` |
| **反向对照**（同一 16 例跑在 `.PREV` 上） | `$env:AITOY_WEATHER_MOD="<包>\patches\aitoy_city_weather.PREV"` + 同命令 | `cases=16 pass=3 fail=13 asserts=79` **EXIT=1** | `evidence/integration-turn-20261014-pre-fix-control.txt` |

反向对照的 13 条失败里包含你点名要防的行为，例如「旧请求被淘汰后：不得发 STT」「先到的那条停在天气路由」——**旧代码正是在这些断言上失败**，说明用例真的在测这轮修复，而不是自证同义反复。

---

## 3. 新闻包：`C:\AITOY\_tmp\takeover-20261013\news-candidate\`

### 3.1 v3.1 相对 round1/v3.0 改了什么
1. 新增 `_normalize_stale_abort` (`:716-732`) 与调用点 `:859-862`；`_turn_snapshot` 明确只读（`:686`、`:702`）。
2. 删除 v3.0 的 `:886` 清 abort 与 `:887 after_abort_clear` 复核点；复核点从 5 处收敛到 **4 处**（`:871 after_fetch`、`:902 before_send`、`_send_answer` 内部 `:778`/`:785`）+ **发声窗口快照** `:912`（`phase=send_snapshot`，取代 `after_abort_clear`）。
3. 命中即 True：`:853 parsed = True` → `:873/:899/:904/:916/:927` 与收尾 `:937`。
4. 用例：f2 改写、新增 f3/f4（用 `STT_HOOK["during"]` 在 STT await 期间注入再次 abort）、o2 改 `AbortFlipConn(flip_at=4)` 精确打 `send_snapshot` 分支、o3 6→5、o4 7→6；`main` 注册 `:955` 加入 case_f3/case_f4。

### 3.2 最终指纹（`SHA256SUMS.txt` `dd3998524380c9fc14f54080e0233abee854ab7252d8a57a21926afe3844ca86`，**20 条，20/20 一致**）
| 文件 | sha256 | 大小 / 行数 |
|---|---|---|
| `patches/aitoy_news.py` | `530a12983978352e9403308cf9ec03d5f7a90905e0b1b82921c1e139deb8a105` | 48720 B / 948 |
| `patches/aitoy_news.py.PREV`（真实上一版） | `b40d24eeb1adc5918adda2cd029e344a3a7b8545ea8ac1936019eb0fdef06cfa` | 39216 B / 799 |
| `round2.diff`（8 hunks，+201/−52） | `e926c7d734c521c9c9cb61732d0bf39d508c47f75ef38c16d8053587e82591c2` | 20926 B / 346 |
| `integration_starttochat_news.py` | `850532dc0788053f4a324ee1d6b8cdd93fb86e59cc9417a2bd5d24a983ae8466` | 48622 B / 989 |
| `selftest_news.py` | `eb8cbd2b5022dfd65b6a01e99640f2e387a9d675a6493a397780bfb9d35c4d17` | 40381 B / 795 |
| `README_NEWS.md` | `c109d14739fce9e01a5b1ac0e86da0dd091687051f323486c3838e607cfa1c2d` | 32782 B / 407 |
| `ROUND2_FIXES_20261014.md` | `a99528dfdf8711921aaa10ea9aa422638e2a1f1891813f686353d1268bc13555` | 33196 B / 507 |
| `FIXES_20261014.md`（round1 历史） | `0b3f13644cebfaf1f480d95940a6de9b843212d1fe38812a14369b2d5ad6a96b` | 16393 B / 292 |
| `evidence/selftest-output-round2-20261014.txt` | `da91a8b6500177394a9f646587a3cfb3fb73b70d6506280cfae579abab009c09` | 9824 B / 104 |
| `evidence/integration-turn-20261014.txt` | `8aa24fafa3466bc51c85c57d0d0425a31bed12715a804f1073f47ca9d0ba06fc` | 9465 B / 110 |

### 3.3 v3.1 的关键行
- `patches/aitoy_news.py:853 parsed = True`（命中即认领）
- `:859 turn = _turn_snapshot(conn)` → `:862 turn = _normalize_stale_abort(conn, turn)`
- `:871-873` after_fetch 失效 ⇒ `_discard_turn(..., "after_fetch", ...)` + `return True`
- `:902-904` before_send 失效 ⇒ `"before_send"` + `return True`
- `:912 send_turn = _turn_snapshot(conn)`（sid 已换）→ `:916` 起点 abort ⇒ `"send_snapshot"` + `return True`
- `:937 return True if parsed else bool(state["sent"])`（未命中仍 False）

### 3.4 复跑记录
| 用例集 | 命令 | 结果 | 归档 |
|---|---|---|---|
| 单元自测 | `python -B selftest_news.py` | `SUMMARY: 101 checks, 0 FAIL` **EXIT=0** | `evidence/selftest-output-round2-20261014.txt` |
| 集成（等价 `startToChat` 调用顺序） | `python -B integration_starttochat_news.py` | `SUMMARY: 92 checks, 0 FAIL` **EXIT=0** | `evidence/integration-turn-20261014.txt` |

**诚实缺口**：新闻侧没有 `AITOY_NEWS_MOD` 这类模块路径覆盖开关，因此**没做**与天气同规格的「同一用例跑在 PREV 上」反向对照；如果你要求对等，我加开关后补跑（预计 30 分钟内交）。

---

## 4. 你可以怎么自证（复制粘贴即可，均离线、零网络）

```powershell
# 0) 两包 diff 逐字节套用校验 + 全部 .py 编译（我都跑过：ALL_APPLY_IDENTICAL= True, EXIT=0）
cd C:\AITOY\_tmp\takeover-20261013
python -B _final_check.py

# 1) 天气
cd C:\AITOY\_tmp\takeover-20261013\city-weather-candidate
python -B selftest_city_weather.py                     # 期望 cases=89 pass=89 fail=0 asserts=177
python -B integration_starttochat_city_weather.py      # 期望 cases=16 pass=16 fail=0 asserts=205
$env:AITOY_WEATHER_MOD="C:\AITOY\_tmp\takeover-20261013\city-weather-candidate\patches\aitoy_city_weather.PREV"
python -B integration_starttochat_city_weather.py      # 期望 cases=16 pass=3 fail=13 asserts=79（EXIT=1）
Remove-Item Env:\AITOY_WEATHER_MOD

# 2) 新闻
cd C:\AITOY\_tmp\takeover-20261013\news-candidate
python -B selftest_news.py                             # 期望 SUMMARY: 101 checks, 0 FAIL
python -B integration_starttochat_news.py              # 期望 SUMMARY: 92 checks, 0 FAIL

# 3) 哈希抽查（清单不列自身；按需对任意行）
cd C:\AITOY\_tmp\takeover-20261013\city-weather-candidate
Get-FileHash patches\aitoy_city_weather.py -Algorithm SHA256
```

环境：Windows PowerShell 5.1（`pwsh` 不在 PATH）、Python **3.12.10**。测试里所有网络/LLM/TTS 都是内存桩，**不碰设备、不碰容器**。

---

## 5. 已知边界（诚实清单，请据此裁量）

1. **两包都未部署、未上真机。** 集成用例模拟的是 `receiveAudioHandle.startToChat` 的调用顺序与 conn 生命周期（含 `abort`、`close_after_chat`、`clear_queues`），不是真机串口实录。
2. **共享世代依赖 `patches/aitoy_lighting.py`** 现役的 `invalidate_lighting_reply`（`:287-289`）。若该 patch 被回滚/改名，两包的 `gen_present` 会退化为 `sentence_id` 比较——回合判据变弱但仍不会把旧答案播给新问题（`sentence_id` + abort 复核仍在）。部署前我会再确认该 patch 在位。
3. **一条输入同时含新闻与天气**：按先匹配（新闻）处理，不承诺双工具执行（你的口径）。
4. **真实上一版字节**：两包 `.PREV` 都是真货（天气 `0c32a6a4…`/803 行，新闻 `b40d24ee…`/799 行）；diff 已用独立 applier 验证可逐字节还原现行文件。
5. **round1 遗留的历史文件**（`FIXES_20261014.md`、`LEAD_VERIFY_20261014.md`）保留第一轮的行号/哈希快照，其内部引用的是**当时**的文件（例如 `LEAD_VERIFY` 顶部的横幅已写明「本表已被 ROUND2 §1/§10 与 SHA256SUMS 取代」）。这不是漏改。
6. 天气模块行数口径：`940 行` = 按 `\n` 切分去掉末尾空串；若用 `wc -l` 类工具可能差 1 行，属口径差异。

---

## 6. 部署计划（**等你通过后**我才执行，两包分别部署）

1. 天气先：按 `city-weather-candidate/README.md` §8 —— 备份（唯一备份目录 `/opt/xiaozhi/backup/city-weather-<ts>/`，含重建前日志与 SHA256SUMS）→ 落 `/opt/xiaozhi/patches/aitoy_city_weather.py`（644 root，LF，sha 见 §2.2）→ compose 加一行 `:ro` 挂载 → `docker compose config -q` → hook 插 3 行（`route_lighting_command`/`_aitoy_local_route` 之后、`handle_user_intent` 之前）→ 只重建 voice。
2. 新闻随后独立部署：`news-candidate/README_NEWS.md` §6 —— **改/删 env 必须 `docker compose up -d --force-recreate --no-deps xiaozhi-esp32-server`（只重建 voice）才生效**；旧 README 里「删/置 0 即立刻生效」的说法已更正为错误。
3. 两次都走**硬空闲门**（设备空闲、无会话在跑）+ 唯一备份 + 探针 + 台账；部署前后各存一份日志/sha 对账。
4. 音乐包**不动**。

---

## 7. 音乐包（不在本次范围，仅供你排期）

音乐 v3（在线随机点播）另包另审：`C:\AITOY\_tmp\takeover-20261013\music-candidate\`。当前状态：`selftest_music.py` `SELFTEST PASS 263/263`（0 FAIL、EXIT=0）、round3 真机校准已并入证据（`evidence/jamendo-calibration-round3-20261014.*`，已脱敏），「安静/轻松/舒缓」由未校准改为 `tags=chillout` 并标 `verified=True`。**播放仍是在线随机抽样（有界 offset + `_pick_by_seed`），不把校准返回的两条样本当白名单。** 包内正在做最后清理与清单刷新，完成后我单独发短审捆绑。
