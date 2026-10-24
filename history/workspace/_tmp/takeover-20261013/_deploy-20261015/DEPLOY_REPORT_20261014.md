# 部署报告：指定城市天气 + 综合新闻（2026-10-14，生产 voice 容器）

生成时间：2026-10-14T02:0x+08:00（Asia/Shanghai）
执行者：DSH Lead（本地 Windows → SSH ecs-user@8.138.210.26 → sudo -n）
授权：用户 2026-10-14 放行（天气／新闻短审通过，Codex 独立重跑 89/89 · 16/16 · 101/101 · 92/92）

## 0. 一句话结论

天气与新闻两包已分别部署到生产 `xiaozhi-esp32-server`（voice）容器，**只重建 voice**，db／redis／web 全程未动；
部署后容器内以「真模块 + 真 core 发送链 + 隔离 conn + 假网络」探针验证：天气 **47/47 PASS**、新闻 **71/71 PASS**，均 EXIT=0，
healthz 8000/8002 = 200，重建后与探针后 Traceback 均为 0，容器 AITOY 环境变量与录音相关变量零漂移（录音相关行数 0）。
**尚未做真机（63:d4 设备）出声验收** —— 需 Codex 开串口后由用户实测。

## 1. 时间线与两次部署

| 次序 | 时间（+08:00） | 内容 | 备份目录 | 结果 |
|---|---|---|---|---|
| 1 | 2026-10-14T01:49–01:50 | 天气：hook + compose + 模块 落盘，只重建 voice | `/opt/xiaozhi/backup/weather-20261014-0155/` | EXIT=0，healthy |
| 2 | 2026-10-14T01:55 | 新闻：hook + compose + 模块 落盘，只重建 voice | `/opt/xiaozhi/backup/news-20261014-0155/` | EXIT=0，healthy |
| 3 | 2026-10-14T01:52 起 | 容器内真模块探针（天气 47/47） | — | EXIT=0 |
| 4 | 2026-10-14T01:56:57 | 证据抓取 + 容器内真模块探针（新闻 71/71） | — | EXIT=0 |

硬空闲门（两次部署前）：`ss -tnH state established '( sport = :8000 )' | wc -l` = **0**。

## 2. 落盘文件与 SHA-256（宿主机 = 容器内，逐字节一致）

| 文件 | 部署后 sha256 | 大小/行 | 部署前 sha256 |
|---|---|---|---|
| `/opt/xiaozhi/patches/receiveAudioHandle.py`（hook） | `ffc624e09306694b7e0516c05820c5633b28b1624f508815f3bc20422e54a4b9` | 12063 B / 266 行 | `26563bac…`（天气部署前 11109 B/244 行） |
| `/opt/xiaozhi/docker-compose.cloud.yml` | `233ca922889b739276219b29b1b5e4083a2a84991b704050292316a55c06a4c2` | 10525 B / 182 行 | `7efcb157…`（9801 B/171 行） |
| `/opt/xiaozhi/patches/aitoy_city_weather.py` | `13fae9c1197d8544de4243fa7f7c6f0201a28c00b6855cba5ba4eb6bbef9eb28` | 46723 B / 940 行 | （新文件） |
| `/opt/xiaozhi/patches/aitoy_news.py` | `530a12983978352e9403308cf9ec03d5f7a90905e0b1b82921c1e139deb8a105` | 48720 B / 948 行 | （新文件） |

中间态（本地留档，用于分步 diff 与回滚定位）：
hook 天气后 `6da080b54c3661ef65e2bf041da0e1d13fc4eaa92a509c52c2acc2784ce5d890`（11612 B/255 行）；
compose 天气后 `85ae6444f2518b5ae010a9b9fe4ac67fe71d011a54a7497f922c75c94cac39e3`（10186 B/176 行）。

容器内核对：`core/handle/receiveAudioHandle.py`、`patches/aitoy_news.py`、`patches/aitoy_city_weather.py` 三者哈希与宿主机逐一相同。
`docker compose -f docker-compose.cloud.yml config -q` → CONFIG_OK（stderr 仅 `version is obsolete` 警告）。

## 3. hook 最终 diff（`hook.current.py` → `hook.w2.py`，2 hunks／+22／−0，纯插入）

本地留档文件：`evidence/hook-final-20261014.diff`（1896 B，sha256 `3e4ec43f0dc972a807ba4469842b9a44e23efb7a86bdb3cf628122f340754e08`），
已验证「套用于部署前 hook → 与部署后 hook 逐字节相同」。分步 diff：`evidence/hook-news-step-20261014.diff`（1577 B，sha256 `6a6327000fce71545defc145ff3abd087ff9e8fe534275fffa818c835215560b`，仅新闻一步，2 hunks／+11）。

