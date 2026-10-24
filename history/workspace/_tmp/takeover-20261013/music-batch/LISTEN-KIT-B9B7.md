# LISTEN-KIT-B9B7 —— 试听期「云侧只读取证」套件 + 应有话术对照

日期：2026-10-16（脚本与自测证据均已入树）
对应单：`DEPLOY-B9B7.md` §6（集中试听）、`RECORD-LISTEN-B9B7.md`、`OPERATE-B6.md` §1 第 ⑧ 条
状态：**未执行部署**（本单只备件）；生产现为「B9 核心两件已上 + 路由仍 R12-FINAL `96ddf454…`」

## §0 这份东西解决什么

OPERATE-B6 §1 第 ⑧ 条要求「云侧只读对账」，此前只有口径、没有工具；同时本轮实测到一个**会让 ⑧ 条落空的坑**：

- 本容器 `docker logs` 里**看不到 loguru 的 INFO**——全时段只有 78 行，62 行是 `print()` 出来的 `[aitoy-mtrim]`；按老办法 `grep docker logs` 会一无所获。
- 模块日志实际由 `config/logger.py:setup_logging()` 写两个 sink：控制台 + 文件；`log_level=INFO`，文件 = 容器内 `/opt/xiaozhi-esp32-server/tmp/server.log`（rotation 10 MB / retention 30 天）。该文件在**容器重建时清空**（`tmp` 不是 volume）——启动时刻实测 00:34:29（本地时间）。
- `tmp/server.log` 里能看到 INFO 与 WARNING；**DEBUG 不落盘**，所以「音频发送完成 / 音频发送循环已停止 / 已取消音频发送任务」这类行**不能**当试听证据。

⇒ 本套件把 ⑧ 条做成一条命令：记时间戳 → 取快照 → 出「该时段关键日志 + 台账增量」。全程只读生产（唯一写入是 `/tmp/final-deploy/listen-marks/` 下的时间戳）。

## §1 交付件

| 件 | 路径 | 字节 | 行 | sha256 |
| --- | --- | --- | --- | --- |
| 取证脚本 | `tasks/_host_listen_evidence.sh` | 8279 | 181 | `4a856e508f854eb2485b9b252010707f1e6251a982414448f753c7de3c857f19` |
| 自测证据 | `evidence/final-deploy/listen-kit-selftest.txt` | 2883 | 63 | `f4c1f35acfaa726035390e71595dfc6b0c461aee4d74110d7ecb217e8e3b34a4` |

服务端就位：`/tmp/final-deploy/_host_listen_evidence.sh`（sha 与上表一致，已在主机上实跑）。

## §2 前置（30 秒；第 1–2 条只读、窗口前跑一遍，第 3 条**部署后**跑且**非只读**）

```bash
# 1) 容器本地时间（日志时间戳口径 = 本地时间 UTC+8，不是 UTC）
sudo -n docker exec xiaozhi-esp32-server date '+%Y-%m-%d %H:%M:%S'
# 2) 日志文件确实可读、且含 INFO
sudo -n docker exec xiaozhi-esp32-server tail -3 /opt/xiaozhi-esp32-server/tmp/server.log
# 3) 健康 + 三件 sha + import 探针 + 两个套件（**部署后**跑，期望 POSTDEPLOY_OK verdict=DEPLOYED_B9B7）
#    这条不是只读：脚本只在**容器内** /tmp 下重建 postdeploy-check 目录并 docker cp 套件进去跑
#    （tasks/_host_post_deploy_check.sh:90-97 / :116-139），宿主文件与 compose 不动。
sudo -n bash /tmp/final-deploy/_host_post_deploy_check.sh --expect-deployed
```

## §3 用法（四个子命令）

```bash
S=/tmp/final-deploy/_host_listen_evidence.sh
# 每个设备动作**之前**记一次时间戳（label 自取，建议 step1 step2 …）
sudo -n bash $S mark step1
# 快照：健康 / 三件 sha（宿主+容器）/ 台账行数+末三条 / 音乐目录 / ffmpeg 残留
sudo -n bash $S snap step1
# 时段报告：从 step1 到 now 的关键日志 + 台账增量（也可 report step1 step2 卡窗口）
sudo -n bash $S report step1
# snap + report 一起跑
sudo -n bash $S all step1
```

输出锚点（照抄进记录表）：`LISTEN_MARK` / `LISTEN_SNAP … LISTEN_SNAP_DONE` / `LISTEN_REPORT … LISTEN_REPORT_DONE`；报告里 `SERVERLOG_WINDOW lines=N` 是窗口内行数（N=0 说明该时段真没动作，不是脚本坏了）。

## §4 自测实证（已在生产主机跑过，证据见 §1 表）

