# 第五轮：天气语义四条（历史时态 / 同 session 城市沿用 / 指代缺上下文 / 会话与上下文 TTL）

日期：2026-10-15（Asia/Shanghai）　范围：`C:/AITOY/_tmp/takeover-20261013/city-weather-candidate/` **只准备，未部署**
任务依据：`_tmp/takeover-20261013/发给Harness_天气新闻放行与音乐复审_20261014.md`（§天气）与 `发给Harness_音乐最后竞态收口与后续准备.md`（§3）

本轮只补**语义**，不扩接口：没有新增环境变量、没有新增参数、`route_city_weather(conn, text)` 签名与「命中即 True」（README §12.2）都不变。
改动全部落在单文件 `patches/aitoy_city_weather.py`；改前真实字节另存为 `patches/aitoy_city_weather.py.PREV-R5`。

---

## 1. 先留真实 PREV（不是合成基线）

| 项 | 值 |
| --- | --- |
| 来源 | `patches/aitoy_city_weather.py` 改动**前**原样复制 |
| 文件 | `patches/aitoy_city_weather.py.PREV-R5` |
| 字节 / 行 | 48694 B / 964 行（LF，无 BOM） |
| sha256 | `d29a05b5e6ff650bc67eacfea000604f7b63e69e6126a07f60cebf8a5777c535`（= 部署版前 8 位 `d29a05b5` 口径一致） |
| 复制方式 | `Copy-Item patches/aitoy_city_weather.py patches/aitoy_city_weather.py.PREV-R5` |

改后 `patches/aitoy_city_weather.py`：54648 B / 1044 行，sha256 `8ac93f44cea42db491c73246be3e63a13a8c8e24b950f9a1b20aa6a756448fb3`。

### 1.1 PREV-R5 上的修前现场（离线探针，时钟固定 `_NOW=2026-10-14 10:00`）

| 输入 | PREV-R5 parse 结果 | 说明 |
| --- | --- | --- |
| 广州昨天天气怎么样 | `city=None period=current unsupported=True`，`unknown_city=广州昨天` | 把「广州昨天」当地名 → 回城市表 |
| 昨天天气怎么样 | `unknown_city=昨天` | 同上 |
| 前天广州天气如何 | `city=广州 period=current` | **拿今天的数据冒充前天** |
| 昨天广州下雨了吗 | `city=广州 period=days days=3 rain=True` | **拿未来三天预报当历史答** |
| 昨晚天气怎么样 | `unknown_city=昨晚` | 回城市表 |
| 那明天呢 / 明天呢（ctx 有广州也如此） | `None` | 落 LLM，城市没用上 |
| 那明天会下雨吗 | `unknown_city=那明天` | 把「那明天」当地名 |
| 那里 / 那儿 / 那边的天气怎么样 | `unknown_city=那里/那儿/那边` | 城市表话术，没问「哪个城市」 |
| 那边会下雨吗 / 那里会下雨吗 | `unknown_city=那边/那里` | 同上 |
| 这里天气怎么样 / 本地天气怎么样 | `city=None`（本地） | 本来就对，本轮不动 |
| 广州昨天的天气 / 昨天呢 / 昨天 / 上周五广州天气 | `None` | 整句不接（本轮对「广州昨天的天气」改为历史话术） |

## 2. 改动（四条语义，现行行号）

新增常量：`_PAST_DAY_PAT` :187、`_HISTORY_MARKER_RE` :191、`_HISTORY_FUTURE_BLOCK_RE` :193、`_HISTORY_ASK_RE` :195、
`_HISTORY_NO_CITY_ANSWER` :198、`_HISTORY_ANSWER_TMPL` :199、`_FOLLOWUP_DAY_RE` :202、`_PRONOUN_RE` :208、`_PRONOUN_ANSWER` :209。

### ① 历史时态（parse :438-444 / 应答 :710-713 / 路由 :990-991）

