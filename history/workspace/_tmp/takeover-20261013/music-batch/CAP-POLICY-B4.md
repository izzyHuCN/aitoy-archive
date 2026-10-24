# 上限策略（B4 整曲口径：30 s → 默认 300 s / 硬上限 600 s）

- 日期：2026-10-16（Asia/Shanghai）。对应 objective ⑥「完整播放（30s 上限变更，出上限策略）」里**上限策略**这一项。
- 批次：B4 = 大项 4/5（完整播放 + 暂停/续播）；现行冻结候选 = `code/aitoy_music_route.B7-PAUSE.py` sha256 `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef`（271171 B / 5192 行 / LF，未部署）。
- 性质：**策略文件**——不改任何交付件、不入 `SHA256SUMS-B9B7.txt` 交付面、不上传 `/tmp/final-deploy/` 暂存面、不碰生产。文中行号一律指上述冻结候选。

## 0 一句话

30 s 是**设计上限、不是硬件限制**（`CHANGES-B4.md:78-79`）：默认改 300 s（覆盖常见曲长）、硬上限 600 s；
想回到旧行为不需要改代码，一条 env 就够（`AITOY_MUSIC_MAX_SECONDS=30`）；真正的代价是「下载超时」这条腿
没有跟着曲长缩放（§4 缺口 1），以及超长曲的截断在台账里没有独立字段（§4 缺口 2）。

## 1 生效口径（候选行号）

| 项 | 值 | 行 | 说明 |
| --- | --- | --- | --- |
| 默认单曲时长 | 300 s | :210 | `DEFAULT_MAX_SECONDS` |
| 硬上限 | 600 s | :211 | `HARD_MAX_SECONDS`：任何配置都调不上去 |
| 夹取 | `max(1.0, min(v, 600))` | :4833-4838 | `max_seconds()`；非法/空/NaN → 回落默认值 |
| ffmpeg 截断点 | `"-t", str(int(max(1, min(seconds, 600))))` | :1889 | 超长曲照此截断 |
| 单曲下载字节上限 | 16 MiB | :216 | `MAX_DOWNLOAD_BYTES`（300 s / 128 kbps 实测 4.8 MB） |
| 下载超时 | **12.0 s 扁平** | :214 / :4699 | `DEFAULT_DOWNLOAD_TIMEOUT`；外层 `+1.0` = 13.0 s |
| 交付段长 | 6.0 s（env 2..30） | :4013-:4015 / :4038 | 6 s = 100 帧 @60 ms |
| 预取段数 | 2（env 1..8） | :4016-:4017 / :4043 | 在途音频上限 = 段长 × 预取 = 12 s |
| 暂停点有效期 | 600 s（env 0..3600） | :4018-:4019 / :4048 | 超时或母本丢失 = 如实说「没有可以接着放的」 |
| 音频增益 | 0.25（env 0..1，只许衰减） | :262-:264 / :4841- | 本批边界：**不动** |

## 2 旋钮矩阵

### 2.1 上限/节奏相关（真机试听只用这三条）

| env | 默认 | 范围 | 改什么 | 何时用 |
| --- | --- | --- | --- | --- |
| `AITOY_MUSIC_MAX_SECONDS` | 300 | [1, 600] | 单曲时长上限（截断点） | 想对照旧行为填 30；想更长填 ≤600 |
| `AITOY_MUSIC_SEGMENT_SECONDS` | 6.0 | [2, 30] | 交付段长（越短开播越早、段边界越多） | 排查段边界停顿 |
| `AITOY_MUSIC_PREFETCH_SEGMENTS` | 2 | [1, 8] | 提前入队段数（在途播放缓冲） | 网络抖动导致边界停顿 → 调大 |

### 2.2 其余旋钮（本轮不动，备查）