- `report boot`（人为把时间戳设到容器启动 00:34:20）→ `SERVERLOG_WINDOW lines=11`（正好是启动日志 11 行）；同一脚本 `report t2`（零宽窗口）→ `lines=0` ⇒ 窗口过滤真的在生效，不是恒真/恒假。
- `LOG_FILES /opt/xiaozhi-esp32-server/tmp/server.log`；`SERVERLOG_TAIL5` 打印文件末 5 行（证明读得到）。
- 六个 `MARK[…]=0`（当时确无音乐活动，属正常）；`LEDGER lines=9 bytes=18140 … LEDGER_N 9`；`MUSDIR count=0 du=4.0K`；`RESIDUAL_FFMPEG 0`；`HEALTH status=running health=healthy restarts=0`。
- `EXPECT_STATE core=B9 route=other shas=host_eq_cont` = 窗口前现状（核心两件已上、路由仍 R12-FINAL）。

## §5 日志标记表（脚本 `MARK_RE` 的口径）

| 标记 | 来源 | 级别 | 说明 |
| --- | --- | --- | --- |
| `本轮已被取代，不再等待旧句子音频: <旧sid> -> <新sid>` | B9 核心补丁 `sendAudioHandle.B9-CORE.py:99` | INFO | **B9-2/B9-3 的关键证据**：上一句 LAST 的等待被取代时立刻放行 |
| `在途音频批次已作废 reason=superseded dropped=<N> sending=True` | B9 核心补丁 `audioRateController.B9-CORE.py:66` | INFO | 旧代在途批次被丢弃，`dropped` = 当时队列里的包数 |
| `发送第一段语音: <text>` | 上游 `sendAudioHandle.py:29` | INFO | 某句 FIRST 真的发出（可用于对齐「引导语上屏」时刻） |
| `发送音频消息: <SentenceType>, <text>` | 上游 `sendAudioHandle.py:50` | INFO | 每句收尾（含 LAST）经过共享发送层的记录 |
| `[aitoy music] …`（68 处 INFO/WARNING） | B7 音乐路由模块 | INFO/WARNING | 见 §8 的逐条指向；含 `purged released audio`(:3046)、`intro subtitle confirmed before delivery`(:3132)、`intro subtitle NOT confirmed … music will be withheld`(:3124)、`settle watchdog: device stop confirmed`(:2988)、`pause … offset_ms=`(:5019)、`resume …` |
| ⛔ 查不到：`等待音频发送完成，队列中还有 N 个包` / `音频发送完成` / `音频发送任务被取消` / `音频发送循环已停止` / `已取消音频发送任务` | 同一批文件 | DEBUG | `log_level=INFO` ⇒ 不落盘；**不要**在报告里引用这些串 |

## §6 台账字段（B7 对账用；`AITOY_MUSIC_LEDGER=/opt/xiaozhi-esp32-server/data/aitoy_music_ledger.jsonl`）

| 字段 | 看什么 |
| --- | --- |
| `ts` | 该次点歌时刻（脚本按本地时间打印） |
| `name` / `artist` / `track_id` / `shareurl` | 选到了哪首（第 ⑥ 条要 5 种风格各不相同，看这几列） |
| `fetch_query` / `mood` / `genre` | 听懂的点播词 |
| `license_ccurl` / `audiodownload_allowed` | 许可与可下载（本批 `AITOY_MUSIC_LICENSE_ALLOW=by,by-sa`） |
| `gain` | 必须恒为 0.25（边界：gain 不动） |
| `timings_ms.{probe,download,transcode,ready}` | 时延（`ready` = 引导语入队到 wav 就绪） |
| `delivered` | 是否真的交付（false ⇒ 结合日志看失败句） |
| `sentence_id` | 本回合 sid（与日志里的 sid 对齐） |
| `temp_file` | 母本路径（暂停时应保留、彻底停止后目录应回到空） |

## §7 应有话术对照表（B7 候选原文，行号 = 已部署文件同一字节）