* 触发：`_PAST_DAY_PAT` = 大前天|前天|前日|前晚|昨天下半夜|昨天(早上|上午|中午|下午|晚上|夜里)|昨晚|昨日|昨天|昨儿|上(个)?(星期|周|礼拜)[一二三四五六日天]|上(个)?(星期|周|礼拜)|上(个)?月；
  **裸「上」不匹配**，因此 上海 / 上午 / 上班 不受影响。
* 排除：同句出现未来词（`_HISTORY_FUTURE_BLOCK_RE` :193 = 明天|明日|后天|后日|未来|接下来|后面|之后|这几天）→ 按未来口径走（用例 h11）。
* 要求句子有天气/雨雪信号或问句形态（`_HISTORY_ASK_RE` :195）：「昨天」「前天」「上周」这种**裸时间词仍然返回 None**，与第三轮「几度」同一取舍（用例 h08）。
* 拒绝规则（否定 / 引述 / 假设 / 转述 :430-433）**先于**历史分支：「如果明天下雨怎么办」「明天不会下雨吧」「听说昨天广州下暴雨」「昨天广州不会下雨吧」照旧 None（用例 h10）。
* 应答：有城市名 →「广州的历史天气暂未开通，只能查今天和往后几天的。」；无城市名 →「历史天气暂未开通，只能查今天和往后几天的。」
  （措辞含「历史」+「未开通」，不含「只查得到」「未来」「℃」；这是本轮**新增断言**的措辞选择，不是放松任何旧断言。）
* 取数：路由层在 `req["historical"]` 时直接 `result={"ok":False,"reason":"historical_unsupported",...}`（:990-991），**一次 `get_weather` 都不发**，也绝不拿今天/明天的数据冒充（用例 h01-h07、h09）。
* 城市名仍要认出来：`_CITY_BOUNDARY_RE` :236-241 增加 大前天|前天|前日|昨日|昨天|昨儿|昨晚，使「广州昨天的天气」里 广州 仍是城市名（这也是 f10 追问链依赖的点）。

### ② 同 session 城市沿用（parse :422-427）

* `_FOLLOWUP_DAY_RE` :202 整句锚定：`(那|那么|哪|嗯|呃)?(今天|明天|后天|今日|明日|后日)(的)?(天气|气温|温度)?((会|要|有|会不会|下不下)(下雨|下雪)?)?(吗|呢|呀|么)?`。
* 上下文（`CTX_TTL` 240 s）里有城市且句式为自然追问 → 沿用该城市，`followup=True`，period/days 由 `_period(body)` 重算，雨词由 `_RAIN_RE` 判（「那明天呢」「那明天会下雨吗」）。
* 城市**只从本连接的上下文取**（`conn` 上的 `_CTX_ATTR`）：不跨用户、不跨 session（用例 f08 用两个 FakeConn 断言互不可见）。

### ③ 指代缺上下文（parse :458-463 / 应答 :708-709 / 路由 :988-989）

* 只有明确说「这里/本地/这边…」（`_LOCAL_WORDS` :174）才切 IP 城市；没有上下文的「那里/那儿/那边/哪里/哪儿/哪边」+ 天气/雨 → `pronoun=True`，回答「你是想问哪个城市的天气？」。
* 不把指代词当城市名（修前它进 `unknown_city` 回城市表），也不偷偷沿用过期广州；「广州那边」因为点名了城市，仍答广州（用例 p03）。
* 路由层 `req["pronoun"]` 直接 `{"ok":False,"reason":"pronoun_no_context"}`（:988-989）——**零取数**。

### ④ 无上下文的雨天追问（parse :448-454）

* 「那明天会下雨吗」在**没有**上下文时按「本地明天 + 雨」处理（`city=None period=tomorrow rain=True followup=True`），不再当成地名「那明天」。
* 「那明天呢」（没有任何天气词）仍不接（用例 f05 与 h08 一起守住这条边界）。

### 刻意未动