| env | 默认 | 范围 |
| --- | --- | --- |
| `AITOY_MUSIC_RESUME_TTL` | 600 | [0, 3600]（0 = 立刻失效） |
| `AITOY_MUSIC_EMPTY_RETRY` | 2 | [0, 3]（0 = 关闭，行为回 R12-FINAL） |
| `AITOY_MUSIC_GAIN` | 0.25 | [0, 1]（>1 夹 1.0，不放大） |
| `AITOY_MUSIC_CACHE_TTL` | 600 | [600, 900]（元数据缓存；音频直链永不缓存） |
| `AITOY_MUSIC_PAGE_LIMIT` | 20 | ≤200 |
| `AITOY_MUSIC_MAX_PROBE` | 3 | ≤5（每首歌最多几次 HTTP） |
| `AITOY_MUSIC_RECENT_AVOID` | 5 | ≤20（换一首避开最近 N 首） |
| `AITOY_MUSIC_MIN_INTERVAL` | 5.0 | 进程级最小调用间隔（自测用） |
| `AITOY_MUSIC_FETCH_TIMEOUT` | 6.0 | 探测请求超时 |
| `AITOY_MUSIC_DOWNLOAD_TIMEOUT` | 12.0 | **声明但从未被读**（见 §4 缺口 1） |
| `AITOY_MUSIC_TAIL_FIRST_FRAME_BOUND` | 5.0 | [?, 30.0] 等「首帧真的下发」的上界（:4028-:4030） |
| 总开关/身份/落盘 | `AITOY_MUSIC`、`AITOY_MUSIC_AGENT`、`AITOY_JAMENDO_CLIENT_ID`、`AITOY_MUSIC_LEDGER`、`AITOY_MUSIC_DIR` | :185-:189 |
| 版权/严格下载 | `AITOY_MUSIC_LICENSE_ALLOW`（许可白名单，默认空=不过滤）、`AITOY_MUSIC_STRICT_DOWNLOAD`（=1 时缺字段视为不准） | :193-:194 |
| 测试用 | `AITOY_MUSIC_RANDOM_SEED`（固定种子 ⇒ 选曲/offset 可复现） | :200 |

改法（不改代码、不改 compose）：在 voice-server 容器的 env 里加变量或部署时 `-e` 传入。
**试听建议：默认 300 s 起、不做任何 env 改动**，把变量留在「只换路由件」这一件事上。

## 3 成本与容量（实测依据 `evidence/PREFLIGHT-PAUSE-RESUME.md` §5，300 s / 128 kbps 源）

- 源 mp3 300 s = **4,801,140 B**；整曲转 24 kHz 单声道 wav 一次 **256.9 ms**、母本 **14,400,078 B**（`<tts.output_file>/aitoy-music/<track_id>.wav`）。
- 6 s 段 = **288,078 B**（wav 头 78 B + 48,000 B/s）；6 s 段框架解码 **43.9 ms/100 帧**；进程峰值 RSS **65.8 MB**。
- 云端下载 ≈ **4.8 MB/曲**（该数字来自 `PREFLIGHT-PAUSE-RESUME.md` §5 的 128 kbps 假设）；板端下发 ≈ **0.9 MB/曲**（opus 24 kbps）；控制器队列 ≈ 1 段。
- **实测修正（R19，2026-10-16 02:0x，只读探针）**：真实源是 `audioformat=mp31` = **96 kbps**（候选 `:1033`），实测 **12,203 B/秒**
  ⇒ 300 s 源 = **≈3.66 MB**（不是 4.8 MB）、600 s 源 = ≈7.32 MB；实测吞吐 **251.8–370.7 KB/s**（含建连），生产台账 7 行 **220.7–482.6 KB/s**（中位 297.6）。
  取证原文与容量表：`evidence/final-deploy/download-deadline-r19.txt`。
- 段边界空档：预取提前入队时 Δp50 **60.1 ms** / Δmax **61.2 ms**、零空档；让队列排空一次 ⇒ 每个边界多 **88–388 ms** 可听停顿
  （机制 `core/utils/audioRateController.py:59-71`：只在「队列空 + 空档 ≥ 1 帧」重基时钟，空档原样变听感空档）⇒ **预取段数是上限策略的一部分，不是纯性能旋钮**。

## 4 已知缺口与风险（诚实清单）

