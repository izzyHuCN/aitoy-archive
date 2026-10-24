# 指定城市天气候选 v1（aitoy_city_weather）——**候选，未部署**

面向：单板 `d0:cf:13:31:63:d4` / agent `ag_rabbit_r26_zh` 的中文试用。
状态：离线全绿（`selftest_city_weather.py` **89/89、177 断言、EXIT=0**；另加 `integration_starttochat_city_weather.py` **16/16、205 断言、EXIT=0**，全部零网络/零 LLM/零 TTS），**未部署、未重启、未改数据库**。
2026-10-14 修复三处 bug（回合有效性 / 跨午夜缓存 / 城市匹配），见第 11 节与 `FIXES_20261014.md`。
2026-10-14 第二轮（Codex 短审必修）把「回合有效性」重做成 **回合语义 v3 + 返回值语义**：见第 12 节与 `ROUND2_FIXES_20261014.md`；第 11.1 节的旧判据已被 v3 取代（代码里 `_turn_begin`/`_turn_valid` 已不存在）。

---

## 1. 要解决的问题（已实证的根因，不是猜测）

2026-10-13 串口实录（`_tmp/takeover-20261013/zh-local-tools-first-live.log`，session `aca4adeb-d50c-4f34-9cba-630caca7ed2e`）：
用户连问「最近几天有没有下雨」「我问的是广州」「广州最近几天天气大概怎么样」「查到了吗」，
模型反复说「我去查」，**容器日志里 0 次 get_weather 调用**，最后拿江门的数据编广州的答案。

根因链（只读取证）：

| 环节 | 事实 |
| --- | --- |
| 默认位置 | `core/utils/util.py:76` `get_ip_info(ip_addr, logger)`（whois.pconline.com.cn/ipJson.jsp）→ 本设备出口 IP 解析为**江门** |
| 注入 | `core/utils/prompt_manager.py:144` `_get_location_info(client_ip)` → `:166` `_get_weather_info(conn, location)` → `:187` `await get_weather(conn, location=location, lang=zh_CN)` → `:232` 写进 system prompt 的 `{weather_info}` |
| 结果 | 模型上下文里**只有江门未来 7 天**；get_weather 的工具描述还写着「用户未指明其他城市时绝对不要调用此工具」 |
| 后果 | 模型不调用工具（0 次网络查询），只用江门数据「编」广州；「我去查」是口头承诺 |

补充取证：全库 160 个文本列扫描「江门」命中 **0**（不含 ai_agent.summary_memory / system_prompt）⇒
江门既不在数据库、也不在 system prompt，纯粹来自出口 IP 解析（证据 `evidence/db-scan-jiangmen-20261014.txt`）。

**指定城市路径本身是可用的**（不是网络或凭据问题）：容器内显式装好 v10 注入后调用
`get_weather(conn, location="广州", lang="zh_CN")`，1.92 s 返回 346 字符真实报告、含「广州市」、无「江门」
（证据 `evidence/live-guangzhou-call-v2-20261014.txt`；缓存键 `full_weather_{location}_{lang}` 按城市分键，不会串到江门）。

## 2. 做法（不改现役任何机制）

* 只在 nointent 链路最前面做**定向识别**：既说天气、又点名城市（或明确问本地）才命中；未命中完全走原聊天。
* 命中后调用**现役同一个、已被 v10 注入凭据的** `plugins_func.functions.get_weather.get_weather`，
  显式传 `location=<城市>`；城市与预报周期是结构化参数，不是让模型自己拼。
* 回答只用报告里解析出的内容（城市 / 观测或预报日期 / 来源），不改写成模型常识；
  **查广州失败时绝不复用江门的数据**（有专门的用例 f15 守这条）。
* 900 秒按城市缓存 + 8 秒超时；失败只播一句短说明，且不重复回答（沿用 route v2 的 `state['sent']` 语义）。
* 不动：默认天气机制、密钥存放（`data/aitoy_weather.json`）、每轮 prompt 注入、其它 agent。

## 3. 支持 / 拒绝的句式（中文）

命中（示例，全部有对应用例）：

| 说法 | 解析 |
| --- | --- |
| 广州天气怎么样 / 广州天气 / 广州的天气如何 | 广州 · 当前 |
| 广州今天天气怎么样 / 广州明天天气 / 广州后天气温 | 广州 · 今天 / 明天 / 后天 |
| 广州最近三天会下雨吗 | 广州 · 未来三天 · 带降雨判定 |
| 广州未来5天天气 / 上海未来7天天气怎么样 / 广州最近三天天气 | 广州/上海 · 未来 5 / 7 / 3 天 |
| 最近几天有没有下雨 / 今天会不会下雨 / 咱们这儿天气怎么样 | **本地**（不传城市，走现役默认位置） |

拒绝（一律返回 None，交回普通聊天，不劫持）：

* 假设 / 引述 / 转述：「如果明天下雨怎么办」「他说广州天气很好」「新闻里说广州要下雨」
* 否定：「广州明天不会下雨吧」
* 闲聊：「广州天气真好」「什么天气都行」「你最喜欢什么礼物」
* 别的功能：「把灯调成蓝色」「23乘17等于多少」「今天有什么新闻」
* 英/西语（接口留位）：`Guangzhou weather please` / `¿Qué tiempo hace en Guangzhou?`

天气上下文（TTL 240 秒）内的纠正与追问，**只在天气上下文里生效**：

* 「我问的是广州」/ 直接说「广州」→ 复用前一轮的周期（如仍问三天降雨）
* 「我问的是深圳」→ 如实说这个城市查不到（不沿用广州）
* 「查到了吗」→ 复用上一轮的城市与周期
* 没有天气上下文时说「我问的是广州」「查到了吗」→ **不命中**（不会劫持闲聊）

## 4. 未支持城市的处理

首版城市白名单：**广州 / 江门 / 北京 / 上海**（`AITOY_CITY_WEATHER_CITIES` 可覆盖，逗号/顿号分隔）。
点名白名单外城市（如「深圳天气怎么样」「杭州天气如何」）→ 播一句能力缺口：
「这个城市我还没开通，现在只查得到广州、江门、北京、上海。」——不猜、不编、不去查。

