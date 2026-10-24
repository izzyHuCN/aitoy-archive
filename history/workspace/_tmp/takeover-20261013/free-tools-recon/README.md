# 免费能力扩展 —— ECS 只读连通性侦察（2026-10-13 22:0x）

> 执行方：Harness（云端线我方）｜方式：**只读**，从广州 ECS 用普通免费 HTTP GET 探测，12 次请求、每次 1 个小示例
> 未做：不改服务/配置/安全组、不注册账号、不买 key、不调用 DeepSeek/火山/DashScope、不部署任何工具、不提交/推送
> 原始证据：`raw/`（每个端点的 body/err/耗时、探测脚本、`probe-results.json`）

## 0. 结论摘要（能不能做，先看连通性）

| 首批方向 | 结论 | 说明 |
|---|---|---|
| **可靠计算 / 单位换算** | ✅ **可做**（纯自建，零外部依赖） | 不涉网、无 key、三语都能用；见 §5 设计 |
| **当前时间 / 日期 / 倒计时** | ✅ **可做**（自建；现役已有 `get_lunar` 可复用其日期/节日能力） | 服务器时钟 + 时区库 |
| **百科查证（Wikimedia/Wikidata）** | ❌ **当前不可达** | TCP 通、TLS 无应答（三次 15/20/12 s 全超时）；备选 DuckDuckGo 也是 TCP 超时 |
| **英语词典** | ✅ **可用**（0.84 s） | 仅英文，中文/西语覆盖**未验、不要承诺** |
| **知识问答游戏** | ✅ **可用**（4.19 s） | 英文题面；中文/西语需现有 LLM 转述 |
| **汇率换算** | ✅ 可用但**慢**（7.6 s，日级参考率） | 回答须带日期，不称实时成交价 |
| **新闻（GDELT）** | ❌ 当前**被限流** | 同出口 IP 连续 3 次 429（含 30 s 间隔） |
| **音乐（Jamendo）** | ⚠️ **缺 client_id**，且落地链路未验 | 见 §2；不得把 API 音频做成不受限离线包 |
| **歌手/专辑元数据（MusicBrainz）** | ✅ 可用（2.63 s，无 key，≤1 req/s） | 只给元数据、无音频 |

## 1. 逐源实测表（要求列）

| 数据源 | 实际免费条件（官方口径 + 本次实测） | 要 key/账号？ | ECS 连通性（实测） | 三语覆盖 | 现役工具能否触发 | 需板侧改动？ |
|---|---|---|---|---|---|---|
| Wikimedia / Wikidata | 内容按项目许可可复用；须可识别 UA + 遵守限流 | 否 | ❌ **不可达**（zh.wikipedia.org TLS 超时；wikidata/api.wikimedia/commons TCP 通但 TLS 无应答；api.duckduckgo.com 亦不可达） | 维基多语，但**先解决连通性** | 现役无百科工具 ⇒ 需新增 | 否（板侧无关），但**云端出口问题必须解决** |
| GDELT DOC 2.0 | 数据免费开放；接口限流 | 否 | ❌ **429×3**（1 s/12 s/30 s 间隔都 429；正文要求"每 5 秒 1 次"）——**只确认 429，撤回"共享出口 IP 被限"的推断**） | 英文为主 | 现役有 `get_news_from_chinanews`（RSS，公开源实测 **200 / 0.11 s**）与 `get_news_from_newsnow`（第三方 `newsnow.busiyi.world` 实测 **403**） | 否 |
| Free Dictionary | 官方声明免费 | 否 | ✅ 200 / **0.84 s** / 1 条释义 | **仅英文** | 无 | 否 |
| Open Trivia DB | 免费无 key、CC BY-SA 4.0、单 IP 每 5 秒 1 次 | 否 | ✅ 200 / **4.19 s** / 3 题 | 主内容英文 | 无 | 否 |
| Frankfurter | 免费无 key，默认混合汇率可商用 | 否 | ✅ 200 / **7.59 s** / date=2026-10-13 | 币种无关；文案需三语 | 无 | 否 |
| MusicBrainz | 非商业免费、无 key、≤1 req/s、须 UA | 否 | ✅ 200 / **2.63 s** | 元数据多语有限 | 无 | 否 |
| Jamendo | 官方**非商业**免费（页面标月 35000 请求）；逐曲 CC 许可 + 署名；**禁以离线为主要目的的缓存** | **要 client_id** | ⚠️ 接口可达（3.37 s），但**无 client_id**：`status=failed code=5 "Invalid Client Id"` | 曲库语言杂 | 现役 `play_music` 只放**服务器本地曲库**（`./music`），无外部 API 接入 | **可能要**：现设备 MCP 只有 4 个工具、无音乐播放；音频只能走服务端 TTS/opus 流 |
| Commons 音频（精选备用） | 逐文件许可 + 署名 | 否 | ❌ 同 Wikimedia（不可达） | — | — | 要验音频传输 |
| 自建计算/日期/倒计时 | 无外部调用 | 否 | ✅ 不涉网 | ✅ 三语可做 | 现役无计算工具；日期有 `get_lunar` | 否 |