1. **下载超时没有随曲长缩放**：`:214` 仍是扁平 12.0 s；设计文档 §3.4 曾建议 `max(12, 曲长/4)`，**未实现**；`AITOY_MUSIC_DOWNLOAD_TIMEOUT`（:192）声明了但**从未被读**。
   **实测（R19）**：外层 `wait_for` 把墙钉在 **13.0 s**（与曲长无关）。13.0 s 能搬走的 mp31 音频 = **241 s（220.7 KB/s 最差）／275 s（251.8 KB/s）／325 s（297.6 KB/s 中位）／526 s（482.6 KB/s 最好）**
   ⇒ 名义 300 s 只在 **≥≈275 KB/s** 时才吃满；接近墙的现场数据：今天实测 270 s 曲 3,275,264 B 用了 **12.70 s = 97.7% 的墙**，台账 ROW2（2,793,472 B）11,282 ms（≥86.8%，不含建连）。
   4.8 MB / 12 s ⇒ 需要 ≥ **3.2 Mbit/s** 的持续吞吐，否则整曲下载会超时失败；候选 :272 的注释已把加载话术改成**说区间、不给准数**。
   超时的**形态是可解释的**：`asyncio.TimeoutError` 冒到 `:4811 except Exception` ⇒ 日志 `[aitoy music] play failed: TimeoutError: …` + 用户听到 **`FAIL_ZH`「音乐这次放不了。」**（:279 / :4814），且**不写台账**（`ledger_append` 在 `:4717`）。
   观测手段：试听时从容器 `tmp/server.log` 读 `timings … download_ms=…`（:4551）；若逼近 12 s，记为**本批遗留**（改代码 = 新批次，超出本批冻结范围）。
   解掉它的三种做法（**下一批次**任选其一）：(a) 把已声明的 `AITOY_MUSIC_DOWNLOAD_TIMEOUT`（:192）接进 `wait_for`；(b) 按设计 §3.4 的 `max(12, 曲长/4)` 让墙随曲长缩放；(c) HTTP Range 只取前 N 秒（mp3 需处理 ID3/帧对齐）。
2. **超 600 s 的截断在台账里没有独立字段**：设计 §3.4 说记 `truncated=True`，但 `truncated` 在整个候选里 **0 命中**。间接可见的只有
   `actual_seconds`（:4417，已交付音频时长）、`ended_reason`（:4412 ∈ completed/stopped/paused/superseded/failed）、`segments`/`seg_ms`（:4419-:4420）。
3. **`actual_seconds` 是云端「已交付」时长，不是板端「确认播放」时长**（板端 jitter buffer 未量：云端 5 帧预缓冲 = 300 ms 已实测，板端留白未知）。
4. 母本与段文件落在 `<tts.output_file>` 下（容器 `tmp/` 一类路径）⇒ **容器重建即清空**；不影响交付，但试听取证要在会话前后各抓一次。
5. 版权与带宽边界不变：直链现取、不缓存、不做离线包；许可白名单默认空（`AITOY_MUSIC_LICENSE_ALLOW` 可收紧，**生产实测为 `by,by-sa`**）；`gain` 恒 0.25 不动。
6. **台账/注释里的文案陈旧**：`:4741` 注 与 `:4752-:4753` 的 `timings_note` 仍写「30 秒是音频时长硬上限」，与 `DEFAULT_MAX_SECONDS = 300`（:210）矛盾（该 note **会写进每一行台账**）。纯文本、不影响行为；字节冻结 ⇒ 本批不改，列为下一批次（与本批 ② 同性质）。
7. **部分槽位的可交付产出偏低**：生产 `AITOY_MUSIC_LICENSE_ALLOW=by,by-sa` 下，实测样本里 `folk` 只有 `by-nc-nd`、`instrumental` 只有 `by-nc-nd`/`by-nc-sa` ⇒ 命中标签也可能整页被过滤，用户听到「找到的曲子都放不了，换一首试试。」（`license_filtered_empty` :1665 → `no_playable` :1785/:1802 → `:4676`）。属**已知**现象，不是回归；调词表/白名单 = 改冻结字节，下一批次再说。

## 5 试听时必须落盘的字段与判据

- 台账 `data/aitoy_music_ledger.jsonl`：`actual_seconds` / `ended_reason` / `end_reason_note`…（字段名以候选为准：`ended_reason_note` :4423-:4425）/ `segments` / `seg_ms`。
- 日志 `tmp/server.log`：`timings probe_ms=… download_ms=… transcode_ms=… ready_ms=…`（:4551）。
- 判据：整曲放完应为 `ended_reason=completed` 且 `actual_seconds ≈ min(曲长, max_seconds)`（字段名已核对：`:4412` `"ended_reason"`、`:4423` `"ended_reason_note"`）；出现 `failed` 时先看 `ended_reason_note` 再下结论。
- 追加判据（R19）：若用户听到「音乐这次放不了。」且日志是 `play failed: TimeoutError: …`，先按 §4 缺口 1 判断是否撞了 **13.0 s 下载墙**（长曲 + 当前吞吐）⇒ 解释为**已知限制**，台账里**看不到这一行**（失败在 `ledger_append` 之前）。

## 6 回退路径（三档，从轻到重）