## 5. 播报样例（用真实夹具跑出来的原句）

* 当前（广州）：「广州今天10月14日晴，23~32℃，体感25°。来源：和风天气」
* 今天：「广州今天（10月14日）晴，气温 23~32℃。来源：和风天气」
* 明天：「广州明天（10月15日）多云，气温 23~32℃。来源：和风天气」
* 三天降雨（真实夹具 15/16/17 日都是多云）：「广州未来三天（10月14日到10月16日）没有雨，以多云为主，气温 23~33℃。来源：和风天气」
* 三天降雨（含阵雨/中雨的夹具）：「江门市未来三天（10月14日到10月16日）有雨：10月15日阵雨、10月16日中雨，气温 23~31℃。来源：和风天气」
* 查不到：「这次广州天气没查到，稍后再试吧。」（一句话，不重复回答）

所有播报都受 `MAX_ANSWER_CHARS = 150` 约束（用例 f14 逐条断言）。

## 6. 取数、缓存与失败语义

| 项 | 值 |
| --- | --- |
| 取数函数 | 现役 `plugins_func.functions.get_weather.get_weather(conn, location=…, lang="zh_CN")`（不改它） |
| 缓存 | 模块内 900 s，键 = 城市（None 表示本地） |
| 超时 | 8 s（`asyncio.wait_for`），超时 → `reason="timeout"` |
| 失败分类 | `empty`（空报告）/ `parse`（不是报告）/ `city_mismatch`（要广州拿到别的城市）/ `timeout` / `error` / `unavailable`（镜像里没有该函数） |
| 失败行为 | 只播一句「没查到」，**不**回退给模型继续编，**不**连续重试 |
| 额度 | 一次未命中只 1 次查询（geo lookup + 一次页面抓取，走现役已批准的免费额度）；命中缓存不再出网 |

**离线测试零网络**：selftest 用夹具替换取数函数（`mod._load_get_weather`），不发起任何请求、不调 LLM/ASR/TTS。

## 7. 交付物

```
patches/aitoy_city_weather.py            候选模块（940 行，LF 计数；2026-10-14 修三处 bug + 第二轮 v3 回合语义）
patches/aitoy_city_weather.PREV          第二轮修改前的原文（803 行，sha 0c32a6a4…，用于 round2.diff 与反向对照）
round2.diff                              PREV → 现文件的统一 diff（第二轮全部代码改动）
selftest_city_weather.py                 离线自测（89/89、177 断言；python -B selftest_city_weather.py）
integration_starttochat_city_weather.py  按现役 startToChat 真实顺序驱动的集成测试（16/16、205 断言；EXIT=0）
FIXES_20261014.md                        2026-10-14 三处修复：修前/修后对照 + file:line + 测试输出原文
ROUND2_FIXES_20261014.md                 第二轮（v3 回合语义 / 返回值语义）：问题→旧代码→新代码→为何这样改→验证方式
fixtures/report_guangzhou_real.txt       真实抓取的广州报告（346 字符，live）
fixtures/report_jiangmen_synthetic.txt   合成夹具（含阵雨/中雨，**标注为合成**，用于本地路径与降雨判定）
fixtures/report_city_lookup_failure.txt  真实失败返回（不是报告 → 必须判 parse 失败）
get_weather.py.CURRENT                   现役 get_weather 源码副本（231 行，只读参照）
weather_hook.txt                         v10 凭证注入钩子原文（sitecustomize.py:514-605）
probe_weather_guangzhou*.py             两次现场探针（v1 未装注入 → 假凭据；v2 显式安装 → 真实报告）
evidence/live-guangzhou-call-v2-20261014.txt   广州 1 次真实调用证据
evidence/integration-turn-20261014.txt   集成测试原样输出（16/16、205 断言、EXIT=0）
evidence/integration-turn-20261014-pre-fix-control.txt  同一套集成用例跑在 PREV 上的原样输出（3/14、EXIT=1，反向对照）
evidence/selftest-output-round2-20261014.txt   v3 之后 selftest 原样输出（89/89、177 断言、EXIT=0）
evidence/db-scan-jiangmen-20261014.txt   全库扫描「江门」= 0 的证据
_pull_*.sh / _find_weather_call.sh       只读取证脚本
SHA256SUMS.txt                           全部文件 sha256
```

## 8. 部署步骤（**待批准后执行；本包本身不做任何部署**）

1. 备份：`/opt/xiaozhi/patches/receiveAudioHandle.py` 与 `docker-compose.cloud.yml`。
2. 落文件：`/opt/xiaozhi/patches/aitoy_city_weather.py`（644 root，LF，sha 见 SHA256SUMS.txt）。
3. compose 增加**一行** `:ro` 挂载（与现有 route/tools 同风格）：
   `- /opt/xiaozhi/patches/aitoy_city_weather.py:/opt/xiaozhi-esp32-server/patches/aitoy_city_weather.py:ro`
4. hook 插入 3 行（在 `route_lighting_command` / `_aitoy_local_route` 之后、`handle_user_intent` 之前）：
   ```python
   try:
       from patches.aitoy_city_weather import route_city_weather as _aitoy_city_weather_route
   except Exception:
       async def _aitoy_city_weather_route(conn, text):
           return False
   ...
   if await _aitoy_city_weather_route(conn, actual_text):
       return
   ```
5. 只重建 voice：`docker compose up -d --force-recreate --no-deps xiaozhi-esp32-server`；
   `docker compose config -q` 先过。**默认关闭**：不加环境变量即完全不生效。
6. 启用：`AITOY_CITY_WEATHER=1` + `AITOY_CITY_WEATHER_AGENT=ag_rabbit_r26_zh`
   （可选 `AITOY_CITY_WEATHER_CITIES=广州,江门,北京,上海`）。启用前只读核对 `ai_device.agent_id == ag_rabbit_r26_zh`。