```diff
--- receiveAudioHandle.py.orig
+++ receiveAudioHandle.py
@@ -31,6 +31,20 @@
     async def _aitoy_local_route(conn, text):
         return False
 
+# AITOY 2026-10-14 候选：综合新闻路由（默认关闭；缺失/异常一律降级为空操作）
+try:
+    from patches.aitoy_news import route_news as _aitoy_news_route
+except Exception:  # noqa: BLE001
+    async def _aitoy_news_route(conn, text):
+        return False
+
+# AITOY 2026-10-14 候选：指定城市天气路由（默认关闭；缺失/异常一律降级为空操作）
+try:
+    from patches.aitoy_city_weather import route_city_weather as _aitoy_city_weather_route
+except Exception:  # noqa: BLE001
+    async def _aitoy_city_weather_route(conn, text):
+        return False
+
 
 TAG = __name__
 
@@ -146,6 +160,14 @@
 
     # 定向本地工具（计算/日期/倒计时）：命中即本地出答案并播报，未命中完全走原聊天。
     if await _aitoy_local_route(conn, actual_text):
+        return
+
+    # AITOY 2026-10-14 候选：综合新闻（命中即本模块播报，不再进意图分析/聊天）
+    if await _aitoy_news_route(conn, actual_text):
+        return
+
+    # AITOY 2026-10-14 候选：指定城市天气（命中即本模块播报，不再进意图分析/聊天）
+    if await _aitoy_city_weather_route(conn, actual_text):
         return
 
     # 首先进行意图分析，使用实际文本内容
```

最终顺序（宿主机实测行号）：lighting(:158) → local_route(:162) → **news(:166)** → **city_weather(:170)** → intent(:172 起)。

## 4. compose 最终 diff（`compose.cur` → `compose.w2.yml`，3 hunks／+11／−0）

本地留档：`evidence/compose-final-20261014.diff`（2321 B，sha256 `f92613ff22caf1bcd3183676401f0be7d7768b7f813777f0609c29e779eba836`），同样通过逐字节套用验证。

- 头注释：`[13]` 天气候选两行（:28-29）、`[14]` 新闻候选两行（:30-31）
- env 段（:53-54）：`AITOY_NEWS=1`、`AITOY_NEWS_AGENT=ag_rabbit_r26_zh`（天气两行在其上 :51-52）
- 挂载段：天气 `:ro`（:84）、新闻 `:ro`（:85）

容器内 AITOY 环境变量 13 条（全文见证据文件第 20-32 行），其中新增：`AITOY_CITY_WEATHER=1`、`AITOY_CITY_WEATHER_AGENT=ag_rabbit_r26_zh`、`AITOY_NEWS=1`、`AITOY_NEWS_AGENT=ag_rabbit_r26_zh`；
录音相关 env 行数 = **0**，ASR／caps／绑定／账本相关变量与部署前一致。

## 5. 备份与回滚

备份目录内容（两份，各自带 SHA256SUMS.txt）：

- `/opt/xiaozhi/backup/weather-20261014-0155/`：`receiveAudioHandle.py.before` 26563bac…、`docker-compose.cloud.yml.before` 7efcb157…、`voice-pre-recreate.log.gz` a90aaa7c…
- `/opt/xiaozhi/backup/news-20261014-0155/`：`receiveAudioHandle.py.before` 6da080b5…、`docker-compose.cloud.yml.before` 85ae6444…、`aitoy_city_weather.py.before` 13fae9c1…、`voice-pre-recreate.log.gz` 6c97967c…

回滚新闻（保留天气）：
```bash
sudo -n cp -p /opt/xiaozhi/backup/news-20261014-0155/receiveAudioHandle.py.before /opt/xiaozhi/patches/receiveAudioHandle.py
sudo -n cp -p /opt/xiaozhi/backup/news-20261014-0155/docker-compose.cloud.yml.before /opt/xiaozhi/docker-compose.cloud.yml
cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server
```
回滚天气（含新闻，回到两次部署前）：
```bash
sudo -n cp -p /opt/xiaozhi/backup/weather-20261014-0155/receiveAudioHandle.py.before /opt/xiaozhi/patches/receiveAudioHandle.py
sudo -n cp -p /opt/xiaozhi/backup/weather-20261014-0155/docker-compose.cloud.yml.before /opt/xiaozhi/docker-compose.cloud.yml
sudo -n rm -f /opt/xiaozhi/patches/aitoy_news.py /opt/xiaozhi/patches/aitoy_city_weather.py
cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server
```
仅关闭开关（不删文件）：把对应 env 改为 0 或删除，然后 **必须** `--force-recreate`（env 变更不会热生效）。
注意：`patches/` 下未被挂载的 `.py` 不会进入容器，保留无害。

