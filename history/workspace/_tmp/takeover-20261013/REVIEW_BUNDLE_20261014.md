> ⚠️ **本文件已过期（round1 稿，2026-10-14 01:10）。** 天气/新闻的正确值请看同目录 **`REVIEW_BUNDLE_V31_20261015.md`**（v3.1 最终稿）。保留仅为留痕：其中天气模块 sha `0c32a6a4…`/37436 B/803 行、自测 87/87/163 断言、以及「没有字节级 diff」的限制，都已被 v3.1 取代。

# 2026-10-14 短审捆绑（给 Codex）：指定城市天气 + 新闻

- 出包人：主 agent（Lead）。定稿时间：2026-10-14 01:10（Asia/Shanghai）。
- 状态：**两包都已修完、离线全绿、包内哈希自洽；均未部署、未上设备。**
- 口径：范围仍是 **MAC d0:cf:13:31:63:d4 / agent ag_rabbit_r26_zh**，中文先行；不动录音、灯控、三工具、caps/302/绑定/Intent/固件/语言与全量 177 角色。
- 请短审后给结论：**通过 / 有条件通过（列出必须改的点）/ 打回**。通过后由我按各包 README 的部署步骤执行（基线核对 → 唯一备份 → `config -q` → 只重建 voice → 探针 → 台账）。

---

## 一、天气包：`C:\AITOY\_tmp\takeover-20261013\city-weather-candidate\`

### 1.1 修了什么（用户 m04777 ① 点名的三处）
| # | 缺陷 | 修后落点（`patches/aitoy_city_weather.py`） |
|---|---|---|
| 1 | 网络查询期间用户打断/换话题时旧结果照样播，还覆盖新回合 `sentence_id`、吞掉 `client_abort` | `:716-740` `_turn_begin`/`_turn_valid`；`:743` 起 route：`:767` 查询前记回合 → `:773` 唯一长 await → `:776-780` 失效即整条丢弃（不发声/不改 sentence_id/不写 dialogue/不进 TTS/不置 ctx）→ `:785-787` 有效才清 abort 并二次复核 |
| 2 | 跨午夜命中缓存仍当「今天的报告」（"今天"那行可能是昨天） | `:456-489` `_same_day`/`_days_on_or_after`；`:498-552` 按查询当日重解析、`:517` 丢过期日、`:518-520` 全过期则重取、`:522-525` 跨日清 abstract/basic；播报口径 `:602-603`/`:612`/`:640-652`（**已删「位置兜底 days[offset]」**）/`:659` |
| 3 | 城市双向子串匹配把不同城市当一致 | `:186-239` `_fold`/`_city_forms`/`_city_matches` 规范化后逐个相等、**删双向子串**；`:242-254` 已知城市要求边界成立（广州塔/广州东不命中）；`:267-276` 识别不出走既有「查不到」，**绝不复用别的城市** |

附带修复：补上原先缺失的 `TAG`（`:674`）与 `_log`（`:677`）——原缺失会让日志分支抛 `NameError` 被外层 `except` 静默吞掉。

### 1.2 审查材料（按优先级）
1. `LEAD_VERIFY_20261014.md`（7890 B / `63b64f16…`）—— 我的独立复核：三处修复 file:line 核对、集成事实、复核过程订正、诚实缺口。
2. `FIXES_20261014.md`（32120 B / 568 行 / `b0c69c5c…`）—— 逐处「修前代码 / 修后代码」对照 + 关键代码行索引。
3. `evidence/before-after-demo.py` + `evidence/before-after-demo-output.txt` —— 同一输入下旧规则 vs 新规则的确定性复现（离线、零网络）。
4. `selftest_city_weather.py` —— `python -B selftest_city_weather.py` → `cases=87 pass=87 fail=0 asserts=163`，退出码 0（我亲自跑，Python 3.12.10）；原始输出亦存档 `evidence/selftest-output-20261014.txt`（`984077ca…`）。