7. 验收：真机说「广州天气怎么样」「广州最近三天会下雨吗」「最近几天有没有下雨」「我问的是广州」；
   核对容器日志出现 `[aitoy city-weather]` 行、且**没有**「江门编广州」。

## 9. 回滚

* 立即失效：删掉（或置 0）`AITOY_CITY_WEATHER` 环境变量 → 只重建 voice，模块仍在但完全不介入。
* 完全回退：恢复备份的 hook + compose（删掉那一行挂载），文件可留着（不 import 即无副作用）。
* 本候选没有写数据库、没有改 caps/302/绑定/Intent/固件。

## 10. 已知边界（诚实清单）

1. 只支持 4 个已验证城市；其它城市如实说查不到。
2. 只吃报告里的「当前 + 未来 7 天」；要 8 天以后 → 说明查不到（不编）。
3. 依赖现役 get_weather 抓和风天气 HTML；**上游页面改版会让解析失败**（判 `parse` → 播「没查到」，
   不会拿旧数据冒充新数据）。
4. ASR 误识别不猜测：如「玉米是多少英寸」这类不会被硬改成别的意思（本条属本地工具侧，见其包）。
5. 英/西语接口留位（返回 None）；中文实测通过后再谈。
6. 本候选只在**命中**时接管；未命中的天气闲聊仍然走模型（模型仍可能只用手里的默认城市数据）。
7. 单板 + agent 白名单 fail-closed；无 agent 声明时不命中。
---

## 11. 2026-10-14 修复（三处 bug，全部离线闭环）

三处都不是猜测：前两处由「await 期间用户已经换话题」「缓存跨午夜」这类真实时序触发，
第三处由白名单城市名互为子串触发（如城市名是另一个的前缀）。修完自测 **87/87（163 断言，EXIT=0）**，
新增 18 条确定性用例（H 组 5 条 / M 组 7 条 / K 组 6 条），原 69 条全部继续通过。
（第二轮 v3 之后为 **89/89、177 断言、EXIT=0**：H 组新增 h06/h07，且 g05/h01/h02/h03/h05 已按新契约改为「命中即 True + 零副作用」，见第 12 节。）
逐条对照见 `FIXES_20261014.md`。

### 11.1 修 1：回合有效性（await 之后旧结果必须作废）

> **本节已被第二轮 v3 取代（2026-10-14，见第 12 节与 `ROUND2_FIXES_20261014.md`）**：
> 下面这套「模块级世代号 `_TT` + 失效即 `return False`」经 Codex 短审判定**不成立**——
> 模块自己的计数器与主链无关（共享世代 `conn._aitoy_lighting_generation` 才是真判据），
> 且失效返回 `False` 会让调用方 `if await route(...): return` 落空，把旧问题交给
> `handle_user_intent` / `send_stt_message` / `conn.chat` **再答一遍**。
> 现行实现是「共享世代快照 + 命中即认领（True）」，代码里已无 `_turn_begin` / `_turn_valid` / `_TT`。
> 本节与 `FIXES_20261014.md` 一并保留为历史记录。

* **修前**：`route_city_weather` 在 `await fetch_weather(...)` 之前不记任何回合标识；回来之后**无条件**
  `conn.client_abort = False`，然后生成新 `sentence_id`、发声、写天气上下文。
  后果：用户在网络查询的 1~8 秒里插话打断、或已经进入新回合，旧查询结果照样被播出来，
  还把用户刚设的 `client_abort` 打断标志吞掉、把 `sentence_id` 换成自己的 → 旧结果当成新一轮的回答。
* **修法**（沿用现役兄弟模块的世代范式，只用模块级单槽 + `conn` 快照，不新增全局副作用）：
  * `_turn_begin(conn)`（`patches/aitoy_city_weather.py:716-727`）：**网络查询之前**记录
    `(世代号, conn.sentence_id 快照)`；同一 `conn` 连续请求则世代自增。
  * `_turn_valid(conn, turn)`（`:730-740`）：`await` 返回后复核四件事——世代未变、
    `conn.sentence_id` 仍是快照值（用户已进入新回合就会变）、`client_abort` 为假、`close_after_chat` 为假。
  * `route_city_weather`（`:743-803`）：`turn = _turn_begin(conn)`（`:767`，在 `fetch_weather` 之前）→
    `await`（`:773`）→ 失效即 `return False`（`:776-780`，**不发声、不改 sentence_id、不写 dialogue、不进 TTS 队列、不置 ctx**）→
    命中后、任何 `await` 之前**先把上一轮遗留的 `client_abort` 归一化**（`:828` `_normalize_stale_abort`，`:838` 清标志），发声窗口再取一次回合快照复核（`:917`）→ 才开新 `sentence_id` 发送。
  * 附带修掉一处静默缺陷：模块原先用了**未定义的 `TAG`**，日志分支一执行就 `NameError`，被外层 `except` 吞掉
    （表现为「日志里看不到天气行」）。现定义 `TAG`（`:674`）+ `_log()`（`:677-682`，`logger` 无 `bind` 也能用）。
* **依据**：守的是用户明确要求的三条不变量——「不得覆盖 sentence_id / 不得让旧结果回答一次 / 不得发声」，
  以及「打断标志只能由本回合的有效回复清零」。

### 11.2 修 2：跨午夜缓存必须按查询当日重选日期

* **修前**：缓存只判 900 秒 TTL，不看日历日；命中后直接返回抓取当时的解析结果，
  且缓存里**只存解析结构、不存原文**，无法重算日期。后果：
  * 前一天 23:5x 抓的 7 天预报，第二天 00:0x 命中 → 「未来 N 天」的 `days[:n]` 从**昨天**开始，播报含昨天的天；
  * `period in (today/tomorrow/day2)` 找不到目标日期时会**按位置兜底** `days[offset]` → 把昨天/错的一天当「今天」播；
  * 当前天气分支把抓取时写的「今晚晴。明天…」当作今天的实况说出去。