1. **只改时长口径（不改代码）**：`AITOY_MUSIC_MAX_SECONDS=30` ⇒ 回到旧的 30 s 行为（分段交付、暂停/续播仍在）。
2. **只调缓冲**：`AITOY_MUSIC_SEGMENT_SECONDS` / `AITOY_MUSIC_PREFETCH_SEGMENTS` ⇒ 针对段边界停顿。
3. **整体回滚**：`sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback` ⇒ 恢复 R12 路由并做五步复核（口径见 `DEPLOY-B9B7.md` §5）；窗口一键脚本失败时也会自动走到这条路径再报 `AUTO_ROLLBACK_OK`/`AUTO_ROLLBACK_FAILED step=…`。

## 6.1 上窗前的上限档位（可选；一改就得改计划，本轮未做）

现状（R19 只读实测）：生产容器 env 里**没有** `AITOY_MUSIC_MAX_SECONDS`
⇒ B7 一上窗就自动用默认 **300 s**；`max_seconds()` `:4833-:4838` 读 env 并夹在 `[1, 600]`（`HARD_MAX_SECONDS` `:211`；`:5` 头部亦写明「30s -> 默认 300s（env 可调，硬上限 600s）」）。

按实测换算（mp31 96 kbps ≈ **12.2 KB/s** 源字节）与 **13.0 s 下载墙**之比：

| 档位 | 源字节（≈） | 13 s 内需要 | 对照实测吞吐（最差 220.7 / 探针 251.8 / 中位 297.6 KB/s） |
| --- | --- | --- | --- |
| **300 s（默认＝objective 意图）** | 3.66 MB | ≥ **275 KB/s** | 最差档会擦墙；中位档约 1.08× 余量 |
| 240 s | 2.93 MB | ≥ 225 KB/s | 最差档约 1.02× 余量（仍紧） |
| 180 s | 2.20 MB | ≥ 169 KB/s | 最差档约 1.31× 余量（最稳） |

落地方式（**只有一条路线：compose 行**；改 env 必须 `--force-recreate` 才生效——compose `:34` 注释已写明，而加固后的部署路径本来就是 force-recreate）：

1. `/opt/xiaozhi/docker-compose.cloud.yml` 的 env 块（`environment:` `:52`；现有 `AITOY_MUSIC_*` `:67-:71`、`AITOY_JAMENDO_CLIENT_ID` `:72`）在最后一条 `AITOY_MUSIC_*` 行之后加一行
   `      - AITOY_MUSIC_MAX_SECONDS=${AITOY_MUSIC_MAX_SECONDS:-300}`（**64 B**，含换行）；想压档就把行尾默认值改成 `180` / `240`。
   工具：`/tmp/final-deploy/tier-apply.py`（第 31 轮宿主实测：`check` / `set <180|240|300>` / `revert`；证据 `evidence/final-deploy/tier-apply-r31.txt`）。

> **校订（第 35 轮，2026-10-16）——旧第 2 条「往 `/opt/xiaozhi/.env` 写一行」作废，不要用**：
> ① `.env` **不在** `rollback` 的还原范围里（`tasks/_host_final_deploy.sh:212-246 backup_all` / `:248-262 restore_all` 只搬 compose + 三件宿主补丁）⇒ 写进 `.env` 的档位**回滚不会替你撤**；
> ② `.env` 的值**压过** compose 的 `${…:-300}` 默认值（本文件 `:124` 就是这条实测：`.env` 副本加 `=180` 后 `config` 渲染出 `"180"`）⇒ 一旦 `.env` 里有这个键，`tier-apply` 改 compose 默认值就**看不出效果**，而 compose 字节/SHA（12,856 → 13,334 / `94153ebf…`…）**照样全对**，档位记录与生效值会不一致。
> 执行侧口径见 `LISTEN-RUNSHEET-B9B7.md` §2「档位**只写在 compose 行上**」（第 33 轮）；第 31 轮宿主实测 `.env` 587 B、`key_hits=0`（无该键）。

**R21 实测（2026-10-16 02:20 CST：把线上 compose 的只读副本交给交付脚本里逐字抽出的 `compose_ensure` 跑，生产零写入）**：

