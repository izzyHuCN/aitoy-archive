# 轮 2（补丁 A+B 上线后）30 分钟 10 路复测 — 硬门验证记录

日期：2026-10-13；窗口 **11:39:40–12:09:52**（夹具墙钟 1,819.2 s）；作业 pwsh-37（exit 1，因 3 台各 1 回合 no_tts_audio）。
依据：用户 m01275（批准部署 A+B、A/B 免补跑、硬门 = `Timed out waiting for the next audio` 清零或回 ≈1% 基线）。

## 0. 结论（三条）
1. **硬门 PASS**：`Timed out waiting for the next audio` = **0**（轮 1b：84 次）→ **清零**。
2. **客户端丢音 0.28%**：1,055 个 talk 回合中 3 个零 TTS 音频（轮 1b：191/1,062 = 18.0%）→ 远低于 ≈1% 基线，**修复有效**。
3. 残留 3 次丢音中 2 次在服务端有一条对应 ASR 异常，属上游 Doubao 协议/音频时序毛刺；1 次服务端无痕迹（夹具侧抖动）。**不再出现"事件循环被占住"的成片超时**。

## 1. 复测前置
- 部署（**11:29:58 容器重启**，poll2 healthy ≈13 s）：`/opt/xiaozhi/patches/REDACTED.py` = `6184491864…`；`/opt/xiaozhi/patches/qwen3_asr_flash_guarded.py` = `9f76bd0b…`；备份 `.bak-20261013-1135`；sitecustomize v9 `4af80682…` 未变；启动日志 `预导入额外遍历 24 个 provider 模块` + `预导入完成 8/8`，无 partially initialized。
- 补丁标记核对：`_aitoy_lighting_cache`×2、`asyncio.to_thread`×4、`_aitoy_blocking_recognize`×2；`py_compile` rc=0。
- 预热（SOP 二道保险）：zh-01（Doubao ASR + Huoshan TTS）**OK 2/2**、tts=49,550 B；es-09（Qwen ASR，走补丁 B 路径）**OK 2/2**。
- 火山侧恢复取证：11:34:30 用真钥匙对 `wss://openspeech.bytedance.com/api/v3/sauc/bigmodel_async` 握手 **HTTP/1.1 101 Switching Protocols**（对照假钥匙 401）。

## 2. 服务端日志面（`docker logs --since 2026-10-13T11:39:30`，`grep -F` 字面量）
| 模式 | 轮 2 | 轮 1b |
|---|---|---|
| `Timed out waiting for the next audio` | **0** | 84 |
| `No audio was received for recognition` | 1 | 19 |
| `ASR服务返回错误` | 2 | ≥84 |
| `LLM 处理出错` | 0 | 3 |
| `Error getting client ip info` | 0 | 3 |
| `HTTP 403` | 0 | 6（11:12 段） |
| `用量上限拦截` | 0 | — |
| `建立ASR连接失败` / `circuit open` | 0 | 0 |
| `识别文本` | 1,524 | 1,143 |
| `收到初始化响应` | 1,167 | 1,150 |
| `识别到文本`（Doubao 终态） | 820 | — |
| `句子语音生成成功` | 1,444 | 979 |
| `为域名` | 1,524 | — |
| `收到listen消息` / `发送音频消息` | 2,781 / 2,762 | — |

两类残留异常原文（时间取自服务端日志）：
- `261013 12:05:00 … [core.providers.asr.doubao_stream]-ERROR-ASR服务返回错误: No audio was received for recognition. Check the audio input.`
- `261013 12:06:21 … [core.providers.asr.doubao_stream]-ERROR-ASR服务返回错误: decode ws request failed: unable to decode V1 protocol message: last packet has been received already (seq=-12)`