* **修法**：
  * 缓存条目改为 `(fetched_at, parsed, report)`，**保留原始报告文本**（`:473-474` 写入、`:461-470` 读出）；
    命中后一律用**查询当日** `now_ts` 重新 `_parse_report(report, now_ts)` 重算日期（`:511-529`）。
  * `_days_on_or_after(days, today_iso)`（`:477-489`）丢掉 `date < 查询当日` 的预报日（没有月日标签的保守保留）。
  * 跨日命中（`_same_day`，`:456-458`）不再采信抓取时的实况摘要：`abstract=None`、`basic={}`（`:522-525`），
    只留可核验的当日预报。
  * 报告里的预报日**全部**过期时该缓存当天什么都答不了 → 丢缓存重新取数（`:518-520`）；
    旧报告按今天解析不出东西也重取（`:528-529`）。
  * 播报侧 `format_weather_answer`：日期口径以 `result["query_day"]`（查询当日）为准（`:601-603`），
    `days` 分支先过滤再 `days[:n]`（`:612-613`），**删除**原来的位置兜底（`:648-652` 只老实说「那天的查不到」），
    当前天气分支的「今天」按 `today_iso` 找而不是取 `days[0]`（`:659`）。
* **依据**：缓存只是「同一份报告不用重复出网」，**日期口径永远属于查询那一刻**；跨日之后旧摘要不再是事实，
  宁可少说一句，也不能把昨天说成今天。

### 11.3 修 3：城市名显式归一，禁止双向子串

* **修前**：`_city_matches` 是 `a == b or a in b or b in a`（`:223-239` 旧实现）。
  双向子串会把「广州」与「广州塔」「广州东」当同一个城市，也会让任何前缀关系的名字互相命中；
  同时 `_find_city` 用 `text.find(name)` 无边界检查，`「广州塔天气怎么样」` 会先被当成「广州」。
* **修法**：
  * `_fold()`（`:186-199`）：全角 ASCII→半角、全角空格→空格、去所有空白、`lower()`。
  * `_city_forms()`（`:202-214`）：`_ADMIN_SUFFIXES`（`:171`）/`_ADMIN_RE`（`:172`）逐级剥行政区后缀，
    返回含原形的形式集合；`_city_core()`（`:217-220`）取最深核（`广州市→广州`，`北京市朝阳区→北京`）。
  * `_city_matches()`（`:223-239`）：两边形式集合**逐个整体相等**才算命中；
    唯一额外放行是「报告名 = 请求城市 + 纯行政区后缀串」（`:236-238`，地级市拿回自己的区/县），
    双向子串彻底删掉。
  * `_find_known_city()`（`:242-254`）：最长优先 + **城市名之后必须是合法边界**（`:175-179` 的 `_CITY_BOUNDARY_RE`，
    含时间/天气/问法词与标点），否则跳过 → 「广州塔」「广州东」不再命中「广州」，
    而是落到 `_find_unknown_place()`（`:257-264`，`:180-183` 的 `_UNSUPPORTED_LEAD_RE`）走既有「查不到」路径。
  * `_find_city()`（`:267-276`）组合两者；缓存键用城市核 `_city_key`（`:447-449`）仍**含城市**，不串城市。
* **依据**：城市是**枚举白名单**（广州/江门/北京/上海），枚举匹配就该是「归一后相等」，
  子串匹配在这个场景里只会制造错误城市；识别不出就按既有「查不到」路径，不猜、不编。

### 11.4 未覆盖 / 待真机（诚实清单）

1. 修 1 的「回合」判据取的是**现役模块里真实存在的字段**（`sentence_id` / `client_abort` / `close_after_chat`）
   加模块级世代号；离线自测用替身连接模拟。真机上「用户打断时这几个字段是否在同一 await 窗口内变化」
   必须先看一次容器日志（`[aitoy city-weather] turn invalidated during fetch`）才算验过。
   （第二轮 v3 已把主判据换成**共享世代** `conn._aitoy_lighting_generation`（主链每次输入无条件 +1），
   并新增 `integration_starttochat_city_weather.py` 按现役 startToChat 的真实调用顺序验证；
   日志字段改为 `discarded=<superseded|aborted|closed|send_failed|exception|null>` + `sent=`，见第 12 节。
   真机那一次日志核对**仍然待办**，本包不能声称已验。）
2. 跨午夜只有在**恰好跨过本地午夜**且 900 秒缓存仍命中时才生效；离线用注入时钟（`_NOW`）确定性地复现，
   真机无法在验收现场等到午夜，需靠日志里的 `query_day` / `same_day` 字段核对。
3. 城市边界词表（`_CITY_BOUNDARY_RE`）是「已知安全词头」的**白名单**：方言或新说法（如「广州这边儿」）
   若不在表里，会被判成未支持地名 → 走「查不到」。这是**故意选择的方向**（宁可少答，不可答错城市）；
   发现真实说法后往表里加词即可，属纯数据改动。
4. 本包只改候选模块与文档，**没有**部署、没有重启 voice、没有动数据库与环境变量；
   真机结论（串口/日志/播报实测）本包一概**不能**声称。

---

## 12. 回合语义 v3 与返回值语义（2026-10-14 第二轮，Codex 短审必修）

第 11.1 节那版「模块级世代号」已被本轮取代。**为什么必须改**：调用方是
`if await route_city_weather(conn, actual_text): return`，
而模块自己的计数器（`_TT`）与主链无关 —— 主链每次输入只会调用
`invalidate_lighting_reply(conn)`（`patches/aitoy_lighting.py:287-289`，把
`conn._aitoy_lighting_generation` 无条件 +1），`conn.sentence_id` 只在真正开新回复时轮换。
所以旧版既**看不见**新回合，失效时又 `return False` → 调用方不 return →
`handle_user_intent` / `send_stt_message` / `conn.chat` 会接着把**旧问题**再答一遍。

### 12.1 判据：共享世代快照 + 每个 await 之后复核

* 回合快照 `_turn_begin(conn)`（在**任何长 await 之前**拍）：`gen`（读共享属性
  `conn._aitoy_lighting_generation`）、`sentence_id`、`client_abort`、`close_after_chat`、`stop_event`。
