# 音乐第五轮：阶段A→B 执行报告 + 凭据实测（2026-10-14）

**一句话**：阶段A（模块/挂载/hook，开关=0）与阶段B（装凭据、开开关、只重建 voice）**都已落地并只读复核通过**；
发送结构探针 39/0、ffmpeg 探针 11/0、阶段A 隔离探针 23/0 全绿；凭据**鉴权通过且真实取回曲目**，
但实测到**上游间歇性空集**（同参数分钟级内 2 条↔0 条交替），并据此定位到一处对试听**不致命但会收窄随机范围**的模块行为。
真机试听**尚未进行**（等 Codex 开串口）。

## 1. 已执行（授权依据：用户 m02463「阶段A通过后直接B」）

| 环节 | 结果 | 关键 sha / 证据 |
| --- | --- | --- |
| 阶段A 安装 | 模块 2754affa…、hook 45652540…、compose 776bb676…；`AITOY_MUSIC=0`；只 force-recreate voice；healthy | 备份 `/opt/xiaozhi/backup/music-r5-20261014-133116/`（hook ffc624e0… / compose 233ca922… / env ab77a0fd… + logs） |
| 阶段A 探针 | `probe-stage-a-isolation.py` **23 checks / 0 FAIL**；真绑定、调用顺序 lighting→local_route→news→city_weather→music→intent、关闭态零副作用 | 本地 `probe-stage-a-isolation.py`（sha 7393280f…） |
| ffmpeg 探针 | `probe-ffmpeg-music.py` **11 checks / 0 FAIL**；30 s 硬夹、24k/16k 单声道、取消后进程归零 | 本地 `probe-ffmpeg-music.py`（sha 82c7ccc6…） |
| 凭据安装 | `/opt/xiaozhi/.env` 470 B → 503 B（11 行 9 键），root:root 600，sha 1a40e98a…；安装器留档 `.env.before-music-secret-20261014-133620` | `_install_jamendo_secret.sh`（stdin 读，**凭据不进命令行/日志**） |
| 阶段B 启用 | `.env` → 587 B（14 行），sha **12bfa0fc…**；`AITOY_MUSIC=1`、`AITOY_MUSIC_AGENT=ag_rabbit_r26_zh`、`AITOY_MUSIC_LICENSE_ALLOW=by,by-sa`；只重建 voice；healthy | 备份 `/opt/xiaozhi/backup/music-r5-20261014-133635/env.before-enable` |
| 阶段B 只读复核 | 容器内开关/非密参数就位、`jamendo_key_present=yes len=8`、模块可导入且 `enabled()` 真值；宿主=容器 sha 一致；邻居 news 74a58446…/weather d29a05b5…/lighting 8f6be13e…/local_route 8bb75f43… 未变；真实数据面仍为空 | `_stgB_verify.sh`（c985b9de…） |
| 发送结构探针 | `probe-stage-b-structure.py` **39 checks / 0 FAIL**：DTO 顺序 first/action→middle/text→middle/file→last/action、ReplyLimitedQueue 已装、FILE 未被截断、wav 24000 Hz 单声道 30.00 s、台账 1 行 `delivered=True license=by-sa range_basis=default_cold_start`、raw 已删/交付 wav 留给框架、stale 与 cancel 两路无残留且不落账 | `probe-stage-b-structure.py`（0652f172…） |
| 凭据实测 | **12 次免费只读 GET**：全部 success/code=0；6 次非空（含 CC BY 曲目过许可门）；**6 次空集** ⇒ 凭据有效、上游间歇性空集 | `evidence/credcheck-jamendo-20261015.txt` |

- **只重建 voice**：web/redis/db 全程未重建（复核时 web Up 19 h、redis/db Up 3 d）。
- 一次传输如实记录：阶段B 那次 ssh 回传在 `ENV_SHA_AFTER_ENABLE=12bfa0f` 处被截断，脚本尾部状态没收到 ⇒
  所有结论都以随后**独立只读复核**为准（不是以被截断的输出为准）。

## 2. 本次发现的两点（都需要你知道）

1. **上游间歇性空集**（详见 `evidence/credcheck-jamendo-20261015.txt` §1–§2）：
   同参数 40 秒内 2 条↔0 条交替，`status=success code=0`、无错误信息；机制未定位，**不宣称**与限流/配额有关。
2. **空页会污染采样范围推断**（模块 `candidate/aitoy_music_route.py:749-758` + `:778-780` + `:746-748`）：
   `offset=0` 的空页会写 `lowest_empty_offset=0`，`sampling_range` 随即把上界夹到 1（采样范围塌成 **[0,1]**），
   且该误判**不会被后来的成功页清除**（作废条件 `offset < 0` 永不成立），直到容器重启。
   → 影响：随机候选面变窄、台账 `range_basis` 变成 `empty_narrowed`；**不会**让点播必然失败（offset 0/1 本身有曲目）。
   → 三条一行级可选改动见证据文件 §3；**模块当前冻结在 2754affa…，未经你同意我不会改**。

## 3. 未验收（不得声称已完成）

真实板端出声、30 秒收住、播放期语音「停止播放」的收音/打断、聆听态恢复、
与现役 `play_music` 的 Intent 双抢答、多设备并发节流、真机上的真实 TTS 播放链路。

## 4. 下一步（交 Codex 开串口，用户试听）

1. 由 Codex 开串口并给口令；**≤2 首真实样本**，每首 ≤3 次 API 页查询；期间云侧只读对账、不重建。
2. 建议口令：**「我想听点轻快的音乐」**（本轮实测该句式 → `mood=轻快` → `tags=happy`，首选候选是 CC BY 的 1204669，
   能过 `by,by-sa` 许可门）。次选「我想听点安静的音乐」（`tags=chillout`，首选 26737 CC BY-SA）。
3. 逐项记录：ASR 原话 → music 命中 → 台账里的标签/offset/真实请求数/range_basis → 候选 id 与许可 → 下载与转码 →
   FILE/FIRST/LAST → 耳听 → 停止与恢复聊天。**若撞上本轮记录的空集，如实记 `reason=no_result`，不要重试刷结果。**
4. 排障注意：容器日志里模块行**没有被插值**（打印的是 `%r`/`%s` 模板），细节要看**台账**而不是容器日志。

## 5. 回滚口径（不变）

恢复 `/opt/xiaozhi/backup/music-r5-20261014-133116` 的 hook/compose/env（+ 阶段B 的 `.env.before-enable`），
**只重建 voice**；新增模块先留档、撤挂载后才可移除；**不得拿候选 PREV 音乐模块当现役恢复**；不删数据卷、不清台账。
软关（`AITOY_MUSIC=0`）同样必须重建 voice 才生效。回滚脚本：`_rollback_music_r5.sh`（f75fa1b0…）。

## 6. 清单修正说明

旧 `SHA256SUMS.txt` 里 `_deploy_music_r5.sh` 记的是 v1 的 561cf856…，而实际部署用的是打过闸门补丁的 v3
（本地与远端同为 **5f167240c564c9fc41b887fa2a7292e0b2edbf1e8c8836dde9727856dfea5d38**，远端 `bash -n` SYNTAX_OK）。
本次重建清单时已按 v3 更正，并把阶段A/B 的探针与凭据脚本一并入表。
