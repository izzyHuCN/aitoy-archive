# LEAD_VERIFY_20261014 —— 指定城市天气候选包（父代理独立复核）

> 说明（v3.1 追加）：本文件记录的是**第一轮**（round2 之前）的核实快照，表内字节/行/sha 均为当时值，已被 `ROUND2_FIXES_20261014.md` §1/§10 与包内 `SHA256SUMS.txt` 取代。
- 复核人：主 agent（Lead）。首轮复核：2026-10-14 01:00–01:05；**本文件为复核订正版**（复核时刻读到的 README/FIXES 是子代理仍在收尾的中间版本，见第 5 节）。
- 复核对象：`C:\AITOY\_tmp\takeover-20261013\city-weather-candidate\`
- 复核方式：**只读**。重算哈希 + 独立跑自测 + 逐条读代码核对三处修复 + 确认被调用方签名。未 SSH、未部署、未调用真实天气 API、未改包内任何文件（本文件本身是 Lead 新增的复核记录）。

## 1. 最终指纹（本文件定稿时的实测值）

| 文件 | 字节 | sha256 |
|---|---|---|
| `patches/aitoy_city_weather.py` | 37436（803 行 / CR=0） | `0c32a6a4bb97179dee0b76261ebcb9776376d6f4d3bbb4fafcb993e282028ecc` |
| `selftest_city_weather.py` | 40069（1065 行 / CR=0） | `b4b5c1c1f4057c1a50b76bf5840383dc141b2e95a65b6aedb80f889d9529e164` |
| `README.md` | 18673（235 行） | `0b8df4af43f0a631c3b97aff569b5ddbdd038607fef88ce37eb567674abcbed3` |
| `FIXES_20261014.md` | 32120（568 行） | `b0c69c5cf2ab4824aa0bf2c275274b73b8fa052094f6eaa8a9dcaa9b6cc377a0` |
| `evidence/selftest-output-20261014.txt` | 2402 | `984077caf7b2447d383a5a259237b87243a01c2341c36457f4d9a80d5c178ee0` |

- `SHA256SUMS.txt` **覆盖包内全部 24 个文件（不含自身）**，逐个重算 **24/24 一致**；本文件（`LEAD_VERIFY_20261014.md`）也在清单内。
- 清单**不列自身**（列了就会自引用循环）；`SHA256SUMS.txt` 自己的 sha 记录在包外的 `C:\AITOY\_tmp\takeover-20261013\REVIEW_BUNDLE_20261014.md`。
- 首轮交付时的三个夹具未被改动：`fixtures/report_guangzhou_real.txt` `2f44f60d…`、`fixtures/report_jiangmen_synthetic.txt` `adcd993e…`、`fixtures/report_city_lookup_failure.txt` `00cb490c…`。

## 2. 独立运行自测

`python -B selftest_city_weather.py` → **`cases=87 pass=87 fail=0 asserts=163`，退出码 0**（本机 Python 3.12.10；子代理另在 3.12.14 上跑过同样结果）。
分组：H5 回合失效、M7 跨午夜、K6 城市匹配共 18 项为本次新增；原 69 项全部保留且全绿。

## 3. 代码级核对（三处点名缺陷逐条）

1. **回合有效性**（`patches/aitoy_city_weather.py:716-740` 定义，`:743` 起 `route_city_weather`）
   - `:767 turn = _turn_begin(conn)` 在网络查询**之前**记回合（generation 自增 + `conn.sentence_id` 快照）；
   - `:773` 唯一的长期 `await`；`:776-780` 复核失败即整条丢弃：不改 `conn.sentence_id`、不发 STT、不写 dialogue、不进 TTS 队列、不置 ctx；
   - `:785-787` 只在回合仍有效时才清 `conn.client_abort`，清完二次复核；`:788-793` 换新 sentence_id 并发送。
   - 附带修复：补上原先缺失的 `TAG`（`:674`）与 `_log`（`:677`）——原缺失会让日志分支抛 `NameError` 被外层 `except` 静默吞掉。
2. **跨午夜缓存**（`:456-489`、`:498-552`）
   - 缓存条目改存**原始报告文本**；命中后按查询当日 `_parse_report(report, now_ts)` 重解析（`:514`）；
   - `_days_on_or_after` 丢弃 `date < 今天` 的预报日（`:517`）；预报日**全部**过期 → 丢缓存重取（`:518-520`）；跨日命中清 `abstract`/`basic`（`:522-525`）；
   - 取回后城市不符 → `city_mismatch`，**绝不复用别的城市数据**（`:546-548`）；
   - 播报口径同步：`:602-603`（来源/日期）、`:612`（days 窗口）、`:640-652`（today/tomorrow/day2 按日期定位，**已删「位置兜底 days[offset]」**）、`:659`（current 找当天）。
3. **城市规范化匹配**（`:171-183` 正则、`:186-239`）
   - `_fold`（全角→半角 / 去空白 / lower）→ `_city_forms`（逐级剥行政区后缀）→ `_city_matches` **逐个相等**，**删掉双向子串**；仅放行「报告名 = 请求城市 + 纯行政区后缀串」；
   - `:242-254` `_find_known_city` 要求城市名之后是合法边界（「广州塔」「广州东」不再命中「广州」）；
   - `:267-276` `_find_city` 识别不出即走既有「查不到」路径；缓存键 `:447-449` `_city_key`。

## 4. 集成事实（确认不是「异步假象」）

- 被调用方 `get_weather.py.CURRENT:165` 是 `async def get_weather(conn, location=None, lang="zh_CN")`，内部 `:114`/`:127` 用 `await client.get(...)` ⇒ 模块 `:535` 的 `await asyncio.wait_for(fn(...), timeout=FETCH_TIMEOUT)` 是**真可取消**的异步等待，不是把同步 HTTP 包在协程里。
- 常量：`FETCH_TIMEOUT = 8.0`（`:57`）、`CACHE_TTL = 900.0`（`:58`）、`CTX_TTL = 240.0`（`:59`）、`MAX_ANSWER_CHARS = 150`（`:56`，与现役 150 字护栏一致）、`MAX_FORECAST_DAYS = 7`（`:60`）。
- 门禁：`TARGET_MAC = "d0:cf:13:31:63:d4"`（`:52`）、`AGENT_WHITELIST` 三语（`:53`）、默认关闭（`:74-75`，仅 `AITOY_CITY_WEATHER=1` 打开）、取不到 agent 标识时用运维声明 `AITOY_CITY_WEATHER_AGENT`（`:112-119`）。
- 城市白名单默认 `("广州","江门","北京","上海")`，可用 `AITOY_CITY_WEATHER_CITIES` 覆盖（`:54`、`:78-83`）。

## 5. 复核过程订正（诚实记录）

- 01:01:52 我写下首版复核记录时，子代理**仍在收尾**：它随后把 `README.md` 与 `FIXES_20261014.md` 又改了一版（README 行数订正 804→803、FIXES 增补「关键代码行索引」表）。
- ⇒ 首版复核记录里的 `README.md`（18666 B / `a1c8c7e0…`）与 `FIXES_20261014.md`（28602 B / `24bb5493…`）是**中间版本**；**模块与自测的字节从未改变**（`0c32a6a4…` / `b4b5c1c1…`，与我首轮读数一致）⇒ 第 3 节的代码级结论仍然成立。
- 本文件已按最终版本重算全部指纹；`SHA256SUMS.txt` 已按最终文件集重建（24 条，全部一致）。
- 教训：**子代理"报告完成"之前不要固化引用值**；本次因 Lead 与子代理写同一包而产生一次短暂不一致，已订正，未影响任何部署（该包从未上云）。

## 6. 诚实缺口（**不得当成已通过**）

1. **修前副本不可得 → 无法提供字节级 unified diff。** 子代理原地覆盖写，未留 `.PREV`；本机搜索（`**/*city_weather*` 全盘、按字节数 26766 扫 `_tmp/takeover-20261013`）无修前文件；`_tmp/` 被 `.gitignore:48` 排除 ⇒ 无 git 历史可复原。替代审查材料：`FIXES_20261014.md` 的修前/修后代码对照 + `evidence/before-after-demo.py`/`before-after-demo-output.txt` 的确定性复现 + 本文件第 3 节的 file:line 核对。**后续候选一律"先落 .PREV 再改"。**
2. 未部署、未上设备：真机中文（广州天气怎么样 / 广州最近三天会下雨吗 / 最近几天有没有下雨 +「我问的是广州」追问）、英西语均**未实测**。
3. 回合字段真机时序未验（`sentence_id`/`client_abort`/`close_after_chat` 是否确在同一 await 窗口内翻转）；真机跨午夜未验（离线只注入时钟 `_NOW`）。
4. 城市边界是白名单语义：方言新说法（如「广州这边儿」）会走「查不到」（**有意：宁少答不错答**）；删掉位置兜底后，报告缺「今天」那行时改播「查不到」，观感待真机。
5. 缓存仍为进程内字典，不跨进程/worker；时效依赖宿主时钟。
6. 我未逐条复核 `evidence/*.txt` 内原始抓取记录，也未新增任何真实 API 调用。

## 7. 结论

- 三处点名缺陷在代码层**均已按要求修到位**；离线自测 87/87、包内哈希 24/24 一致 ⇒ **可以交 Codex 短审**。
- 审查输入 = 「FIXES 前后对照 + before/after 复现证据 + 本文件」；**请勿把"没有 unified diff"理解为"没改动"或"改动不可审"**。
- 部署与真机验收需用户/Codex 明确批准（用户口径：审过即部署，仅 63:d4 中文先行）。