* 复核 `_turn_check(conn, turn)` 返回 `'ok' | 'superseded' | 'aborted' | 'closed'`，判定顺序：
  1. `close_after_chat` 或 `stop_event.is_set()` → `closed`（连接已收尾）；
  2. `gen` 变了（快照有、现在也有，且不相等）→ `superseded`；`sentence_id` 变了 → `superseded`；
  3. **归一化之后 `abort` 由假变真** → `aborted`（等待期间的新打断）；
     起点就已经是 `abort=True` 的，视为**上一轮的遗留**，不算本回合失效，
     由 `_normalize_stale_abort`（`:828`，清标志在 `:838`）在**命中后、任何 `await` 之前**
     原地归一化（否则用户被打断过一次之后，天气就永远答不出来）；
  4. 都不满足 → `ok`。
* 复核点（都在 await 之后 / 真正发声之前）：取数 `await` 返回后一次、
  发声窗口回合快照（`:917`）一次（v3.1 取代 v3.0 的「清 `client_abort` 之后再复核」），
  以及 `_send_answer` 里 `await send_stt_message(...)` 返回后一次
  （这次不过，就**不写 dialogue、不进 TTS 队列、不 store_tts_text**，外面对外仍然算「已认领」）。
* 本模块**不再有**自己的「当前回合」计数器：只读共享的 `conn._aitoy_lighting_generation`。
  该属性不存在时退化为 `sentence_id + abort + close` 判定，日志标 `gen=absent`，不报错。

### 12.2 返回值语义（本轮最关键的一条）

| 情况 | 返回值 |
| --- | --- |
| 开关关 / 非目标 MAC / 未授权 agent / 语言不支持 / 句式未命中 | `False`（彻底交回主链） |
| **只要句式解析命中** | **一律 `True`** —— 正常播报 / 失败播报 / 被新回合淘汰 / abort / 连接关闭 / 发送失败 / 异常 |

理由：命中就代表「这句话是问天气的，本模块认领了」。返回 `False` 会让调用方继续走
`handle_user_intent` → `send_stt_message` → `conn.chat`，等于让模型拿旧上下文再答一次（Codex 实证）。
所以失效回合的正确表达是**「主链停住 + 本模块零副作用」**，而不是 `route(...) is False`；
旧测试里 4 条 `got is False` 的断言正是错的，已全部翻转为 `is True` 并保留零副作用断言。

### 12.3 日志字段（便于线上对账）

* 成功：`[aitoy weather] city=… … sent=True discarded=null gen=<快照世代>`
* 各类失效：`[aitoy weather] discarded=<superseded|aborted|closed|send_failed|exception> (city=…) sent=False stt=<是否已发过 STT> gen=<世代|absent>`

`gen=absent` 表示连接上没有共享世代属性（退化路径），不是错误。
清 `client_abort` 只在**命中后、任何 `await` 之前**（`_normalize_stale_abort`，`:828-838`，与主链
`receiveAudioHandle.py:162` 同款；v3.1 已删除「发声前清 abort」）；等待期间绝不清用户的打断标志。

### 12.4 验证（全部离线：零网络 / 零 LLM / 零 TTS）

* `selftest_city_weather.py`：**89/89、177 断言、EXIT=0**。H 组按新契约重写/新增：
  g05/h01/h02/h03 改为「失效也返回 True 且零副作用」，h05 断言快照在取数**之前**拍下，
  **h06**（共享世代 +1、`sentence_id` 故意不变 → 仍必须判失效）、
  **h07**（连接上没有共享世代属性 → 退化为 sentence_id/abort/close，正常回合照样播报）。
* `integration_starttochat_city_weather.py`：**16/16、205 断言、EXIT=0**，按现役 `startToChat`
  的真实顺序驱动（invalidate → abort 处理 → 灯控 → 本地路由 → 本包 route → intent →
  `send_stt_message` → `client_abort=False` → `conn.chat`），覆盖 a–j 共 14 条：
  慢查询期间新输入、同类并发两条、天气→新闻、新闻→天气、转普通聊天（LLM 恰好 1 次）、
  同世代 abort、上一轮遗留 abort、`close_after_chat`、`stop_event`、请求前就已收尾、
  STT 的 await 期间换回合、有效请求正常播报、失效回合不写天气上下文、新闻回合不落任何状态。
  每个失效用例都**正面断言** `handle_user_intent` / 主链 STT / `conn.chat` 调用数 = 0，且本模块零副作用。
* **反向对照**：把同一套集成用例指到 `patches/aitoy_city_weather.PREV`（设
  `AITOY_WEATHER_MOD=<包目录>/patches/aitoy_city_weather.PREV`）→ **3/14、EXIT=1**，
  失败项正是「失效后主链仍在回答 / 已经发声」的现场。原样输出见
  `evidence/integration-turn-20261014.txt`、`evidence/integration-turn-20261014-pre-fix-control.txt`
  与 `evidence/selftest-output-round2-20261014.txt`。

### 12.5 已知遗留（诚实清单）

1. 一旦进入发声窗口（`:917` 回合快照）之后，用户恰好在 `send_stt_message`
   的 await 期间插话：本模块**不再往下写**（不写 dialogue、不进 TTS 队列、不 store、
   不写天气上下文），但已经开出去的 `sentence_id`不会退回（与 v2 相同，主链语义不变）。
2. `stop_event`／`close_after_chat` 只在连接上存在该属性时才参与判定；不存在按「没有该信号」处理。
3. 天气上下文（TTL 240 s）只在**真正播出去之后**才写；失效回合不写（ctx 是短期纠错用的）。
4. 真机仍需一次日志核对（`discarded=` / `sent=` / `gen=`），本包不能声称已验。


### 12.6 v3.1 追加：起点遗留 abort 的受控归一化（2026-10-14）

**为什么还要改（Codex 短审必修② + 用户追加边界）**：只比较「快照时 abort / 复核时 abort」在
**起点就已经是 True**（上一轮打断的遗留）时分不出「这一次等待期间又被插话」——两次都是 True。
天气原先的做法是「确认 ok 之后、发声之前清 abort」，既把清理放在 await **之后**（等待期间的新打断被吞掉），
也仍然拿不到「本次是否又被打断」的判据。

