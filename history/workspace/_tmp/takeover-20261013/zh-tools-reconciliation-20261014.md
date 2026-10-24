# 中文工具本轮真实对账（2026-10-13 23:48–23:58 实机）

对象：单板 `d0:cf:13:31:63:d4` / agent `ag_rabbit_r26_zh`，session `aca4adeb-d50c-4f34-9cba-630caca7ed2e`。
证据源（全部只读）：串口 `zh-local-tools-first-live.log`(40,373 B/490 行)、容器日志保全 `/tmp/live-first-live-001029.log`(462 行)、
数据库 `xiaozhi-esp32-server-db / xiaozhi_esp32_server`（`ai_agent_chat_history` 36 行 / `ai_agent` 179 行 / `ai_device` 17 行）。

## 1. 结论（先给判定，别用「用户说答对了」代替工具命中）

**四个工具本轮只真实命中 3 次**：`calc` 1 次、`datetime` 1 次、`countdown` 1 次。
另有 **2 处真实漏命中**（走普通 LLM）与 **1 处边界未命中**（不做强改）。

| # | STT 原句 | 容器日志 `[aitoy local]` | 判定 |
| --- | --- | --- | --- |
| 1 | 23×17（23:53:34） | `calc answer=结果是 391 sent=True meta value=391 source=local_calc` | ✅ 真命中 |
| 2 | 今天是星期几（23:53:59） | `datetime answer=今天是 2026年10月13日，星期二 meta date=2026-10-13 tz=Asia/Shanghai` | ✅ 真命中 |
| 3 | 离圣诞节还有几天（23:54:05） | `countdown answer=离圣诞节（2026-12-25）还有 73 天 meta days=73` | ✅ 真命中 |
| 4 | 你估计一下一米是多少英寸 | 无 local 行 | ❌ 漏命中 → 普通 LLM（角色化长答「约 39.4 英寸」） |
| 5 | `3,798×29等于多少`（00:00:03） | 无 local 行 | ❌ 漏命中（千位逗号破坏严格正则）→ LLM 抢答 |
| 6 | 玉米是多少英寸 | 无 local 行 | ⚠️ 边界：ASR 误识别，**不做**无条件强改 |
| 7 | 有没有下雨/江门 vs 广州 | 无 get_weather 调用 | ❌ 见 §3 天气根因 |

三条命中全部带 `agent=ag_rabbit_r26_zh`，且**只有这 3 条**——`[aitoy local]` 在整段日志中出现的次数就是 3。

## 2. 数据库侧交叉验证（不是只看串口）

* `ai_agent.id = ag_rabbit_r26_zh`（`agent_code` 同名）、`chat_history_conf=1`、`lang=zh-CN/zh`、`system_prompt` 1309 字；
  `ai_device` 里 `d0:cf:13:31:63:d4` → `ag_rabbit_r26_zh`（单板绑定正确）。
* session `aca4adeb…` 在 `ai_agent_chat_history` 有 **36 行**（23:53:25.970→23:57:10.179；`chat_type` 1=user / 2=assistant），与串口逐条吻合：
  **工具答句没有 emoji 前缀、LLM 答句带 emoji 前缀**——这条特征让「工具命中 vs LLM 生成」在历史里也能一眼分辨。
* 该 MAC 24 h 内 162 行；`ai_agent_chat_audio` 表**没有 session_id 列**（做音频级对账时注意）。
* **全库 160 个文本列扫描「江门」= 0 命中**（含 `ai_agent.summary_memory`、`system_prompt`）
  ⇒ 江门不来自数据库，也不来自系统提示词。

## 3. 「指定广州却只知道江门」的根因（已实证，非推测）

`core/utils/util.py:76 get_ip_info()`（whois.pconline.com.cn）把本设备出口 IP 解析成**江门** →
`core/utils/prompt_manager.py:144 _get_location_info(client_ip)` → `:166 _get_weather_info(conn, location)` →
`:232` 把**江门未来 7 天**写进 system prompt；而 get_weather 的工具描述又写着「用户未指明其他城市时绝对不要调用本工具」。
结果：模型手里只有江门数据、**0 次真实工具调用**，于是反复说「我去查」再拿江门数据编广州（TTS 原句见 §4）。

指定城市路径本身是好的：容器内显式装好 v10 注入后调用 `get_weather(conn, location="广州")`，
1.92 s 返回 346 字符真实报告（含「广州市」、无「江门」）；缓存键 `full_weather_{city}_{lang}` 按城市分键，不会串。
证据：`city-weather-candidate/evidence/live-guangzhou-call-v2-20261014.txt`（广州实测，1 次）、`evidence/db-scan-jiangmen-20261014.txt`。

## 4. 模型侧原始 TTS（证明「我去查」不是网络请求）

23:54:40「广州不在我这儿的小本本上，得现查一下」／23:54:51「我得查一下广州的天气，稍等」／
23:55:03「我这边翻不到广州的天气页，得麻烦你说一声让我去查。江门倒是晴到周五」／
23:55:15「我默认只能看见江门这一片的天气，广州得单独问我才去查」——
同一时段容器日志里**没有任何 get_weather 调用记录、也没有任何天气报错**。

## 5. 由本轮对账直接产出的候选（均**未部署**）

| 候选 | 目录 | 状态 |
| --- | --- | --- |
| 指定城市天气（修「只有江门」） | `city-weather-candidate/` | 模块 + 夹具 + `selftest_city_weather.py` 69/69 + README + SHA256SUMS |
| 路由增量 v2.1（修礼貌前缀顺序 / 前缀逗号 / 千位逗号） | `local-tools-candidate/`（`.INCREMENT` + `README_INCREMENT.md`） | 增量 diff +22/−5，`selftest_local_route_increment.py` 11/11；原套件 49/49、27/27 |
| 新闻 | `news-candidate/` | 子代理产出中 |
| 法律知识 | `legal-knowledge-candidate/` | 子代理产出中 |
| 音乐播放 | `music-candidate/` | 子代理产出中（真实 client_id 未到，先用夹具） |

## 6. 明确不做的事（本轮）

* 不把「用户说答对了」当成工具命中；不把 LLM 的回答当成工具结果。
* 不因为「一米」被识别成「玉米」就删字强改（删字有语义风险）；只在显式单位查询上保留解析，误识别如实不命中。
* 「200。×39等于多少」这类 ASR 句中插标点导致的漏命中，**保持不命中**并记录，不做内部标点删除。