### 1.3 最终指纹（`SHA256SUMS.txt` `c421d8c6b7891773cf2eaa6dce90f7027eb1b16bbcd85874ce75779f36328201`，**覆盖 25 个文件（不含自身），逐个重算 25/25 一致**）
- `patches/aitoy_city_weather.py` `0c32a6a4bb97179dee0b76261ebcb9776376d6f4d3bbb4fafcb993e282028ecc`（37436 B / 803 行 / CR=0）
- `selftest_city_weather.py` `b4b5c1c1f4057c1a50b76bf5840383dc141b2e95a65b6aedb80f889d9529e164`（40069 B / 1065 行）
- `README.md` `0b8df4af43f0a631c3b97aff569b5ddbdd038607fef88ce37eb567674abcbed3`（18673 B / 235 行）
- `FIXES_20261014.md` `b0c69c5cf2ab4824aa0bf2c275274b73b8fa052094f6eaa8a9dcaa9b6cc377a0`（32120 B / 568 行）
- `LEAD_VERIFY_20261014.md` `63b64f16d640f0ddc43169270ab5c49e8a99b68f0f7d9da257ddb46c3ddb2877`（7890 B）
- 夹具未变：`report_guangzhou_real.txt` `2f44f60d…`、`report_jiangmen_synthetic.txt` `adcd993e…`、`report_city_lookup_failure.txt` `00cb490c…`
- 开关：默认关闭 `AITOY_CITY_WEATHER=1`；`AITOY_CITY_WEATHER_AGENT=ag_rabbit_r26_zh`；`AITOY_CITY_WEATHER_CITIES` 默认 `广州,江门,北京,上海`。`MAX_ANSWER_CHARS=150`、`FETCH_TIMEOUT=8.0`、`CACHE_TTL=900`。

### 1.4 **必须知道的限制：没有字节级 unified diff**
- 子代理**原地覆盖写**、未留 `.PREV`；本机全盘搜索（`**/*city_weather*`、按字节数 26766 扫 `_tmp/takeover-20261013`）无修前文件；`_tmp/` 被 `.gitignore:48` 排除 ⇒ 无 git 历史可复原。
- ⇒ 审查输入 = 「FIXES 的前后代码对照 + before/after 复现证据 + LEAD_VERIFY 的 file:line 核对」。**这不等于"没有改动"或"改动不可审"**，但确实没有逐字节 diff。若你认为必须有 diff 才放行，请直接说，我改用「重建修前行为等价对照」或「接受现状放行」两种处置。已记教训：后续候选一律先落 `.PREV` 再改。

### 1.5 复核过程订正（诚实记录）
- 我 01:01:52 的首版复核记录，是在子代理**仍在收尾**时写的；它随后又改了 `README.md`（行数订正）与 `FIXES_20261014.md`（增补关键代码行索引）。
- **模块与自测字节从未改变**（`0c32a6a4…` / `b4b5c1c1…`，与我首轮读数一致）⇒ 代码级复核结论成立。最终指纹与 `SHA256SUMS.txt` 已按最终文件集**重建**（25 条、25/25 一致；清单不列自身以免自引用；本文件记录清单自身的 sha）。

### 1.6 部署步骤（通过后我执行，摘自 README §8）
1. 备份 `/opt/xiaozhi/patches/receiveAudioHandle.py` + `docker-compose.cloud.yml`（唯一备份目录 `/opt/xiaozhi/backup/city-weather-<ts>/`，含重建前日志 gz 与 SHA256SUMS）。
2. 落文件 `/opt/xiaozhi/patches/aitoy_city_weather.py`（644 root，LF，sha = `0c32a6a4…`）。
3. compose 加**一行** `:ro` 挂载：`- /opt/xiaozhi/patches/aitoy_city_weather.py:/opt/xiaozhi-esp32-server/patches/aitoy_city_weather.py:ro`；先 `docker compose config -q`。
4. hook 插 3 行（`route_lighting_command` / `_aitoy_local_route` 之后、`handle_user_intent` 之前）：导入 `route_city_weather`（失败降级为 `async def … return False`）+ `if await _aitoy_city_weather_route(conn, actual_text): return`。
5. 只重建 voice：`docker compose up -d --force-recreate --no-deps xiaozhi-esp32-server`。
6. 启用 env：`AITOY_CITY_WEATHER=1`、`AITOY_CITY_WEATHER_AGENT=ag_rabbit_r26_zh`。启用前只读核对 `ai_device.agent_id == ag_rabbit_r26_zh`。
7. 回滚：删/置 0 `AITOY_CITY_WEATHER` → 只重建 voice（模块仍在但不介入）；彻底回退恢复 hook + compose 备份。