`_WEATHER_RE` / `_RAIN_RE` / `_REFUSE_RE`、`fetch_weather()`、报告解析、`MAX_ANSWER_CHARS=150`、开关与 fail-closed 白名单、
回合语义 v3/v3.1、`_turn_begin/_turn_check/_normalize_stale_abort`、缓存口径（按城市 900 s）。

## 3. 测试（全部离线：零网络 / 零 LLM / 零 TTS；逐条顺序执行，不并行）

新增 `test_weather_semantics_round5.py`（495 行）：自带 FakeConn/FakeTTS/FakeQueue/FakeDialogue + `install_send_path`/`install_loader`，
固定时钟 2026-10-14 10:00，读真实 fixture `fixtures/report_guangzhou_real.txt`；可用 `AITOY_WEATHER_MOD` 指定被测模块（反向对照用）。

| 组 | 条数 | 覆盖 |
| --- | --- | --- |
| h01-h11 | 11 | 历史时态：有城市/无城市、昨晚/上周五/上个月/大前天/昨天有没有雨、裸时间词不接、非天气过去句不接、拒绝句不拦、同句未来词按未来 |
| f01-f10 | 10 | 沿用：TTL 内沿用、无上下文不接、无上下文雨问按本地、TTL 到期、跨连接隔离、两个真实 route 回合、历史回合后的追问 |
| p01-p07 | 7 | 指代：问清城市、零取数、广州那边仍答广州、这里/本地走本地、非天气句不接 |
| d01-d04 | 4 | 应答文案（含长度上限）、接口未扩大（无新环境变量/参数）、开关关闭时不认领 |

```
新候选：test_weather_semantics_round5.py  cases=32 pass=32 fail=0 asserts=109  EXIT=0
新候选：selftest_city_weather.py          cases=105 pass=105 fail=0 asserts=208 EXIT=0
新候选：integration_starttochat_city_weather.py  cases=18 pass=18 fail=0 asserts=224 EXIT=0
反向（PREV-R5）：test_weather_semantics_round5.py  cases=32 pass=11 fail=21 asserts=74 EXIT=1
反向（PREV-R5）：selftest_city_weather.py          cases=105 pass=105 fail=0 asserts=208 EXIT=0
反向（PREV-R5）：integration_starttochat_city_weather.py  cases=18 pass=18 fail=0 asserts=224 EXIT=0
```

反向对照失败 21 条正是 h01-h07、f01-f04、f06、f08-f10、p01、p02、p06、p07、d01、d02；两套既有用例在**新旧两侧都全绿**。
原样输出：`evidence/round5-test-new-20261015.txt`、`evidence/selftest-round5-20261015.txt`、`evidence/integration-round5-20261015.txt`、
`evidence/reverse-control-round5-20261015.txt`、`evidence/diff-apply-round5-20261015.txt`（均为 UTF-8 无 BOM、LF）。

## 4. 既有断言冲突检查（要求逐条说明，不许偷偷改断言）

结论：**没有任何旧断言与本次语义冲突，旧测试一个字都没改**（`selftest_city_weather.py` 与 `integration_starttochat_city_weather.py` 的 sha256 与上一轮完全一致：`7c8cb533…`、`d4f7161e…`）。