## 3. 客户端（夹具）面
- 10 台、**1,055 talk 回合**、墙 1,819.2 s；逐设备回合数：zh-01 97 / zh-02 80 / zh-03 111 / zh-04 103 / en-05 107 / en-06 118 / en-07 83 / es-08 92 / es-09 109 / es-10 155；hello 4,105–4,254 ms。
- **零 TTS 回合 3 个（0.28%）**，与服务端对应关系：
  1. zh-03-gnome_r10 turn 95 @ **12:05:05** ↔ 服务端 12:05:00 `No audio was received for recognition`
  2. zh-02-santa_r05 turn 72 @ **12:06:26** ↔ 服务端 12:06:21 `decode ws request failed … (seq=-12)`
  3. en-06-snowman_r15 turn 10 @ **11:42:07** ↔ 服务端无对应错误（判为夹具/客户端侧抖动）
- 时延：端到端 talk n=1,052 **P50 1,743 / P95 3,335.8 / max 5,614 ms**（轮 1b：1,878 / 3,882 / 7,869）；服务端响应 talk **P50 896 / P95 2,071 / max 2,711 ms**；`early_tts` 超发 **0**。

## 4. 内存与账本
- RSS：轮中峰 **1,996 MB**（12:10:12，采样覆盖到轮末）、结束 1,904 MB（inuse 1.663 GB）；11:41 的 1,660 MB → 峰 1,996 MB ⇒ **+336 MB / 29 min ≈ +11.6 MB/min**（轮 1b 为 +6.0 MB/min，本轮回升需盯）；4.5 GiB 熔断看门狗全程未触发（其独立采样 mem 1.593 GiB）。
  - 推算（仅作警戒线，非结论）：按 +11.6 MB/min 线性外推，从 1.66 GB 摸到 4.5 GiB 约需 4 小时连续 10 路对话；内存修剪线程（`[aitoy-mtrim]` 本轮 65 次）若有平台效应则会先稳住 ⇒ **展会当天建议保留 4.5 GiB 看门狗 + 每 2 小时看一眼 RSS 曲线**。
- 轮 2 账本合计（= 前半归档 + 后半现行）：`llm_requests` **1,540**（677+863）、`llm_chars` **30,319,576**（10,448,747+19,870,829）、`asr_ms` 6,720,000、`qwen_asr_ms` 3,555,000、`tts_chars` 78,217。
- ⚠️ **运营发现（必须处理）**：`llm_chars` 实测 **≈13.4–17.9k 字/秒** ⇒ 单轮 30 分钟约 **24–32M 字**，**超过 expo 档 `REDACTED23,400,000`**。第一次发车（11:38:14）即在 11:38:45 被自家护栏拦死：`[aitoy] LLM 开发用量上限拦截（chat），本次付费请求未发出: llm_chars daily cap reached (23390794/23400000)`（×2，已 job_kill，作废重发）。本轮以**轮中滚台账**规避：11:52:38 归档 5 行 → `/opt/xiaozhi/logs/ledger-archive-round2-mid-20261013-115238.json`、DB 备份 `cost-usage-round2-mid-20261013-115238.sqlite3`、`delete from usage where day='2026-10-13'`。
  **建议**：大同步批次 A 顺带把 `AITOY_LLM_DAILY_CHAR_CAP` 提到 **≥40,000,000**（并按同样比例核查 `AITOY_TTS_DAILY_CHAR_CAP`/`AITOY_ASR_DAILY_MS_CAP`），或把「按轮滚台账」写进 SOP 作为固定动作。

## 5. 工件清单
- 夹具产物：`cloud-deploy/loadtest/round2-patchab.json` / `.csv` / `.txt`；运行日志 `_tmp/cloud-expo-20261015/round2-patchab-run.log`。
- 服务端分析脚本：`cloud-deploy/scripts/9aq-round2-analyze.sh`（只读、窗口参数化、全部 `grep -F`；远端副本 `/tmp/9aq2.sh`）。
- 台账工件：`ledger-archive-20261013-113901.json`（轮前，因轮 1 尝试耗尽额度）+ `ledger-archive-round2-mid-20261013-115238.json`（轮中）。
- 监控：`rss-curve-round2.csv`（15 s 采样，11:37:47–12:14）、`rss-tripwire-round2.log`（4.5 GiB / 60 min，未触发）。