### 1.7 未验收（不得当通过）
真机中文三句（广州天气怎么样 / 广州最近三天会下雨吗 / 最近几天有没有下雨 +「我问的是广州」追问）、英西语、回合字段真机时序（日志 `turn invalidated during fetch`）、真机跨午夜、删位置兜底后的播报观感、进程内缓存不跨进程、宿主时钟依赖。

---

## 二、新闻包：`C:\AITOY\_tmp\takeover-20261013\news-candidate\`

### 2.1 修了什么（用户 m04777 ② 点名的三处）
| # | 缺陷 | 修后落点（`patches/aitoy_news.py`） |
|---|---|---|
| 1 | async 路由里同步 urllib 阻塞事件循环；慢查询回来还给过期回合补话 | `:391` `body = await asyncio.to_thread(caller, url, HTTP_TIMEOUT_MS)`；`:734-741`/`:767-769` 回合失效即弃（`stale_turn`）；`:407-410` 响应体上限 512 KiB → `too_large` 不缓存 |
| 2 | 播报 200 字被现役 150 字护栏截断半句；条数与实际播出不一致 | `:62` `MAX_ANSWER_CHARS = 150`（与 `patches/aitoy_reply_limit.py` 的 `REPLY_CHARACTER_LIMIT = 150` 对齐）；`:606-608` 整条进/整条退；`:751` 用实际播出条数写回 `count` |
| 3 | `reverse=True` 让无日期条目排最前被叫「最新」 | `:517-522` `_item_sort_key`：有 epoch → `(0, -epoch, …)`；无日期 → `(1, 0.0, _index, raw)` 一律靠后；`:66` `NEWS_TZ = Asia/Shanghai` 显式时区 |

### 2.2 审查材料
1. `fixes-20261014.diff`（44351 B / `183a80ce…`）—— **真 unified diff**：`+221 / −71`（650 → 800 行），由 LCS 从 `_backup_20261014-prefix-backup/aitoy_news.py` 生成。
2. `FIXES_20261014.md`（16393 B / `0b3f1364…`）—— 逐条修复说明 + 判定依据（292 行）。
3. `selftest_news.py` —— `python -W error::SyntaxWarning -B selftest_news.py` → `SUMMARY: 101 checks, 0 FAIL`，退出码 0（我亲自跑；自测内无 urlopen/requests/http.client/socket 调用）。
4. `fixtures/news-shuffled-dates.xml`、`fixtures/news-long-titles.xml` —— 乱序/无日期与超长标题的确定性夹具。
5. 我的独立源核对：重抓 `https://www.chinanews.com.cn/rss/scroll-news.xml` → HTTPS 200、15498 B、30 条 item、channel「中新网即时新闻」、首条 `Wed, 14 Oct 2026 00:46:23 +0800`、**`<category>` 出现 0 次**（证实「源无分类，只能说综合要闻」）。