## 2. Jamendo 缺口（明确报缺，不假装可用）

- 本次**未注册**任何账号、**未购买**、**未申请 client_id**；用无 client_id 的请求拿到的是官方错误体（0.37 s 内返回错误，非音频）。
- 因而「按曲风点播」在**当前状态下不可用**；且即使拿到 client_id，还要解决：
  1. 音频**怎么到板子**：现役 `play_music.py` 是从服务器 `./music` 目录找本地文件、经 TTS 通道下发；Jamendo 是 URL 流，
     直接落盘成曲库会撞官方"禁止以离线访问为主要目的的缓存"条款 ⇒ 只能逐曲许可 + 署名 + 不批量固化。
  2. 板侧是否支持：设备上报的 MCP 工具仅 `self.get_device_status / self.audio_speaker.set_volume / self.light_ring.get_status / self.light_ring.set`，
     **没有任何音乐/文件播放工具** ⇒ 音乐只能复用现有 opus 音频流（TTS 通道），需实测是否会与 TTS/触摸台词/BGM 互相打断。
- 结论：**精选音乐走"首批承诺"之前，必须先拿到 client_id、逐曲许可清单、并做一次板端出声验证**（不能用 API 200 当验收）。

## 3. 现役工具与触发路径（只读核实，精确到行）

- **插件目录**：`/opt/xiaozhi-esp32-server/plugins_func/functions/` —— 现役 **13 个**：
  `call_device / change_role / get_news_from_chinanews / get_news_from_newsnow / get_time / get_weather /
  handle_exit_intent / hass_init / hass_play_music / hass_state / play_music / search_from_ragflow / web_search`。
  **没有**计算器、没有百科/词典、没有问答游戏。
- **注册表（全局）**：`plugins_func/register.py:80 all_function_registry`、`:89` 注册、`:121-122` 按名查找。
  工具是**进程级全局**的；`ai_agent` 表里与工具相关的列只有 `system_prompt`（**没有 per-agent 工具开关**）⇒ 新增工具对所有角色可见。
- **意图层**：`core/providers/intent/nointent/nointent.py` 的 `detect_intent()` **恒定返回** `{"function_call": {"name": "continue_chat"}}`
  ⇒ **只说明本地不做意图匹配**；**不能**推出"工具交由 LLM function-call 决定"。2026-10-13 现役云端核实：`connection.py:1017-1018`（nointent 直接 return）、`:1101-1106`（`functions = None`，仅 function_call 才取）、`:1134`（仅 function_call 且 functions 非空才走 `response_with_functions`）、`:879-882`（`model_intent != "Intent_nointent"` 才导入插件模块），且试验兔子与对照 agent 的 `intent_model_id` 都是 `Intent_nointent` ⇒ **LLM 根本没收到任何工具 schema**。现役可用的是两条特殊路径：天气（prompt 注入 `prompt_manager.py:166/:232`）与灯圈（显式路由 `patches/receiveAudioHandle.py:26/:73` + `connection.py:1163` 守卫）。详见 `../local-tools-candidate/trigger-chain-correction.md`（含 A/B 最小接入方案）。
- **get_weather 的两条路径（对照）**：
  ① **prompt 注入路径**：`core/utils/prompt_manager.py:166 _get_weather_info()`（带 `cache_manager` 缓存）→ 在 `:232` 被调用，
     条件是提示词模板里含 `weather_info`（`:220 / :228` 两处判断）⇒ **每轮构建 prompt 时自动查天气**；
  ② **function-call 路径**：`plugins_func/functions/get_weather.py:164 @register_function("get_weather", …)`。
  ⇒ 新增工具默认只能拿到 ②（要模型自己选）；若要 ①（每轮稳定可用），必须改 prompt_manager ——**属改码，本轮不做**。
- **日期能力现状**：`plugins_func/functions/get_time.py:33 @register_function("get_lunar", …, ToolType.WAIT)`，参数 `date(YYYY-MM-DD)/query`，
  描述覆盖阴历、节气、节日、生肖、星座等 ⇒ **"今天星期几/节日"已有基础**；缺的是"离某天还有几天"这类**确定性计算**与单位换算。