**为什么不用递增打断标记**：现役核心 `core/handle/abortHandle.py:12-19` 的 `handleAbortMessage` 只做四件事——
`conn.close_after_chat = False`、`conn.client_abort = True`、`conn.clear_queues()`、
发一条 `{"type":"tts","state":"stop"}` 并 `conn.clearSpeakStatus()`；`core/connection.py` 里 `client_abort`
只有 `:117` 初始化与 `:1166`/`:1234` 两处布尔读取，**没有递增计数**。改核心不在本包授权范围
（且会牵动所有路由），因此选择「命中后、任何 await 之前原地归一化」。

**做法（全部在 `patches/aitoy_city_weather.py`）**：

| 位置 | 行为 |
| --- | --- |
| `_normalize_stale_abort(conn, turn)` `:828` | 命中后立刻调用；`:838` 把 `conn.client_abort` 置回 `False`、把 `turn["abort"]` 归一化为 `False`，返回新快照 |
| 调用点 `:884-887` | `turn = _turn_begin(conn)` → `turn = _normalize_stale_abort(conn, turn)`，在 `await fetch_weather(...)` `:893` **之前** |
| `:904-910` | 注释明确「这里不再清 abort」：此刻清掉等于吞掉用户刚发来的新打断；只做复核 |
| `:917-921` | 发声窗口换新 `sentence_id` 后 `send_turn = _turn_begin(conn)`；若 `send_turn["abort"]` 已为真（正是「起点 True → 等待期间再次 abort」的现场）→ `discarded=TURN_ABORTED` + `_log_discarded` + **`return True`**，不进发送窗口 |

**复核点最终形态（4 处，都在 await 之后 / 真正发声之前）**：取数之后 `:896`、发声窗口前 `:906`、
`_send_answer` 内 `await send_stt_message` 之前 `:738` 与之后。v3.0 文档里的「清 `client_abort` 之后复核」**已不存在**，本节取代之。

**新增/改写用例（`integration_starttochat_city_weather.py`，16 条 / 205 断言 / EXIT=0）**：

| 用例 | 场景 | 期望 |
| --- | --- | --- |
| `a` `:398` | 慢抓取期间换新输入 | 丢弃、`True`、后继路由/intent/LLM = 0 |
| `b` `:423` | 同类并发两条天气 | 后者顶掉前者，只播报一条 |
| `c`/`d` `:454`/`:471` | 天气→新闻、新闻→天气 | 旧回合丢弃、新回合正常 |
| `e` `:490` | 普通聊天 | 天气不认领、回落 LLM 一次 |
| `f1` `:510` | 抓取途中同世代 abort | 丢弃；STT 0 / TTS 0 / 历史 0 |
| `f2` `:528` | **起点就是遗留 abort**（v3.1 改写） | 不算失效：命中后、任何 await 之前已归一化，正常播报 |
| `f3` `:546` | **起点遗留 abort → 抓取途中再次 abort**（v3.1 新增） | 丢弃；`client_abort` 保持 True 不清 |
| `f4` `:571` | **起点遗留 abort → STT await 期间再次 abort**（v3.1 新增） | 已发出的 STT 不回收；不写 dialogue / 不进 TTS 队列 / 不 `store_tts_text` |
| `g1`/`g2`/`g3` `:598`/`:614`/`:630` | `close_after_chat` 途中、`stop_event`、请求前就收尾 | 分别 `closed`/`closed`/不认领 |
| `h` `:646` | STT await 期间换新回合 | 旧 TTS = 0，主链不重复回答 |
| `i` `:671` | 有效请求 | 三条 TTS DTO 正常发出 |
| `j1`/`j2` `:704`/`:717` | 丢弃回合不写天气上下文 / 新闻回合不留痕 | 无副作用 |

**反向对照**（同一套用例喂 PREV 旧模块）：`cases=16 pass=3 fail=13 asserts=79 EXIT=1`；失败项正是「失效后主链仍在回答 / 已经发声」的现场。

**行号与计数口径**：v3.1 新增函数与注释后模块行号整体下移，本文 §12 上文的 `:778-791`/`:794-814`/`:852`/
`:868`/`:879`/`:889`/`:902`/`:874` 等属 **v3.0 行号**，对应 v3.1 为 `_turn_begin` `:787`、`_turn_check` `:804`、
`state["hit"]=True` `:881`、发声窗口 `:917`；不确定处按符号名检索。计数以本节为准：`selftest_city_weather.py` **89/89、177 断言**、
`integration_starttochat_city_weather.py` **16/16、205 断言**（取代全文中的 14/14、179 断言）。

---

## 13. 2026-10-14 第三轮修复③：雨问的单日口径与裸雨问可达（候选，**未部署**）

对照用户 m00840 §2：明确日期 / 明确多日窗口优先，只有**没指定日期的泛问下雨**才默认 3 天；rain 播报分支也按已选单日回答（不只改 parse）。
详细取证、代码块与未覆盖清单见 `ROUND3_FIXES_20261014.md`；真实 diff 见 `round3.diff`（10890 B，7 hunk，+40/−16，
sha `25fbfd0a…`，可逐字节反向套用）。

### 13.1 行为变更（同一批 18 句 parse 前后对照，证据 `evidence/parse-before-after-round3-20261014.txt`）

| 句子 | 修前 | 修后 |
| --- | --- | --- |
| 广州明天会下雨吗？（板侧真句） | `period=days days=3` → 「未来三天」 | `period=tomorrow days=None` → 明天单日、无雨明说「没有雨」 |
| 广州明日会下雨吗 | 未知地名「广州明日」→ 城市表 | `city=广州 period=tomorrow` |
| 广州后日会下雨吗 | 未知地名「广州后日」→ 城市表 | `city=广州 period=day2` |
| 今日会下雨吗 | 未知地名「今日」→ 城市表 | `period=today` |
| 明天会下雨吗 | `days/3` | `tomorrow` |
| 会下雨吗 / 会不会下雨 / 下不下雨 | 未知地名「会下雨吗」「会不」「下不」→ 城市表 | `days/3`（本地三天雨情） |
| 下雨吗 / 外面下雨了吗 / 下雪吗 | 整句不接（落 LLM） | `days/3` |
| **下雨天听什么歌 / 如果下雨我就不去了** | None | **None（不抢，未放宽匹配）** |
| 深圳明天会下雨吗 / 广州塔天气怎么样 | unknown=深圳 / 广州塔 | 不变 |
| 几度 | unknown=几度 | 不变（本轮刻意不动） |