### 2.3 最终指纹（`SHA256SUMS.txt` `f10052f841e19c4d…`，10 条，**10/10 一致、无 missing**）
- `patches/aitoy_news.py` `b40d24eeb1adc5918adda2cd029e344a3a7b8545ea8ac1936019eb0fdef06cfa`（39216 B / 800 行）
- `selftest_news.py` `3b720d6d362010f027392b43ee7f457f1ff938634c59f1fcf736eb443c25b135`（39891 B）
- `README_NEWS.md` `adcd8ce72c2dd6352fdda7a83706f6425c835f0c1dff94a1b0f836928959cb9d`（18281 B）
- `FIXES_20261014.md` `0b3f13644cebfaf1f480d95940a6de9b843212d1fe38812a14369b2d5ad6a96b`（16393 B）
- `fixes-20261014.diff` `183a80ce3d0e6198…`（我生成的审查用 diff，不参与上游 SHA 列表）
- 开关：`AITOY_NEWS=1` + MAC `d0:cf:13:31:63:d4` + agent 白名单 fail-closed（`ag_rabbit_r26_zh/en/es`）；可选 `AITOY_NEWS_URL` / `AITOY_NEWS_TTL`（默认 600 s，上限 3600）。

### 2.4 部署步骤（通过后我执行，摘自 README §6）
1. 备份同上（唯一备份目录 `/opt/xiaozhi/backup/news-<ts>/`）。
2. 落文件 `/opt/xiaozhi/patches/aitoy_news.py`（644 root，LF，sha = `b40d24ee…`）。
3. compose 加一行 `:ro` 挂载（与现有 route/tools 同风格）。
4. hook 插 3 行：导入 `route_news`（失败降级）+ `if await route_news(conn, actual_text): return`。
5. 只重建 voice；先 `docker compose config -q`。
6. 回滚：删/置 0 `AITOY_NEWS` → 立刻不再处理；撤接入 = 删那 3 行；模块不落任何磁盘状态（无文件/无数据库/无队列，缓存仅在进程内）。

### 2.5 未验收（不得当通过）
真机 TTS 断句效果；与**现役** `get_news_from_chinanews.py` / `get_news_from_newsnow.py` 的优先级冲突未联调（新闻模块命中在意图分析前，会先接手）；缓存不跨进程；时效依赖宿主/设备时钟；`asyncio.to_thread` 的慢请求无法真正取消（未引 httpx，属已知取舍）。

---

## 三、请 Codex 明确回答的 4 个问题

1. **天气回合有效性**：`generation + sentence_id 快照 + client_abort + close_after_chat` 四判据是否足够？同一连接连续两问天气时，前一个请求的结果被丢弃、只有后一个发声 —— 是否就是期望语义？
2. **天气跨日缓存**：跨日命中后清 `abstract`/`basic`、只播可核验的当日预报日、并在预报日全过期时重取 —— 是否同时满足「不把昨天说成今天」和「不无谓丢弃可用信息」？
3. **新闻播报边界**：150 字上限 + 整条进/整条退（宁可少播一条）+ 解析时间戳排序（未知日期置后）—— 三条是否达到现役护栏要求？
4. **接入顺序与共存**：建议 `route_lighting_command` → `_aitoy_local_route` → `route_news` → `route_city_weather` → `handle_user_intent`。两包触发词互斥（新闻词 vs 天气词+城市），顺序不改变结果；是否认可这个顺序与共存方式？

---

## 四、我执行部署时的硬门（不含在本次短审请求内）

- **空闲硬门**：读**当前**连接数（`conn8000` = 0）与正在播放状态（上次教训：不只看 5 分钟计数），容器 healthy；
- 唯一备份目录含 hook + compose + **重建前日志 gz** + SHA256SUMS；
- `docker compose config -q` 通过后才 `up -d --force-recreate --no-deps xiaozhi-esp32-server`；
- 部署后探针：真实挂载模块 + fake conn（三处修复各若干用例 + 必拒用例 + 错 MAC/未授权）；宿主==容器 sha；caps/302/绑定/录音 env 无漂移；回环 healthz 200；日志 Traceback=0；
- 台账写入 `C:\AITOY\_tmp\cloud-expo-20261015\docs\迁移交接与验收报告_20261010.md`（§6.x + 编号条目）。

## 五、本轮不在范围

- 音乐 v3（在线随机点播 + 曲风/情绪分离 + 随机 offset 探测）**正在离线修订中**，完成后另行交审；Jamendo **安静(chill/ambient) 类别仍未校准**（缺口，未擅自追加查询）。
- 录音、灯控、三工具、语言切换、全量 177 角色一律不动。