- 生产 compose（12,792 B / sha `00102cfcd5d207c0440a5a3e94af456f871b4ad6d90e2cb1fbda284f7b799c58`）**没有 `# [17]` 注记**（`# [16]` 1 条、`# [17]` 0 条）⇒ 窗口内 apply 第 2 步会真的插入 5 行注记：12,792 → **13,270 B（+478）**、新 sha `703485def1f8b9f93611c932b6d9f7d04ee7732a716cac28eb2baef1bef0917a`。plan 第 2 步原文即「需要时插入 # [17] 注记」⇒ 预期动作；`rollback` 会还原成 12,792/`00102cfc…`。
- 三条挂载行已在且顺序已是归一形态（route→send→rate）⇒ 除注记外**零挂载改动**；对已含注记的文件再跑 = 字节不变（幂等）。
- 加 env 行后 `docker compose --env-file /opt/xiaozhi/.env -f <副本> config -q` **rc=0**（只有既知 `version` obsolete 警告）；`.env` 未设时渲染 `AITOY_MUSIC_MAX_SECONDS:"300"`、`.env` 副本加 `=180` 后渲染 `"180"` ⇒ 档位开关全程可用。
- 宿主有 `python3`（`/usr/bin/python3`、3.10.12）⇒ `compose_ensure` 可运行（此前只在假台用 shim 验过）。锚点缺失时 `ANCHOR_MISSING` rc=3 且文件未改 ⇒ 部署脚本走 `compose_edit_failed` → `auto_rollback 5`。
- 复核脚本 `_host_post_deploy_check.sh` **全文零 compose/.env 引用** ⇒ 档位编辑不影响 `POSTDEPLOY_OK verdict=DEPLOYED_B9B7`；唯一把关是 preflight `COMPOSE_CONFIG_OK`（`:325`）。

**本批判断**：不动 compose，按默认 **300 s** 上窗（与 objective ⑥ 一致），把「长曲可能撞下载墙」当**已知限制**在执行单里观测（§5 追加判据、执行单 §4 B1）。
要压到 180/240 就必须把那**一行 compose** 纳入计划（在 `go` **之前**做完 + 重跑 `dry`）= **改计划**，须负责人点头；档位编辑不进交付面（compose/.env 不在 `SHA256SUMS-B9B7.txt`，复核脚本也不看它们），但会改变 apply 后的 compose 字节与 `.bak.<ts>` 内容。

原始取证：`evidence/final-deploy/cap-tiers-r19.txt`（4782 B / sha `27c9c381b54e07e24bdee6c544197b69ded4e11bf932e151510ea071e53adefe`）+ `evidence/final-deploy/tier-switch-compose-r21.txt`（R21 真实字节实测，含 `r21/` 审计包）+ `evidence/final-deploy/tier-env-plumbing-r26.txt`（R26 管道实证，含 `r26/` 审计包）。

## 6.2 R26 只读实证：旋钮在部署前是「死键」、部署后才生效

R21 只证明了 compose **渲染出**的档位值会变，没证明它真的改变行为、也没证明部署前后同样有效。R26 把 live 路由件里那支 `def max_seconds()` **原文抠出来执行**，结论：

| 场景 | env 设 180 / 240 / 300 / 600 时 `max_seconds()` 返回 |
| --- | --- |
| 部署前（live `96ddf454…`，`DEFAULT=30` `:174` / `HARD=30` `:175`） | **全部 30.0**（被硬上限夹死 ⇒ 改 `.env`/compose 无任何效果） |
| 部署后（候选 `a4d907e3…`，`DEFAULT=300` `:210` / `HARD=600` `:211`） | **180.0 / 240.0 / 300.0 / 600.0** |

- 两边 `max_seconds()` **函数文本 sha 相同**（239 B / `4f4876d4d9f407a21c191b6977ec190c5300495174ff2ac7c4f32ce9e06ac18e`），env 名 `AITOY_MUSIC_MAX_SECONDS` 两边都在（live `:157` / 候选 `:190`）⇒ 30 → 300 是**常量改动**；一次部署同时把旋钮接通。
- 候选全文**只有一处**调用 `max_seconds()`（`:4707`；live `:3408`），且每次调用现读 env ⇒ 改 env 后 `--force-recreate` 即生效，**不需改代码**。
- 档位 env 写在宿主 compose 行上（`.env` 路线已作废，见 §6.1 校订），不在 `SHA256SUMS-B9B7.txt` 的 37 项里 ⇒ 换 180/240 **零个载荷文件需要重算**。
- 边界值：`0`/负数/`nan`/`-inf` → **1.0 s**（不是回落默认值）；`abc`/`1,5`/空/未设 → 回落默认（部署前 30、部署后 300）；`601`/`9999`/`1e3`/`inf` → 夹到硬上限；`" 240 "` → 240；`240.5` 合法。
- 当前生产事实（只读）：`AITOY_MUSIC=1`（总开关开）、`AITOY_MUSIC*` 容器 5 条 / `.env` 3 条、**无**显式 `AITOY_MUSIC_MAX_SECONDS` 行 ⇒ 上窗后按默认 300 s。