### 13.2 改动点（现行行号；修前 = `patches/aitoy_city_weather.py.PREV-R4` `13fae9c1…`）

- **③-a** `_period()` :322-344 —— 几天 / N 天窗口 → 后天|后日 → 明天|明日 → 今天|今日 → **再** `_RAIN_RE` 默认三天 → current。
  修前是「一见雨词就 return days,3,True」（`.PREV-R4` :316-317）排在单日判断之前。
- **③-b** 别名补齐：`_STOP_TOKENS` :182、`_PERIOD_FRAG` :187、`_CITY_BOUNDARY_RE` :210、`_UNSUPPORTED_LEAD_RE` :215、
  parse 步骤 3 守卫 :406 各加 今日|明日|后日（缺一处就会像「广州昨日」那样回城市表）。
- **③-c** `format_weather_answer()` :703-707 —— 单日分支 `no_rain = "，没有雨" if (req.get("rain") and not _is_rainy(day)) else ""`，
  格式 `"%s%s（%s）%s%s，气温 %d~%d℃（来源：%s）"`：有雨写在天气词里，没雨明说，不回退三天窗口。
- **③-d** 裸雨问可达（新增）—— `_BARE_RAIN_RE` :175-181（整句锚定）+ 步骤 3 放行 :406-408 +
  `_find_unknown_place()` 两处排除 :299-300 / :304-305。**这一组可整块独立回退**，回退后该类句子落回 LLM / 城市表。

不改：`_RAIN_RE` :164、`_WEATHER_RE` :163、`_REFUSE_RE` :170-173（否定/引述/假设）、`fetch_weather()`、`_is_rainy()` :621、
`MAX_ANSWER_CHARS=150`、开关与 fail-closed 白名单、回合语义 v3/v3.1（**命中即 True**、失效回合零副作用）。

### 13.3 验收

```powershell
python selftest_city_weather.py                  # cases=105 pass=105 fail=0 asserts=208   EXIT=0
python integration_starttochat_city_weather.py   # cases=18  pass=18  fail=0 asserts=224   EXIT=0
$env:AITOY_WEATHER_MOD='patches/aitoy_city_weather.py.PREV-R4'
python integration_starttochat_city_weather.py   # cases=18  pass=16  fail=2 asserts=210   EXIT=1（仅 k、l）
```

反向对照失败的两条正是新增端到端用例（`k_board_rain_sentence_single_day`：修前答「未来三天…」；
`l_local_bare_rain_three_days`：修前根本没进取数），证明用例真在测本次修复。输出见
`evidence/selftest-output-round3-20261014.txt`、`evidence/integration-round3-20261014.txt`、
`evidence/integration-round3-reverse-20261014.txt`。

### 13.4 计数口径（取代 §12.5 与全文旧数）

`selftest_city_weather.py` **105/105、208 断言**；`integration_starttochat_city_weather.py` **18/18、224 断言**
（§12 里的 89/177、16/205 与更早的 14/14、179 断言均只代表第三轮修复之前的版本）。

### 13.5 部署与回退（本次未执行）

本轮只交候选与 diff，**未部署**、不与音乐包捆绑。放行后按 §8 流程走（备份含 `.before` → 落
`/opt/xiaozhi/patches/aitoy_city_weather.py` → `config -q` → 只重建 voice → 容器内真模块 parse 探针 → 健康/SHA/参数核对）；
回退 = `③-d` 整块回退，或整包用备份 `13fae9c1…` 覆盖后重建 voice。

---

## 14. 2026-10-15 第五轮：天气语义四条（历史时态 / 同 session 城市沿用 / 指代缺上下文 / 会话与上下文 TTL）—— 候选，**未部署**

本轮只补**语义**，不扩接口：没有新增环境变量、没有新增参数、`route_city_weather(conn, text)` 的签名与「命中即 True」的返回值语义（§12.2）**完全不变**；
四条语义全部落在 `patches/aitoy_city_weather.py` 一个文件里。改前真实字节 = `patches/aitoy_city_weather.py.PREV-R5`（48694 B / 964 行 / `d29a05b5e6ff650b…`），
改后 = `patches/aitoy_city_weather.py`（54648 B / 1044 行 / `8ac93f44cea42db4…`）；最小 diff `round5_weather_semantics.diff`（12682 B / 178 行，6 hunk，+82/−2，UTF-8 无 BOM、LF，可双向逐字节套用）。
详细取证与未覆盖清单见 `ROUND5_WEATHER_SEMANTICS_20261015.md`。

### 14.1 四条语义与修前现场（PREV-R5 实测，时钟固定 2026-10-14 10:00）

| 语义 | 修前（PREV-R5） | 修后（本候选） |
| --- | --- | --- |
| ① 历史时态 | 「广州昨天天气怎么样」→ `city=None period=current unsupported=True`，未知地名 `广州昨天`；「前天广州天气如何」→ `city=广州 period=current`（**拿今天冒充前天**）；「昨天广州下雨了吗」→ `city=广州 period=days days=3 rain=True`（**拿未来三天当历史**） | `period=historical` / `historical=True`，**一次 `get_weather` 都不发**；带城市名→「广州的历史天气暂未开通，只能查今天和往后几天的。」不带→「历史天气暂未开通，只能查今天和往后几天的。」 |
| ② 同 session 城市沿用 | 「那明天呢」→ `None`（落 LLM）；「那明天会下雨吗」→ `unknown_city=那明天`（回城市表） | 上下文（TTL 240 s）里有城市时沿用该城市，「那明天呢 / 那明天会下雨吗」→ `city=<上文城市> period=tomorrow followup=True` |
| ③ 指代缺上下文 | 「那里/那儿/那边 + 天气/雨」→ 城市表话术（`unknown_city=那里/那儿/那边`） | 问清「你是想问哪个城市的天气？」（`pronoun_no_context`），不当城市名、不沿用过期城市；「广州那边」仍答广州 |
| ④ 无上下文的雨天追问 | 同②（`那明天会下雨吗` → 城市表） | 没有上下文时按**本地明天 + 雨**处理（`city=None period=tomorrow rain=True followup=True`）；「那明天呢」这种没有天气词的仍不接 |