| 场景 | 常量 | 原文 |
| --- | --- | --- |
| 开始找歌（心情） | `LOADING_ZH` :273 | 正在给你找{mood}的音乐，大概十几到二十几秒，好了就放。 |
| 开始找歌（曲风） | `LOADING_GENRE_ZH` :274 | 正在给你找{genre}风格的音乐，大概十几到二十几秒，好了就放。 |
| 慢 | `SLOW_ZH` :276 | 这次加载有点慢，还在准备。 |
| 没找到 | `NO_RESULT_ZH` :278 | 这次没找到合适的，换个说法再点一次。 |
| 放不了 | `FAIL_ZH` :279 | 音乐这次放不了。 |
| 已停 | `STOPPED_ZH` :280 | 已经停了。 |
| 暂停 | `PAUSED_ZH` :283 | 先停在这儿了。想接着听就说「继续放」。 |
| 继续 | `RESUMING_ZH` :284 | 接着放。 |
| 续播点丢了 | `RESUME_GONE_ZH` :285 | 刚才那首的音频已经不在了，想听什么直接说。 |
| 没有可续的 | `RESUME_ZH` :307 | 现在没有可以接着放的曲子，想听什么直接说。 |
| 送达失败 | `RELEASE_TIMEOUT_ZH` :288 | 音乐没能送到设备上，先停下了。 |
| 收尾失败 | `SETTLE_TIMEOUT_ZH` :291 | 这次收尾没成功，先停下了。 |
| 引导语没上屏 | `INTRO_LATE_ZH` :294 | 开场的话没送到设备上，这次先不放音乐了。 |
| 风格没有 | `UNKNOWN_GENRE_ZH` :309 | 这种曲风我这儿没有。 |
| 心情没有 | `UNKNOWN_MOOD_ZH` :308 | 这种心情的曲子我这儿没有。 |
| 最近都放过 | `ALL_RECENT_ZH` :297 | 这些最近都放过了，想听别的再跟我说。 |
| 都放不了 | `NO_PLAYABLE_ZH` :296 | 找到的曲子都放不了，换一首试试。 |

## §8 逐条指向（记录表里每条该跑什么、看什么）

| 条 | 命令 | 看什么 |
| --- | --- | --- |
| ① 首点歌 | `all t1` | 台账 N +1、`delivered=true`、`timings_ms.ready` |
| ② 紧接着第二首 | `all t2` | 台账再 +1；**B9 关键行** `本轮已被取代` + `在途音频批次已作废` |
| ③ 整曲自然结束 | `report t3` | `[aitoy music] settle watchdog: device stop confirmed … after_ms=`；MUSDIR 回 0 |
| ④ 暂停/继续 | `all t4` | `pause … offset_ms=` / `resume …`；暂停期间 MUSDIR 里有母本 |
| ⑤ 换两首+停止+聊天 | `all t5` | 每次换歌各一条 `本轮已被取代`；停止后台账不再增、MUSDIR 归零 |
| ⑥ ≥5 风格 | `snap t6` | 台账 `mood/genre/name` 逐条不同、无空头承诺（对 §7 话术） |
| ⑦ 抄录话术 | — | 与 §7 表逐字比对 |
| ⑧ 云侧只读对账 | 本套件 | 台账/许可/时延/残留（`RESIDUAL_FFMPEG 0`） |
| ⑨ 播放中口令三连 | `all t9` | 三句各自触发的 `pause`/`resume`/换歌日志；时延人工记 |
| B9-1 引导语快 | `report t2` | `intro subtitle confirmed before delivery sid=… waited=…s`（修复前 PUT→GET 9.095 s） |
| B9-2 旧曲立即停 | `report t2` | `在途音频批次已作废 reason=superseded dropped=<N>`（N=当时在途包数） |
| B9-3 新曲不排队 | `report t2` | 上两条的本地时间戳与 `发送第一段语音` 的时间差 |
| B9-4 普通问答/打断回归 | `all t10` | `发送第一段语音` / `发送音频消息: …` 序列正常；普通对话里偶现 `本轮已被取代` 属正常（= 上一句收尾期间又开了新回合），但不应伴随旧音乐继续下发 |
| B7-1 暂停保留续播点 | `all t4` | `pause agent=… offset_ms=`；母本仍在 MUSDIR |
| B7-2 显式停止丢点 | `all t5` | 停止句后 MUSDIR 归零；此后说「继续」应得 `RESUME_ZH` 或 `RESUME_GONE_ZH`（按是否落盘），不得接旧曲 |
| B7-3 三句不劫持 | `all t3` | 音乐句不得进普通对话分支（台账不增、无交付日志） |

## §9 时间口径与边界

- **时间口径**：日志与台账显示的是**容器本地时间 (+8)**；`docker logs -t` 是 UTC。记录表里一律写本地时间，并在同一分钟记下 `LISTEN_MARK` 的 `local=` 值。
- **日志寿命**：`tmp/server.log` 在容器重建时清空（`gate@ 与 `apply@ 都会重建 voice 容器）⇒ 试听必须安排在部署之后、且期间不再重建。
- **只读边界**：脚本只做 `docker inspect/logs/exec(cat,sha256sum,ls,stat,python3 读台账)`；不写任何生产文件、不改配置、不重启。
- **证据边界**：云侧只到「日志行 + 台账字段 + WS 层计数」；**设备何时出声**只能由试听记录回答（沿用 OPERATE-B6 §4 口径）。
- 若 `report` 里 `SERVERLOG_WINDOW lines=0` 而设备确实动作过 ⇒ 先查 §2 第 1/2 条（容器是否被重建、时间是否对得上），再查该动作是否真的走到了音乐模块。