## 6. 验证证据

### 6.1 证据文件
`evidence/evidence-news-20261014.txt`（13970 B，sha256 `3feed04c9bc3655cc2e4afd260d8626c2e3f4c07a09e097387bae035f3520c54`；与服务器 `/tmp/evidence_news_20261014.txt` 同 sha），
抓取于 2026-10-14T01:56:57+08:00，含四容器状态、宿主机/容器内文件 sha、容器 AITOY env、录音 env=0、`/opt/xiaozhi/backup/` 全 listing 与两份 SHA256SUMS、
healthz 200/200、Traceback 0、hook／compose 关键行、以及**当轮全新探针输出（pass=71 fail=0 PROBE_EXIT=0，97 行）**与探针后 Traceback 0。

### 6.2 容器内真模块探针（不是单测复跑）
- 天气：`probe_weather_real.py`（sha256 `e8db00054873dded484980d16148595a7776024e4288af07012ca4393fdb0a77`，378 行）→ **47/47 PASS，EXIT=0**。
- 新闻：`probe_news_real.py`（sha256 `c5362a2cc1791fd9327584dd48aa558af3d33d133ac6b94a19705a59768610ca`，663 行）→ **71/71 PASS，EXIT=0**。
- 口径：`SourceFileLoader` 载入容器内**已挂载的真实模块**；真 `send_stt_message`／`TTSMessageDTO`／`Message`／`install_reply_limit`（发送前先 `PREIMPORT`，避免在事件循环内首次导入 core 触发 `asyncio.run` 报错）；隔离 conn（假 websocket／队列只累积不消费／假 TTS）；天气用假网络、新闻用 `route_news(..., now=NOW, fetch=fake)` 注入。
- 覆盖：身份（sha／开关／目标 MAC d0:cf:13:31:63:d4／agent 白名单）；未认领 → False 且零副作用；正常播报（真 stt frame 文本、FIRST/MIDDLE/LAST、`ReplyLimitedQueue` 包裹、`store_tts_text`、dialogue 2 条、答案 ≤150 字）；共享世代被顶 → True + `discarded=superseded`；窗口内 abort → True + `discarded=aborted`（abort 不被误清）；起点遗留 abort → 归一化后照常播报；起点遗留 abort + 窗口内再次 abort → True + 丢弃（v3.1 关键边界）；`close_after_chat` → True + `discarded=closed`；TTL 缓存命中不再取数；抓取异常／空 payload → 短失败句；**真 STT 已发出后被打断 → 不写 dialogue／不发 TTS／不投递**（新闻 L 组，`_STATS['discarded']['aborted']==1`）。
- 样本播报（新闻，真实 fixture）：`中新网即时新闻，2条要闻，今天 国考报名今开始：拟招3.57万人，打击“公考围岗”；昨天 韩国KOSPI指数收跌超5% 两大半导体股延续跌势。`（71 字）

### 6.3 部署当时的健康状态
- `xiaozhi-esp32-server Up (healthy)`；`-db` 3 天、`-redis` 3 天、`-web` 7 小时 —— **均未重建**。
- healthz：8000 = 200，8002 = 200；重建后 Traceback 0；探针后 Traceback 0。

## 7. 未验收项（诚实清单）

1. **真机出声未验收**：全部验证止于容器内模块与发送链；63:d4 设备上的实际播报（天气 / 天气追问 / 综合新闻）需 Codex 开串口后由用户实测。
2. 天气与新闻**当前均未在真机上被唤醒过**；本条输入同时含新闻与天气时按「先匹配（新闻）」处理，不承诺一次执行两个工具。
3. 共享世代依赖 `patches/aitoy_lighting.py:287-289` 的 `invalidate_lighting_reply`；若该补丁回滚，语义退化为 sentence_id 比较。
4. 新闻侧未做「模块路径覆盖开关」的旧版反向对照（天气侧做过，16 条 3 通过 13 失败）；新闻以包内单测 101 + 集成 92 + 容器探针 71 作为替代证据。
5. 探针只覆盖模块在自己路径上的行为；未覆盖 LLM 兜底闲聊、TTS 引擎侧真实合成质量、网络真实 RTT 对打断窗口的影响。
6. 未做流量/成本影响评估；两条路由均在 intent 之前命中，命中时不再进入 LLM。

## 8. 后续动作

- 回报用户 → Codex 开串口 → 用户真机实测（少量：广州天气、天气追问、综合新闻；同一句里既有天气又有新闻属边界，不要求一次两个）。
- 若真机出现异常：先按 §5 回滚，再把 `docker logs` 片段与探针证据一并回传。
- 音乐包**不在本次部署范围内**（三缺陷修订后单独审、单独部署）。