## 6.3 R28 实测：两档的 compose 字节 + 容器内「生效档位」只读探针

R21 那两个数字（12,792 → 13,270）是**按默认档**写的；若点头降档、上窗前先插档位行，那两个数字就全错。R28 用 `r21/` 归档件 + 交付脚本里逐字抽出的 `compose_ensure` 复算，并给出窗口内直接读「生效值」的探针：

| 情形 | apply 前 | apply 后（含 5 行 `# [17]` 注记） | `compose_ensure` 打的 `total_lines=` |
| --- | --- | --- | --- |
| 默认档（= 现生产） | 12,792 B / `00102cfc…` | **13,270 B / `703485de…`** | 211 |
| 已插档位行 | 12,856 B / `0d9a405d…` | **13,334 B / `94153ebf…`** | 212 |

- 档位行逐字 **64 B**（含换行）：`      - AITOY_MUSIC_MAX_SECONDS=${AITOY_MUSIC_MAX_SECONDS:-300}`；插在线上文件最后一条 `AITOY_MUSIC_*` 行（`AITOY_MUSIC_DIR=…`，0 基索引 70）之后、`AITOY_JAMENDO_CLIENT_ID=…` 之前（apply 后成为第 77 行）。12,792 + 64 = 12,856 ✓。
- **`COMPOSE_EDIT mode=insert` 不证明文件被改**：程序里 `changed = True` 无条件置真 ⇒ 内容一字未改也会重写整个文件并打 `mode=insert`；只有字节数/`total_lines` 算数。锚点缺失 ⇒ `ANCHOR_MISSING …` + `sys.exit(3)`（文件不动）⇒ 部署脚本走 `auto_rollback`。
- `backup_all`（`_host_final_deploy.sh:365`）在 `compose_ensure`（`:366`）**之前** ⇒ compose 备份是「改前」那份，`rollback` 会把档位编辑一并原样还原。
- 探针（**只读**，容器内执行）：抠出 `ENV_MAX_SECONDS` / `DEFAULT_MAX_SECONDS` / `HARD_MAX_SECONDS` 三个常量行 + `def max_seconds()` 原文，`exec` 后打印 `MAX_SECONDS_CONSTS` / `MAX_SECONDS_ENV` / `MAX_SECONDS_EFFECTIVE`。**本机 7 例**（对候选）：unset/空 ⇒ `300.0`；`180/240/300/600` ⇒ 原值；`900` ⇒ `600`（被硬上限夹取）；`' 240 '` ⇒ `240.0`；`abc` ⇒ `300`。**宿主实测**（2026-10-16 02:54 / 02:55 CST，上窗前）：`DEFAULT_MAX_SECONDS = 30 | HARD_MAX_SECONDS = 30`、`MAX_SECONDS_ENV None`、`MAX_SECONDS_EFFECTIVE 30.0`（= 旧路由件把上限写死 30 s）；`go` 之后应读成 `300 | 600` + `300.0`（未降档）/`180.0`/`240.0`（已降档）。阴性对照（指向不存在的路径）⇒ `FileNotFoundError` + rc=1、不打任何 `MAX_SECONDS_*` 行。
- 该探针已写进执行单（§0 第 5 条 + §2「档位自证」）。
- 边界：这是**读数**证据——「听感/实际时长」仍按执行单 §4 B1 现场观测。R26 记的函数文本 sha（239 B / `4f4876d4…`）**含行尾换行**；R28 同段文本去尾换行为 238 B / `a4231ca9…`（同一段文本，差一个 `\n`）。
- 原始取证：`evidence/final-deploy/tier-bytes-and-probe-r28.txt`（12,145 B / `bac1676e…`，本地留存，不入交付面）。

## 7 边界声明

本文件是**策略文件**，不是交付件：不改任何代码/脚本/compose、不入 `SHA256SUMS-B9B7.txt` 交付面、不上传 `/tmp/final-deploy/`；
生产未受影响（仍是 R12-FINAL `96ddf454…` / 192341 B；B9 核心两件已部署 = 2026-10-16 00:34:28 CST）；
文中所有行号指冻结候选 `aitoy_music_route.B7-PAUSE.py`（`a4d907e3…` / 271171 B），其它批次行号可能不同。