触发词与落点（现行行号）：`_PAST_DAY_PAT` :187（大前天/前天/前日/前晚/昨天下半夜/昨天早晚/昨晚/昨日/昨天/昨儿/上个星期X/上周/上个月；**裸「上」不匹配**，上海、上午不受影响）、
`_HISTORY_MARKER_RE` :191、`_HISTORY_FUTURE_BLOCK_RE` :193（明天/明日/后天/后日/未来/接下来/后面/之后/这几天——同句还有未来词时按未来口径走，不判历史）、`_HISTORY_ASK_RE` :195、
`_FOLLOWUP_DAY_RE` :202、`_PRONOUN_RE` :208、`_PRONOUN_ANSWER` :209；parse 历史分支 :438-444、无上下文追问 :448-454、代词分支 :458-463、上下文沿用 :422-427。

**裸「昨天」「前天」「上周」仍然不接**（`_HISTORY_ASK_RE` :195 要求句子里有问句/天气/雨雪信号，纯时间词不命中）——与第三轮「几度」同一取舍：宁可少答，不可答错。
三条新分支都排在 §12 的拒绝规则（否定 / 引述 / 假设 / 转述，:430-433）**之后**：「如果明天下雨怎么办」「广州明天不会下雨吧」「听说昨天广州下暴雨」照旧 `None` 交回主链（用例 h10）。

### 14.2 会话隔离与上下文 TTL（不跨用户 / 不跨 session）

* 城市上下文只写在**连接对象**上（`_CTX_ATTR`，`_get_ctx` :496 / `_set_ctx` :500），且只在**真正播出去之后**才写（`route_city_weather` :1032）；
* TTL 240 s（`CTX_TTL` :82）到期即不沿用；另一个连接（另一个用户 / 另一个 session）读不到同一份上下文；
* 历史回合**不把 historical 口径落进上下文**（`_set_ctx` :503-504 归一化回 `current`），免得后续追问继承一个查不到的口径（「查到了吗」仍可用）；
* 对应用例：f07（TTL 到期不沿用）、f08（两连接互不可见）、f10（历史回合之后的追问仍沿用城市且口径为 current）。

### 14.3 边界（两件事**分开**写，不要合并成一句）

1. **本轮的四城限制（现状，未变）**：城市表仍只认 `AITOY_CITY_WEATHER_CITIES` 缺省的 广州/江门/北京/上海；白名单以外的城市名照旧回「我现在只查得到…这几个城市的天气」。本轮**没有**放宽城市表，也没有新增城市。
2. **更广城市支持（另立议题，本轮不做也不承诺）**：扩城市需要重新设计城市词表 / 数据源口径 / 「未支持城市」话术，并要真机验证——那是**另一件事**，本轮只补语义。

### 14.4 验收（全部离线：零网络 / 零 LLM / 零 TTS；逐条顺序执行）

```powershell
$env:PYTHONIOENCODING='utf-8'
python test_weather_semantics_round5.py             # cases=32 pass=32 fail=0 asserts=109  EXIT=0
python selftest_city_weather.py                     # cases=105 pass=105 fail=0 asserts=208 EXIT=0
python integration_starttochat_city_weather.py      # cases=18 pass=18 fail=0 asserts=224  EXIT=0
# 反向对照：同一批用例指向 PREV-R5
python _r5_prev_run.py selftest_city_weather.py patches/aitoy_city_weather.py.PREV-R5   # 105/105 EXIT=0
$env:AITOY_WEATHER_MOD='patches/aitoy_city_weather.py.PREV-R5'
python integration_starttochat_city_weather.py      # cases=18 pass=18 fail=0 asserts=224 EXIT=0
python test_weather_semantics_round5.py             # cases=32 pass=11 fail=21 asserts=74 EXIT=1（预期失败）
```

新增用例在 PREV-R5 上失败 21 条、在新候选上全绿；既有的两套用例在**新旧两侧都是全绿**——这就是「没有旧断言与本次语义冲突」的证据。
原样输出：`evidence/round5-test-new-20261015.txt`、`evidence/selftest-round5-20261015.txt`、`evidence/integration-round5-20261015.txt`、
`evidence/reverse-control-round5-20261015.txt`、`evidence/diff-apply-round5-20261015.txt`。

### 14.5 计数口径（取代 §13.4 与全文旧数）

`test_weather_semantics_round5.py` **32/32、109 断言**（新增）；`selftest_city_weather.py` **105/105、208 断言**；
`integration_starttochat_city_weather.py` **18/18、224 断言**。§13.4 的同一组数字仍然成立，§12 与更早的计数只代表各自轮次。

### 14.6 未覆盖 / 未验收（诚实清单）

1. 真机（板子串口 / 容器日志）**一次都没跑**：本包未部署、未重启 voice、未动数据库与环境变量，「历史天气暂未开通」的实际播报与 TTS 时长需部署后核对。
2. 「上周五广州天气」这类「上星期词 + 天气词」会答历史未支持；「广州上周的天气」同样。是否要给「上周」这类更远的说法另配城市表/话术，留待真机语料。
3. 指代只覆盖 那里/那儿/那边/哪里/哪儿/哪边；方言说法（如「那块儿」）仍回城市表，属词表数据问题，不是本轮语义范围。
4. 上下文沿用只在**同一连接**内成立；用户换设备 / 重连后需要重新点名城市（与 §12 的 ctx 语义一致）。