* 对两套旧测试全文检索 昨天|前天|历史|那里|那儿|那边|哪儿|哪里|明天呢|那明天|沿用|3|.keys()|== { 等关键词，**没有**任何一条对上述句子的行为断言；
  唯一的「昨天」命中在 fixture/报告文本里（`selftest_city_weather.py:1047, 1055, 1065, 1066, 1069, 1124, 1150, 1155, 1160`），不参与断言。
* 旧测试里唯一涉及「未支持地名」的断言是城市表话术（`我现在只查得到…`），触发输入是 深圳 / 广州塔 / 几度 之类**真实地名/量词**，与「历史词」「指代词」不是同一批输入；新语义只在后者生效，因此互不影响。
* 反向对照本身也提供了正面证据：把旧两套用例指到 PREV-R5 仍是 105/105 与 18/18 —— 说明旧断言描述的行为在新旧两侧都成立。

## 5. diff 与双向逐字节一致

`round5_weather_semantics.diff`：12682 B / 178 行，6 个 hunk，+82/−2，UTF-8 无 BOM、LF（`header_bytes=3546`）。
生成器 = 套用器：`_mk_round5_diff.py`（BASE 取脚本自身目录，`a/` `b/` 前缀，n=3 上下文；内含**独立编写**的 unified-diff 解析/套用器：校验每个 hunk 头、逐行比对上下文/删除行、核对声明的行数）。

* 正向：`PREV-R5 + round5_weather_semantics.diff` → 重算 sha256 `8ac93f44…`，与 `patches/aitoy_city_weather.py` **逐字节一致**（`forward_identical=True`）。
* 反向：`新候选 + 反号 diff`（hunk 头与 ± 号交换）→ 重算 sha256 `d29a05b5…`，与 `PREV-R5` **逐字节一致**（`reverse_identical=True`）。
* 本机 `git apply` 是空操作，因此不依赖 git；套用器留在包内可复跑（`python _mk_round5_diff.py`）。

## 6. 会话 / 上下文 TTL 与不串号（设计口径）

* 上下文只写在**连接对象**上（`_CTX_ATTR` / `_get_ctx` :496 / `_set_ctx` :500），且只在**真正播出去之后**才写（`route_city_weather` :1032）；失效回合不写（沿用 v3.1 语义）。
* `CTX_TTL` 240 s（:82）到期即不沿用；另一个连接读不到同一份上下文（用例 f07 / f08）。
* 历史回合**不把 historical 落进上下文**（`_set_ctx` :503-504 归一化回 `current`），避免后续追问继承一个查不到的口径（用例 f10 顺带断言后续追问仍为 current）。

## 7. 边界：两件事分开标注

1. **本轮的四城限制（现状，未变）**：城市表仍是 `AITOY_CITY_WEATHER_CITIES` 缺省 广州/江门/北京/上海；白名单外的城市名照旧回「我现在只查得到…这几个城市的天气」。本轮**没有**放宽、也没有新增城市。
2. **更广城市支持（另立议题，本轮不做也不承诺）**：扩城市 = 城市词表 + 数据源口径 + 「未支持城市」话术 + 真机验证，是**另一件事**；本轮不擅自扩大接口承诺。

## 8. 交付件与 sha256

| 文件 | 字节 | sha256 |
| --- | --- | --- |
| `patches/aitoy_city_weather.py`（新候选） | 54648 | `8ac93f44cea42db491c73246be3e63a13a8c8e24b950f9a1b20aa6a756448fb3` |
| `patches/aitoy_city_weather.py.PREV-R5`（真实改前副本） | 48694 | `d29a05b5e6ff650bc67eacfea000604f7b63e69e6126a07f60cebf8a5777c535` |
| `round5_weather_semantics.diff` | 12682 | `9ee8ba9c958688a236946f046876d742acb22b75f174db5fc3071a16793c733d` |
| `test_weather_semantics_round5.py`（新增） | 19185 | `741782af04f9da5e1ead1cf971ef85706763f1c62e00fa146e844b8b8166b7e1` |
| `_mk_round5_diff.py`（diff 生成/套用） | 9429 | `212793bd6eefeeaa78e0b5aeca09269959f6a8935c71bde67e49a37d03dcfa4f` |
| `_r5_prev_run.py`（PREV 反向对照运行器） | 2240 | `32dcddce12faec9855c8b2af001e85edd8b4743ba38ecb19deed5280530ccf4c` |
| `_r5_evidence.py`（证据落盘） | 3394 | `e1f4f8c9143a6e3c770658534f6f791d6d068ceb16686847cfbe684ba184c10d` |
| `README.md`（新增 §14） | 44062 | `37c82bac736a2f69fe09f4c528d995e4243fc961d1308539c675f16cc7b4d705` |
| `evidence/round5-test-new-20261015.txt` | 1175 | `14703021b0c0abb9969ae76228d08d48ce15e60784ada25c42e8d6f3835f15a0` |
| `evidence/selftest-round5-20261015.txt` | 3103 | `bc5f21deaba019c8bc85f10a53677d50a09dc0102f9deaf43a21b7357ec9b494` |
| `evidence/integration-round5-20261015.txt` | 977 | `6199c0fe40ed3d66ae4817ab70b0e9b43252fa2d474e50ecf27f8b302e3ea001` |
| `evidence/reverse-control-round5-20261015.txt` | 8611 | `a8f5ba207ae37df0cd455002974d9a4e11e7c6f6340318936d2e2b553f17a685` |
| `evidence/diff-apply-round5-20261015.txt` | 622 | `a3db5ae6ea4dc25fcf8893a9330f75fa708d139a0e2a673894a2ed3a64acf7df` |
| `selftest_city_weather.py`（**未改**） | 50071 | `7c8cb533f8c9051e34dcab468f611acdceed04ad394a4f23a3ff934bda6cd7d4` |
| `integration_starttochat_city_weather.py`（**未改**） | 37089 | `d4f7161e8259344fce23d204319d7b5468c2e8c308706a49e1e0434f2c98f858` |

`SHA256SUMS.txt` 由 `_mk_sums_round5.py` 重建（排除：清单自身、生成器、`__pycache__`、`.git`、`_dbg_*`、`_verify*`），条目按路径排序，UTF-8/无 BOM/LF。

* **自 sha 说明**：清单不能把自己写进清单，因此 `SHA256SUMS.txt` 自身的哈希写在**侧车** `SHA256SUMS.self.txt`（`self_sha256` + `entries`，该文件同样被排除，所以不存在「改清单→改哈希」的死循环），生成器同时把 `self_sha256` 打印到 stdout。
* 留档：`evidence/sums-round5-20261015.txt`（由生成器先落盘再参与哈希，内容只含条目数与关键文件哈希，不含自身哈希）；生成器**连跑两次 self_sha256 相同**（幂等，已验证）。
* 探针用的临时目录 `_r5_scratch/`（`_hashes.py`、`probe_semantics.py`、`probe_semantics2.py`、`probe_prev_r5.py` 共 4 个一次性脚本）已删除，其结论已在 §1.1 的表格里；不在清单内。

## 9. 交审与回退（本轮未执行）

* 本轮**未部署**、未重启 voice、未连服务器、未改数据库/环境变量；也不与音乐包捆绑（`music-candidate/` 全程未触碰）。
* 放行后按 README §8 流程：备份（含 `.before`）→ 落 `/opt/xiaozhi/patches/aitoy_city_weather.py` → `config -q` → 只重建 voice → 容器内真模块 parse 探针 → 健康/SHA/参数核对。
* 回退：整包用 `patches/aitoy_city_weather.py.PREV-R5`（`d29a05b5…`）覆盖后重建 voice；或按 §2 四条语义分别整块回退（三条新分支 + 城市边界词表 + 应答/路由两处优先分支，位置都是连续的）。

## 10. 已知未覆盖（诚实清单）

1. **真机一次都没跑**：没有串口/容器日志证据，「历史天气暂未开通」的实际播报、TTS 时长、被误触发的概率都未验。
2. 「上周五广州天气」「广州上周的天气」会答历史未支持；更远的说法（比如「上上个月」）没有单独设计，只按同一模式匹配。
3. 指代词表只覆盖 那里/那儿/那边/哪里/哪儿/哪边；方言说法（「那块儿」「那边儿」）仍会回城市表——属词表数据问题，不是语义范围。
4. 上下文沿用只在**同一连接**内成立：用户换设备/重连后需要重新点名城市（与 §12 的 ctx 语义一致，未做持久化）。
5. 历史分支的触发面（哪些「上X」说法算历史）是按语料手工列的，真机语料可能还有漏；漏掉的会退回原来的「未知地名 → 城市表」行为，**不会**误答历史。