- **音乐现状**：`plugins_func/functions/play_music.py:38 @register_function("play_music", …, ToolType.SYSTEM_CTL)` →
  `handle_music_command()`（`:125`）→ 本地曲库 `MUSIC_CACHE["music_dir"]` 默认 `./music`（`:104-115`），扩展名 `.mp3/.wav/.p3`；音频经 TTS 通道（`TTSMessageDTO/SentenceType`）下发。
- **搜索现状**：`web_search.py` 需要第三方 key（`:126-127 api_key` 为空即不可用；支持 `metaso.cn` / `api.tavily.com`）⇒ **不是免费零 key 方案**。
- **回复上限与成本护栏**：`patches/aitoy_reply_limit.py:7 REPLY_CHARACTER_LIMIT = 150`（2026-10-12 拍板）；成本护栏 `patches/aitoy_cost_guard.py`（llm_chars/llm_requests/tts_chars/asr_ms 四类日上限 + 失败熔断）。
- **音频下发唯一通道**：`core/handle/sendAudioHandle.py:21 sendAudioMessage(conn, sentenceType, audios, text)`（FIRST/MIDDLE/LAST，opus）⇒ 除 TTS 外**没有文件播放通道**。

## 4. 离线设计（不做码，只定 I/O）

### 4.1 确定性计算器 `calc`
- 入参：`expression: string（≤64 字符）`、`unit_from/unit_to?: string`；出参：`{ok, value|error, unit?, source:"local"}`。
- 解析：仅允许 `+ - * / ( ) . %`、数字、白名单函数（`sqrt round abs min max pow`）与单位表（长度/重量/温度/时间/数据）；**AST 求值，不用 eval**；除零/溢出/超长返回结构化错误。
- 语言：中文 `一米多少英寸`、英文 `how many inches in a meter`、西语 `cuántas pulgadas…` 由 LLM 抽参（工具描述用英文 + 三语示例），工具本身与语言无关。
- 不联网、不进 prompt 长文、回答仍受 150 字与成本护栏约束。

### 4.2 日期/时区 `datetime_now`（可复用现役 `get_lunar`）
- 入参：`tz?: "Asia/Shanghai"|"America/New_York"…`、`date?: YYYY-MM-DD`；出参：`{ok, iso, weekday_zh/en/es, tz, source:"server_clock"}`。
- 明确"服务器时钟 + tzdata"，不称"实时授时"；无网络依赖。

### 4.3 倒计时 `countdown`
- 入参：`target: "2026-12-25"|"christmas"|"生日"`、`tz?`；出参：`{ok, days, target_iso, note}`（0 天=今天）。
- 固定节日表内置（公历节日 + 可选农历节日经 `get_lunar`）；**中国调休/法定安排须按当年官方口径另维护**，工具只报"日历天数"，不背书放假安排。
- 生日依赖用户偏好 → 归到"偏好记忆"批次，不在本批承诺。

## 5. 最小接入方案（不改码清单，待批准后再做 diff）

1. 新增 `plugins_func/functions/aitoy_calc.py`（计算 + 单位）、`aitoy_datetime.py`（日期/时区/倒计时）——纯本地、零外部依赖、零 key。
2. 用现有 `@register_function(name, desc, ToolType.WAIT)` 注册（与 `get_lunar` 同型）；**不改** prompt_manager、不改 177 角色、不改成本护栏与 150 字上限。
3. 词典/问答（英文源）如需接入：新增独立 function，**逐次小请求 + 本地短缓存**，失败给一句三语短说明；不把长词条塞进 prompt。
4. 验收口径（**不能用 HTTP 200 当用户端功能验收**）：真实用户问句 → 观察是否选中该工具 → 返回带来源/日期的简短答复 → 三语各 1 次 → 板端确实出声。

## 6. 风险与未验事项

- **出口连通性**：Wikimedia 系（含 Commons）与 DuckDuckGo 从本 ECS 不可达；GDELT 被限流 ⇒ 百科/新闻两项在本机**暂时无法落地**，如需继续，须先解决出口（这是网络层问题，不是接口授权问题）。
- **三语覆盖**：词典与问答**只有英文源**；中文/西语要靠现有 LLM 转述，属"能听懂但源是英文"。
- **耗时**：Frankfurter 7.6 s、Open Trivia 4.2 s 均已超过"儿童展位对话"的舒适阈值 ⇒ 若接入必须**短超时 + 预取/缓存 + 一句"我查一下"**，且不能阻塞主对话。
- **未做**：没有测音乐端到端出声、没有测板端打断规则、没有申请 Jamendo client_id、没有做三语用户问句实测。**API 200 不等于玩偶会说/会放。**
