# README_MUSIC.md — 音乐候选包（只读调研产物，**默认关闭、未部署**）

本目录是「让 AI 桌面玩偶放音乐」这件事的**备料**：一份播放链事实（`DESIGN_MUSIC.md`）、一份默认关闭的候选模块
（`patches/aitoy_music_route.py`）、一套零网络离线自测（`selftest_music.py`）与合成占位夹具（`fixtures/`）。

## 0. 本轮边界（重要的「没做」清单）

- **没有部署、没有改服务器、没有重启任何容器**；没有动 `/opt/xiaozhi/patches/`、没有动 `docker-compose.cloud.yml`。
- **没有联网取音乐**：本目录里所有音频都是脚本合成的正弦音（见 `fixtures/README_FIXTURES.md`），**不是音乐资源包**。
- **没有使用、也没有索要 client_id / client_secret**；模块在缺 `AITOY_JAMENDO_CLIENT_ID` 时**不命中且只写一条日志**，绝不会退回到公共/测试 id。
- 👉 **追加（Lead，2026-10-14）**：用户已提供本账户 `client_id`（保存在工作区外私密文件，**未落盘到任何候选文件/日志**）；Lead 已完成真实只读 API 验证 —— 见 **§9** 与 `evidence/jamendo-api-verify-20261014.txt`。
- **没有注册账号、没有买套餐、没有批量下载曲库**。
- 服务器侧只做了**只读**动作：`ssh` 只读命令 + 免 sudo `docker exec ... ls/cat/grep/head/sed -n/find/nl`。

## 1. 文件清单

| 文件 | 用途 |
|---|---|
| `DESIGN_MUSIC.md` | 播放链事实（文件:行号 + 关键代码行）+ 音乐音频直下发方案 + 候选设计与未验收项 |
| `patches/aitoy_music_route.py` | 候选模块骨架（软开关 `AITOY_MUSIC`，默认关；零第三方新依赖） |
| `selftest_music.py` | 离线自测：零网络 / 零真实 TTS / 零 LLM 调用；期望 `SELFTEST PASS n/n` |
| `fixtures/` | 合成占位音频与合成 Jamendo 报文（含真实的无 key 错误报文 verbatim） |
| `music_route_v3.diff` | PREV（合成基线，见 `RANDOM_SELECTION_DESIGN.md`）→ 现模块的统一 diff；含 round3 情绪映射更新 |
| `RANDOM_SELECTION_DESIGN.md` | 在线随机点播（有界 offset 抽样）的行为设计与边界 | 
| `patches/aitoy_music_route.py.PREV` | 合成基线（**不是**服务器上的真实旧文件；真实文件本机不可恢复，见 `RANDOM_SELECTION_DESIGN.md`） |
| `evidence/` | 真 key 只读证据：鉴权/字段（`jamendo-api-verify-20261014.txt`）、标签语义（`jamendo-calibration-round2-20261014.txt`）、**安静类（`jamendo-calibration-round3-20261014.txt` / `.json`）**；离线证据（`random-selection-offline-evidence-20261014.txt`）；自测原始输出归档（`selftest-run-round3-20261014.txt`，Lead 终检 263/263） |
| `data/` | 运行期台账目录（`aitoy_music_ledger.jsonl`，交付时为空文件、不参与 SHA256SUMS） |
| `SHA256SUMS.txt` | 上述全部文件的 sha256（递归，排除自身与 `__pycache__`） |

> 注（Lead 追加）：`data/aitoy_music_ledger.jsonl` 是**运行期台账**（模块追加写、跑自测也会往里写），**不参与 SHA256SUMS 列表**，交付时为空文件；
> `evidence/sample-ledger-selftest.jsonl` 是**一次自测产出的样例**（sha `701f6856dc256572289b289aee401e6deb37f485c17c6a6694df5fcf19ac9b05`，4 行），
> 每次重跑 `selftest_music.py` 都会重新生成它 —— 引用其 sha 时请注明是哪一次运行。

**SHA256SUMS 的生成口径（本包 2026-10-15 Lead 终检刷新，27 行）**：列出包内全部交付文件（含 `evidence/` 里 round1–round3 的真实校准证据与自测输出归档、`fixtures/`、`patches/`、本 README、`RANDOM_SELECTION_DESIGN.md`、三个可复现脚本 `_mk_prev2.py` / `_mk_diff.py` / `_smoke_prev.py`，以及两份原始自测输出 `_run_plain.txt` / `_run_values.txt`）；**排除** `data/aitoy_music_ledger.jsonl`（运行期台账，交付时保持 0 字节，永不计入哈希）、`SHA256SUMS.txt` 自身（自指）、`__pycache__/`、`_selftest_tmp/`。

复跑口径（与 §1 表一致）：从包根递归取所有文件 → 排除上列的 `data/`、自身、缓存目录 → 按相对路径字典序排序 → 每行写成 `<64 位小写 sha256><两个空格><相对路径>`（UTF-8、LF、行尾无空格）。刷新后请用同一份清单**逐行复核**（读取每个文件重算 sha256 与行内值比对），不要只看文件是否存在。

## 2. 许可 / 作者 / 来源清单格式（上线后每首都必须落账）

- 台账文件：`AITOY_MUSIC_LEDGER`（默认 `data/aitoy_music_ledger.jsonl`，一行一首，追加写、失败不影响播放）。
- 字段（`selftest_music.py` E17-E19 有断言）：

| 字段 | 含义 |
|---|---|
| `ts` | Unix 秒 |
| `source` | 固定 `jamendo` |
| `track_id` / `name` / `artist` | 曲目标识与作者信息（**作者名必须留**） |
| `shareurl` | 公开分享页（署名/回链用） |
| `license_ccurl` | 许可链接（CC 具体条款） |
| `audiodownload_allowed` | Jamendo 返回的下载许可标记原值（**如实记录，不得篡改**；缺字段记 `false`） |
| `mood` | 触发词命中的 mood（**不是** Jamendo tag 原文，映射结果见 DESIGN_MUSIC.md §6） |
| `agent` / `sentence_id` | 哪台设备（agent 维度；**不写设备 MAC**）、哪一轮 |
| `delivered` | 音频是否真的交付到设备（被打断/换歌为 `false`，仍留痕） |
| `temp_file` | 交付用的本地 wav 路径（**不记文件大小**；框架交付后自行删除） |

- 对外展示格式（如果要写在界面/说明书上）：`曲名 — 作者（Jamendo，许可链接）`；`shareurl` 作为回链。
- 格式样本：`evidence/sample-ledger-selftest.jsonl`（离线自测产生的 3 行，曲目是合成占位、`temp_file` 指向 `_selftest_tmp/`，**不是真实播放记录**）。
- 接口证据：`evidence/jamendo-api-verify-20261014.txt`（Lead 于 2026-10-14 真机只读验证：鉴权对照、4 首逐字段、Range 探测、许可判定；凭据未落盘）。
- **禁止**：把曲库音频长期缓存成「离线音乐包」二次分发；把 CC 曲目用在未署名场景；改写/隐瞒 `audiodownload_allowed`。

## 3. Jamendo 缓存与下载标记遵守策略

| 策略 | 取值 | 理由 |
|---|---|---|
| 单次取库条数 | `limit=10` | 只取够用的一页，**不翻页、不爬库** |
| 结果缓存 | 900s（同 mood 同 device） | 减少 API 调用 |
| 最小调用间隔 | 5s（进程级） | 防止连续对话把配额打光 |
| 失败重试 | 不自动重试；只播一句短说明 | 避免重试风暴（实测无 key 时返回 `code=5`） |
| 音频获取 | 只取 `audio` 字段存在且为 `https://` 的**流式地址**（**不是** `audiodownload` 下载地址）；**未做域名白名单**（只校验 scheme，`filter_tracks` :274-292） | 防止 http 明文与缺 audio 的条目（`selftest` D1 有断言）；域名白名单列为未验收项，避免用未验证的 CDN 域名把播放打哑 |
| 下载上限 | 6MB / 12s 超时 | 有限缓冲，避免大文件把内存/带宽拖死 |
| 本地驻留 | 下载后**先转码成 30 秒内 wav，原始 mp3 立刻删除** | 不留完整曲目副本 |
| 播放时长 | ≤30s（`AITOY_MUSIC_MAX_SECONDS` 只能调小） | 玩具场景，不做整曲播放 |
| `audiodownload_allowed=false` | **默认照常播放，但原值如实落账**；设 `AITOY_MUSIC_STRICT_DOWNLOAD=1` 后改为**跳过不播**（缺该字段同样视为不准而跳过） | 本模块取的是 `audio` 流地址而非 `audiodownload` 下载地址，字段的条款语义尚未核对，故默认不据此过滤、先留痕；要收紧时一键打开 |
| 许可名单 | `AITOY_MUSIC_LICENSE_ALLOW`（默认空 = 不过滤）填 CC 许可 id 后只播名单内曲目；比对许可 id 本身而非子串 | 证据文件里 4 首有 3 首是 **CC BY-NC-ND**（ND 与转码存在解释风险），上线前至少要能把不宽松的曲子挡在门外 |
| 保留期限 | 临时 wav 交付后由框架删除（`core/providers/tts/base.py:541-547`），`sweep()` 兜底清陈旧文件 | 尽量不留驻留副本 |

> ⚠️ 待核对（不许拍脑袋）：`audioformat=mp32`、`audiodownload_allowed` 到底允许哪些用途、`audio` 流地址的域名白名单（未做）、以及 `AITOY_MUSIC_STRICT_DOWNLOAD` 的默认值是否该反转为 `1` —— 需要拿到 client_id 后**先读 Jamendo 官方条款与接口文档**再定，`DESIGN_MUSIC.md` §7 已列为未验收项。

## 4. 上线前置条件（缺一条都不许开）

1. ~~**拿到 `client_id`**~~ ✅ **2026-10-14 已满足**（用户自行申请并提供，本包不碰凭据），并且**只**通过环境变量 `AITOY_JAMENDO_CLIENT_ID` 注入容器；不要把 key 写进代码、日志、台账或本目录任何文件。
2. **真 key 冒烟**（一次性、只读、极小量）：确认返回体字段名与 `audioformat` 取值，确认 tag 名有效 —— 校准 `DESIGN_MUSIC.md` §6 的 17 个 mood 映射（当前全部 `verified: False`）。
   👉 **2026-10-14 部分完成（见 §9 / §9.2 / §9.3）**：鉴权与字段名已实测通过；三轮真实 GET（round1 3 次 + round2 5 次 + round3 2 次，预算各自批准）已校准 11 个情绪/曲风槽位：**安静 / 轻松 / 舒缓 → `tags=chillout`（round3 实测非空）**、轻快 / 欢快 → `tags=happy`（round2 实测非空，且拿到 CC BY 3.0 的 1204669）、愤怒 → `tags=aggressive`（近似映射，round2 实测非空）等；**仍未校准**：民谣 / 国风 / 圣诞 / 专注 / 助眠 / 派对 / 伤感 / 浪漫 / `chill`（英文留位）。
3. **服务器侧只读确认**：`/usr/bin/ffmpeg` 存在（已确认 7.1.5）、`data/` 可写（台账与临时文件）、`python-opuslib_next` 可用（已确认）。
4. **法务/条款确认**：`audiodownload_allowed` 语义、署名格式、是否允许下载后转码播放；**定下许可策略**（建议 `AITOY_MUSIC_LICENSE_ALLOW=by,by-sa,zero`，避免 NC-ND + 转码的解释风险）。
5. **设备侧**：确认音量合适（音乐响度**只能**靠源文件或设备音量键，服务端没有音量通道）、确认与设备本地触摸提示音不叠音。
6. **并发**：同一 agent 多设备时的体验（进程级节流是共享的）需要确认可接受。
7. **自测全绿**：`selftest_music.py` 必须 `SELFTEST PASS n/n`（0 失败），并且**用服务器线上的 `aitoy_reply_limit.py` 真身复跑 H 组**。

## 5. 部署步骤（**计划，本轮未执行**；每一步都需要用户明确批准）

1. 上传：把 `patches/aitoy_music_route.py` 放到宿主机 `/opt/xiaozhi/patches/`（与现役 `aitoy_local_route.py`、`aitoy_lighting.py`、`aitoy_reply_limit.py` 同目录）。
2. 挂载：在 `/opt/xiaozhi/docker-compose.cloud.yml` 里给 `xiaozhi-esp32-server` 增加一行与现役 patch 同风格的**只读**挂载（现役挂载模式为 `ro`）：
   ```yaml
   - /opt/xiaozhi/patches/aitoy_music_route.py:/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py:ro
   ```
3. Hook（**唯一需要改的框架文件，就两行**）：在 `core/handle/receiveAudioHandle.py` 里，把本地工具的 import 一起改成
   ```python
   from patches.aitoy_local_route import route_local_tool as _aitoy_local_route
   from patches.aitoy_music_route import route_music_command as _aitoy_music_route
   ```
   并在 `:148` 之后、`:151` 之前插入
   ```python
   if await _aitoy_music_route(conn, actual_text):
       return
   ```
   （改动方式必须沿用现役做法：改**宿主机挂载源** `/opt/xiaozhi/patches/receiveAudioHandle.py` 并保持 md5 记录，不改镜像内文件。）
4. 环境变量（默认关，先只给白名单设备）：`AITOY_MUSIC=1`、`AITOY_MUSIC_AGENT=ag_rabbit_r26_zh`、`AITOY_JAMENDO_CLIENT_ID=<用户自备>`、可选 `AITOY_MUSIC_LEDGER` / `AITOY_MUSIC_MAX_SECONDS`（≤30）/ `AITOY_MUSIC_STRICT_DOWNLOAD`（默认 `0`；=1 时只播 `audiodownload_allowed=true` 的曲目）/ `AITOY_MUSIC_LICENSE_ALLOW`（默认空；建议 `by,by-sa,zero`）。
5. 重启容器（**需用户批准**：`docker compose up -d` 或 `docker restart xiaozhi-esp32-server`，本包不代为执行）。
6. 冒烟：设备说「放轻快音乐」→ 应听到 ≤30s 音乐 + 短引导语；说「停止播放」→ 立即停；说「换一首」→ 换曲。观察 `docker logs`（**读日志需用户批准**）与台账文件增长。

## 6. 回滚（30 秒内可完成，风险最低的路径优先）

1. **只关开关**：把 `AITOY_MUSIC` 从 `1` 改成 `0`（或删掉）→ 重启容器。模块立刻变哑（所有路由直接 `return False`，主链照常走角色 LLM）。
2. **撤 hook**：把 `receiveAudioHandle.py` 里那两行（import + if）删掉，恢复挂载源原文件 → 重启容器。
3. **撤挂载**：删掉 `docker-compose.cloud.yml` 里那一行 + `/opt/xiaozhi/patches/aitoy_music_route.py` → 重启。
4. 验证：复述「放轻快音乐」应回到角色 LLM 的普通回答（或现役 `play_music` 的行为），`docker exec ... ps -ef | grep -c "[f]fmpeg"` 应为 0，`tmp/aitoy_music/` 不应有新文件。

## 7. 未验收项（逐条闭环前不得对外声称「已上线」）

- [ ] 本机 agent 的 Intent 生效类型与工具列表（智控台 api 模式）未核 → 可能出现「现役 `play_music` 与新模块同时响应」需要定优先级或收敛句式。
- [ ] mood → Jamendo tag 映射仍需逐项标 `verified`（round3 后新增「安静 / 轻松 / 舒缓」3 项 verified=True；剩余未校准项见 §4 第 2 条与模块内 `MOOD_TAGS` 的 `verified: False`）；查询语义已于第二轮实测并更正（§9.2、
  `evidence/jamendo-calibration-round2-20261014.txt`）：**`tags=` 多词 = AND（全部命中）；`fuzzytags=` 多词 = OR（任一命中）**。本模块现用 `tags=`。
- [x] 返回体字段名与鉴权已由 Lead 真机验证（`evidence/jamendo-api-verify-20261014.txt`）；音频流 `206 audio/mpeg` 且支持 Range，但 `from=` 令牌有时效，不能缓存成直链。
- [ ] `audioformat=mp32`（本模块取值）未验证；Lead 实测的是 `mp31`。
- [ ] 许可策略未定：NC-ND 与「下载后转码」的解释风险（Lead 取到的 4 首有 3 首是 NC-ND）；`AITOY_MUSIC_LICENSE_ALLOW` 默认空 = 不过滤。
- [ ] 真机端到端未跑：音乐是否真响、是否 30 秒收住、聆听态是否恢复、与触摸/提示音是否叠音、音量是否合适。
- [ ] `aitoy_reply_limit.py` 真身未参与自测（本机无副本，`selftest_music.py` 用本地复刻 stub）。
- [ ] 容器内 ffmpeg 真身未跑过一次真实转码（离线自测里是 stub 进程）。
- [ ] 字幕（曲名）先于音频到达的观感未经真机确认。
- [ ] 多设备并发与进程级节流的体验未确认。
- [ ] `audiodownload_allowed` 的合规结论未落地（见 §3 待核对）；`AITOY_MUSIC_STRICT_DOWNLOAD` 是否该默认打开未定。
- [ ] `filter_tracks` 未做域名白名单（只校验 `https://` scheme），Jamendo CDN 域名未验证。

## 8. 调研复现方式（只读；命令白名单）

- SSH：`ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 "<cmd>"`。
- 允许的命令：`ls` / `cat` / `grep` / `head` / `sed -n` / `find` / `nl`，以及免 sudo 的 `docker exec xiaozhi-esp32-server sh -c "..."`（只读命令）。
- **禁止**：`sudo`、任何写操作（`>`、`tee`、`sed -i`、`mkdir`、`rm`、`cp`、`docker cp` 写入）、`docker` 写操作（`stop`/`restart`/`up`/`down`/`exec -it` 交互会话）、`systemctl`、重启服务、连数据库、调管理台写接口。
- 复用本包的只读思路即可：所有「改了会怎样」的问题，用 `DESIGN_MUSIC.md` 的 file:line 去原文确认，而不是猜。

## 9. 真实 API 验证（Lead 执行，2026-10-14；凭据不落盘、URL 全脱敏）

完整证据：`evidence/jamendo-api-verify-20261014.txt`。要点：

* **鉴权真的通过**（不是只看 HTTP 200）：无 client_id → API `code=5 Invalid Client Id`；带本账户 → `code=0 / status=success / results_count=2`。
* 3 次 GET（本轮上限）耗时 **1528 ms / 345 ms(0 结果) / 1929 ms**。~~`fuzzytags` 多词是 **AND** 语义（`instrumental+happy` → 0 结果）~~
  —— **该推断已于 2026-10-14 更正（见 §9.2）**：0 结果只说明该组合无匹配；第二轮 A/B 对照证明 **`tags=` = AND、`fuzzytags=` = OR**。
* 取回 4 首并逐字段记录：

| id | 曲名 | 艺术家 | 时长 | 许可 | 用途判定 |
| --- | --- | --- | --- | --- | --- |
| 26737 | Breathe | Tryad | 384 s | **CC BY-SA 2.5** | ✅ **演示首选**（可商用/可改编/需署名） |
| 15655 | Invisible Walls | Revolution Void | 420 s | CC BY-NC-ND 3.0 | ⚠️ 仅非商用原样流播证据 |
| 196219 | Stories from Emona I | Maya Filipič | 210 s | CC BY-NC-ND 3.0 | ⚠️ 同上（「轻快」槽位） |
| 525915 | At the Mall | Emerald Park | 170 s | CC BY-NC-ND 3.0 | ⚠️ 同上（「轻快」槽位） |

* **流可达性**：Range 取 64 KiB → 26737 `HTTP 206 / audio/mpeg / bytes 0-65535/4530688 / ID3 开头`；525915 `206 / audio/mpeg / 0-65535/2056704`。**未下载整曲、未压测**。
* `from=` 是**带时效令牌**，不能当永久直链缓存。`audiodownload_allowed=true` **不等于**许可允许再分发。
* **诚实缺口**：「轻快」槽位本轮只有 NC-ND 曲目；需要另行批准一轮少量查询才能给「放轻快音乐」配一首同样宽松许可的曲子。
* ND 曲目**不得**用于「转码后再分发」场景 —— 候选只在**在线原样流播**口径下使用它们。

### 9.1 部署前必须再走一轮「真 key 校准」（Lead 追加，2026-10-14）

Lead 本轮只做了鉴权与字段验证（3 次 GET 用满上限），**以下四项必须在部署前用真 key 校准**：

1. **多 tag 查询语义（第二轮已实测，原 AND 推断作废）**：模块发的是 `tags=happy,energetic,pop`（3 个 tag，逗号分隔 ⇒ **AND，全部命中**）。第二轮实证：`tags=funk,jazz` 返回的 73209（tags=funk,jazz,jazzfunk）与 710584（tags=funk,jazz,chillout）**两条都同时带两个标签**；而 `fuzzytags=funk+jazz` 返回的 1230403（tags=funk,soul,rnb）与 1157361（tags=pop,electronic,funk）**都不带 jazz** ⇒ `fuzzytags` 多词为 **OR**。
   ⇒ 原「现有 mood 表很可能整表查不出歌」的推断**不成立**（它建立在错误的 AND 前提上）。单词标签实测有结果（第二轮 E 组 `tags=happy` 返回 2 条），3-tag AND 组合偏窄但安全；选曲改为在线随机点播后，窄命中由随机 offset 探测 + 明确失败语义兜底（见 §10）。
2. **`tags=` 与 `fuzzytags=` 的区别（第二轮已实测）**：`tags=` 多词 = AND（逗号分隔）、`fuzzytags=` 多词 = OR（`+` 分隔，与文档示例 `fuzzytags=groove+rock` 一致）；两者均返回完整请求字段。本模块用 `tags=`。
3. **「轻快」槽位没有宽松许可的曲子**：本轮 4 首里 3 首是 CC BY-NC-ND，且都来自轻快查询。需要新一轮少量查询拿一首 **CC BY / BY-SA** 的轻快曲。
4. **`audioformat`**：Lead 已把模块取值从 `mp32` 改成**实测通过**的 `mp31`（audio/mpeg + ID3）。若要换回 `mp32`，先验证。

另：`include` 参数模块传的是 `"licenses musicinfo"`（空格），HTTP 库会编码成 `+`；Lead 实测的是 `licenses%2Bmusicinfo`（同一个 `+`）。若校准轮发现 `license_ccurl` 缺失，先查这里。

**在这四项闭环前不得开启 `AITOY_MUSIC`。**

### 9.2 标签语义（第二轮实测，2026-10-14）

完整证据：`evidence/jamendo-calibration-round2-20261014.txt`。

* **`tags=` 多词 = AND（全部命中）**：`tags=funk,jazz` 返回 73209（tags=funk,jazz,jazzfunk）与 710584（tags=funk,jazz,chillout），两条都同时带两个标签。
* **`fuzzytags=` 多词 = OR（任一命中）**：`fuzzytags=funk+jazz` 返回 1230403（tags=funk,soul,rnb）与 1157361（tags=pop,electronic,funk），都不带 jazz。
* 因此第一轮「`fuzzytags=instrumental+happy` 为 0 ⇒ 多词是 AND」的推断**作废**：0 只说明该组合无匹配。
* 本模块一律用 `tags=`；组合 0 结果时**如实说明，不静默降级**。

### 9.3 安静类校准（第三轮，2026-10-14；独立预算 2 次已用满）

完整证据：`evidence/jamendo-calibration-round3-20261014.txt` 与 `.json`（`client_id` 已脱敏为 `***`）。

| # | 查询 | 结果 | 结论 |
| --- | --- | --- | --- |
| R3-1 | `fuzzytags=chill+ambient`（limit=2、order=popularity_total） | HTTP 200 / code=0 / **REDACTED** / 875 ms | 该组合查不出歌 ⇒ **不采用**；不宣称 0 的原因（fuzzytags 多词是 OR，机制未进一步区分） |
| R3-2 | `tags=chillout`（同参） | HTTP 200 / code=0 / **results_count=2** / 457 ms | **可用**：26737 Breathe / Tryad（CC BY-SA 2.5）、15655 Invisible Walls / Revolution Void（CC BY-NC-ND 3.0） |

* 模块改动（本次，只动映射与注释，**不动取歌/播放/许可逻辑**）：`MOOD_TAGS` 的「安静 / 轻松 / 舒缓」→ `tags: ["chillout"]`、`verified: True`；「助眠（ambient）」「chill（英文留位）」仍为 `verified: False`，并写明本轮未单独实测。
* **播放仍是在线随机抽样**：两条样本只是**查询/许可核对样本**，**不是播放白名单**；每次点播走 `probe_play`（有界 offset + 过滤后随机选一首），绝不固定播这两首（见 `RANDOM_SELECTION_DESIGN.md`）。
* 许可口径**不放宽**：`audiodownload_allowed=true` ≠ 可再分发；NC 只作非商用原样流播证据；ND 与「转码 ≤30 s 再下发」有解释风险；BY-SA 的 share-alike 对私域临时缓冲是否构成分发**属未决解释**。

## 10. 在线随机点播修订（2026-10-14，任务单第 ④ 项）

**一句话**：把「固定取返回页第一首」改成「每次点播都真去在线查一次 + 在过滤后的候选里用可注入种子的随机数选一首」；**不变**的是默认关、30 秒硬上限、许可与台账口径、离线自测零网络。

实现细节与映射表见 `RANDOM_SELECTION_DESIGN.md`；离线测试与逐项用例见 `evidence/random-selection-offline-evidence-20261014.txt`。

### 10.1 行为变化（旧 → 新）

| 环节 | 旧（PREV） | 新（本模块） |
| --- | --- | --- |
| 取页 | 只查 `offset=0`，`limit=10` | **有界 offset 探测**（每首歌 ≤ `AITOY_MUSIC_MAX_PROBE` 次 HTTP，默认 3），`limit=``AITOY_MUSIC_PAGE_LIMIT`（默认 20） |
| 选曲 | `tracks[0]`（永远首页第一首） | 过滤（许可允许表 + 有 `audio` 流地址）**之后**用可注入种子的随机数挑一首 |
| 分类 | 只有 mood（17 项，全 `verified: False`） | **曲风 genre 与情绪 mood 分别解析**，可同时出现；查询统一走 `tags=`（逗号连接 = **AND 交集**） |
| 换一首 | 复用已有候选 | 重新在线选，并**避开最近 `AITOY_MUSIC_RECENT_AVOID` 首**（默认 5，读台账） |
| 失败 | 静默换/空 | **如实短说明**；不静默降级、不放无关类型、不放本地备曲 |

### 10.2 随机抽样算法（一句话）与**真实抽样范围（务必照抄口径）**

一句话：`probe_play()` 先按 `offset_sequence()` 得到一串候选 offset（第 1 位是在 `[0, observed_ceiling]` 内随机取的，其后每次折半，预算内最后一次强制 0），逐页 `fetch_page(force_fresh=True)`（**强制现取**，不吃缓存页）取回、过滤、按「最近曲目」剔除，再在合池候选中用种子随机的 `rng.choice` 选一首。

> **实际抽样范围 = `offset ∈ [0, observed_ceiling]`，不是全库均匀随机，也拿不到库总数。**
> 依据：Jamendo `/tracks` 没有 `order=random`；返回头里的 `results_count` 只是**本次返回条数**，不是库总数；唯一分页线索是 `headers.next`（见 `evidence/jamendo-calibration-round2-20261014.txt` 与 §9）。某查询的首页只覆盖该查询 popularity 排序下的前若干条，因此「抽到的歌」只代表**这段可见区间**，不代表该标签的全库分布。
> `observed_ceiling`（已知非空的最大 offset）是**进程内、按查询键**（tags + limit + client_id）维护的近似值；进程重启后回到保守默认（约 40），要靠前几次探测重新校准 —— 冷启动阶段的抽样范围更窄。
>
> **第四轮（2026-10-14）把这条口径落成了可验证的机制**：上界不再硬编码 40/120，而是「冷启动 40 → 真实分页观察驱动扩张/收窄（硬上限 `AITOY_MUSIC_MAX_OFFSET_CEILING` 默认 2000）」；**库总数仍然拿不到**——实测本账户 `/tracks` 的 `fullcount=true` 既不给 `results_fullcount`、还会把该次 `results` 打成空集（两次授权 GET，证据 `evidence/jamendo-fullcount-round4-20261014.txt`），所以生产路径**绝不发 fullcount**；唯一能钉死总数的证据是「非 0 offset 的短页」（`total_exact = offset + raw_count`）。台账现在逐首记录 `sampling.range_basis` / `verified_total_floor` / `total_exact` / `offset_ceiling_cap`，可直接核对「这一首到底在多大范围里抽的」。详见 `ROUND4_MUSIC_FIXES_20261014.md` §1。

### 10.3 探测序列与预算

- 每次探测**最多 3 次 HTTP**（`AITOY_MUSIC_MAX_PROBE`，硬上限 5）：① 随机 offset 拉一页；② 该页为空 → offset 折半再试；③ 仍为空 → `offset=0`。
- 预算按「**每首歌**」计；被服务端限流（指数退避等待）**不算**一次采样，但真发出去的 GET 由服务端计数（自测断言写成 `server.get_count >= get_requests`）。
- 探测把事实写进元数据：`offsets` / `get_requests` / `distinct_offsets` / `observed_ceiling` / `raw_total` / `sample_min` / `sample_max`（可随台账/日志观测）。
- `AITOY_MUSIC_PAGE_LIMIT` 与「探测次数」是两个预算：一页 20 条 × 最多 3 页 ≈ 60 条上限。

### 10.4 缓存策略（为什么直链绝不缓存）

- **音频直链（`audio` / `audiodownload`）绝不缓存**：URL 里带 Jamendo 时效令牌（`from=`），复用会 403/过期。每次播放都**现取**。
- 只缓存**标签/分页元数据**（TTL 600–900 s，`AITOY_MUSIC_CACHE_TTL` 可调、超范围自动夹紧）；缓存页在入库前就被剥掉 `audio` 字段，所以「缓存命中页」**不能当候选**：播放路径用 `force_fresh=True` 绕过缓存，缓存只用于分页线索与限流判断。
- 由此的代价（如实记）：重复点播同一类别**不会**省掉 GET（换来的是「缓存页伪装成 0 候选」这个 bug 类被整类消灭）。

### 10.5 换曲去重（next）

- `换一首` 重新在线选；候选先剔除台账里最近 `AITOY_MUSIC_RECENT_AVOID` 首已播曲目（默认 5，硬上限 20）。
- 剔除后无候选 → 如实说明「最近放过的这几首先歇歇」，**不重复放同一首**、**不放无关类型**、**不补本地备曲**。
- 空闲状态下的 `换一首` 有守卫：没放过任何一首（`playing` / `played_ids` / 台账三者皆空）不抢答，交回主链。

### 10.6 解析不到 / 无候选的失败语义

- **未知类别**（原句里的类别词一个都落不进表）：直接短说明，**后端零 HTTP**（`selftest_music.py` 有 `fetch == 0` 断言）—— 不假装支持。
- **组合为空**（`tags=` 是 AND，交集可能为空）：如实播一句「这类组合我这儿暂时没有」，**不降级**成只按情绪或只按曲风搜。
- 文案常量：`NO_RESULT_ZH` / `NO_PLAYABLE_ZH` / `ALL_RECENT_ZH` / `COMBINE_EMPTY_ZH` / `UNKNOWN_MOOD_ZH` / `UNKNOWN_GENRE_ZH` / `UNKNOWN_BOTH_ZH`。

### 10.7 回合有效性与不阻塞（要求 D）

- 网络都在线程池里跑（`asyncio.to_thread`），不阻塞事件循环。
- 每次查询/下载前记本回合标识（`sentence_id` + 单调递增的 `gen`），返回后在**探针返回 / 下载后 / 转码后**三处复核；失效即丢弃结果、不覆盖 `sentence_id`、不把旧结果回给 LLM。
- **共享输入世代（第四轮）**：受理时把主链灯控补丁的 `_aitoy_lighting_generation` 拍进本回合状态；入口与 `await send_stt_message` **之后**各复核一次，变化即视为「新输入已到」并静默作废（不覆盖 `sentence_id`、不发 STT、不出声、不建后台任务、不发 GET、不落台账）。属性读不到时按「无法判定」处理（**不拦截**，回落到上一条判据）。
- **已受理就必须吃掉（第四轮）**：被淘汰的输入仍然 `return True`（连同 `call["sent"]=True`），防止把回合回落给角色 LLM 再答一遍。
- `停止播放` 立刻作废待播结果：下载前/转码前/入队前都查停止标记（`stop_counter`），临时文件随即清理。
- **取消也要收干净（第四轮）**：`trim_to_wav` 被取消时先 `kill()` + `wait_for(proc.wait(), 5.0)` 再抛出（旧写法只摘登记 ⇒ 孤儿 ffmpeg 继续写 wav）；未交付的 wav 生成即登记、`_put(FILE)` 交付成功立刻摘登记，取消/异常只删「没交付出去」的文件。

### 10.8 新增可配置项（都有默认值；均可在部署侧只读 env 里给）

| 变量 | 默认 | 作用 / 边界 |
| --- | --- | --- |
| `AITOY_MUSIC_PAGE_LIMIT` | `20` | 每次 GET 的 `limit`；硬夹到 1–200 |
| `AITOY_MUSIC_MAX_PROBE` | `3` | 每首歌的 HTTP 预算；硬夹到 1–5 |
| `AITOY_MUSIC_RECENT_AVOID` | `5` | 「换一首」要避开的最近曲目数；硬夹到 0–20 |
| `AITOY_MUSIC_CACHE_TTL` | `600` | 元数据缓存 TTL 秒；硬夹到 600–900（默认取下界） |
| `AITOY_MUSIC_MIN_INTERVAL` | `5.0` | 相邻 Jamendo 调用的最小间隔秒（限流保护） |
| `AITOY_MUSIC_RANDOM_SEED` | 空（真随机） | **仅测试用**：填整数 ⇒ 每次抽样用固定种子，可复现；部署时**必须留空** |
| `AITOY_MUSIC_MAX_OFFSET_CEILING` | `2000` | 采样上界（offset 随机范围上限，**不是库总数**）的硬上限；硬夹到 40–2000。40 = 冷启动起点，之后由真实分页观察驱动扩张/收窄 |

**主开关与语义不变**：`AITOY_MUSIC` 默认关；`AITOY_MUSIC_AGENT` 白名单 + 单板 MAC 绑定，不匹配即 `return False`（fail-closed，交回主链）；缺 `AITOY_JAMENDO_CLIENT_ID` 时**不命中且绝不退回公共/测试 id**。

### 10.9 部署（三步，与 §5 一致；**仍未执行**）

1. 上传 `patches/aitoy_music_route.py` 到 `/opt/xiaozhi/patches/`。
2. 按 §5 第 2 步加**一行只读挂载**（`:ro`），按 §5 第 3 步在 `receiveAudioHandle.py` 加**两行 hook**（import + `if await ...: return`）。
3. 给 env 与开关，重启容器；冒烟关注「换一首是否换歌」，观测 `offsets`/`get_requests` 元数据与台账行数。

**回滚（顺序照 §6）**：关开关 `AITOY_MUSIC=0` → 撤 hook 两行 → 撤那一行挂载 → 重启。

### 10.10 §10 仍未验收（在 §7 之外，本轮新增项）

- [ ] 真机出声、≤30 s 收住、聆听态恢复：本轮**全部为空转/离线**，一条也没在真机跑过。
- [ ] 「换一首」的**实际听感**是否真的换歌（离线只断言了「换 ID / 避开最近」，真机未听）。
- [ ] 抽样覆盖是否**足够宽**：冷启动时 `observed_ceiling` 保守（约 40），前几次点播可能集中在头部区间。
- [ ] 情绪/曲风映射的未校准项（模块里 `verified: False` 的标签）——**未校准不等于不可用，但不得对外说成已校准**；详见 `RANDOM_SELECTION_DESIGN.md` §8。
- [ ] 「愤怒」是**近似映射**到 `aggressive`（实测非空），**不是官方分类**，也没有「愤怒专区」这种说法。
- [ ] 每首歌最多 3 次 GET × 连续点播 ⇒ 请求量比旧实现高数倍，Jamendo 侧配额/限流影响未在真机观测。
- [ ] 容器内 ffmpeg 真身仍未真转码一次（沿用 §7）。
---

## 11. 第四轮：三缺陷闭环（2026-10-14，**未部署**）

本轮只改一个文件（`patches/aitoy_music_route.py`，85165 B / sha256 `9c72f5df…`），把复审点名的三项做完，并留下可复跑的失败复现测试：

| # | 缺陷 | 结论 |
| --- | --- | --- |
| ① | fullcount 实际查询范围 | 授权两次 GET 实测：本账户 `fullcount=true` **既不给计数、还把该次 results 打成空集** ⇒ 生产路径绝不发 fullcount；改走「冷启动 40 → 真实分页观察驱动扩张/收窄（硬上限 2000）」+ 台账如实记 `range_basis / verified_total_floor / total_exact / offset_ceiling_cap` |
| ② | 共享输入 generation 与 STT await 窗口 | 受理时把 `_aitoy_lighting_generation` 拍进回合态；入口与 `await send_stt_message` **之后**各复核一次，失效即静默作废且 `return True`（不覆盖 sid、不发 STT、不出声、不建后台任务、不发 GET、不落台账） |
| ③ | 取消转码 kill+wait | `trim_to_wav` 取消分支先 `kill()` + `wait_for(proc.wait(), 5.0)` 再 `raise`；未交付 wav 生成即登记、交付即摘，取消/异常只删「没交付出去」的文件 |

- 详细报告：`ROUND4_MUSIC_FIXES_20261014.md`（含双向证据、部署三步与回滚）。
- 复跑命令：`python selftest_music.py`（263 项，应 `SELFTEST PASS 263/263`）、`python test_music_round4.py`（31 项，应 `ROUND4 PASS 31/31`）；把 `$env:AITOY_MUSIC_MOD` 指向 `patches/aitoy_music_route.py.PREV` 再跑 round4，应 `ROUND4 FAIL 12/31`（反向对照）。
- diff：`round4_music_fix.diff`（20 hunk / +252 −42，双向 apply 后字节一致）。
- 环境变量新增一行见 §10.8（`AITOY_MUSIC_MAX_OFFSET_CEILING`，默认 2000）；抽样口径的完整规格见 `RANDOM_SELECTION_DESIGN.md` §2.1 / §4（行号锚点已按本轮候选重核）。
- **部署仍未执行**：按 §10.9 三步走；本轮没有改任何 env、没有重启容器、没有动主链文件。


## 12. 第五轮：双请求竞态修复 + 取证措辞收窄（2026-10-14，**未部署**）

本轮仍只改一个文件：`patches/aitoy_music_route.py` = **95274 B / sha256 `2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba`**（上一版候选 85165 B / `9c72f5df…` → 本轮）。真实 PREV 仍是 `patches/aitoy_music_route.py.PREV` = 71704 B / `b82a3278…`。

| # | 复审点名的问题 | 本轮结论 |
| --- | --- | --- |
| ④ | 两个音乐请求竞态：旧请求在 `_supersede` 等待任务取消/ffmpeg 清理期间，新请求用 `_claim_shared_gen` 覆盖了同一份 `conn._aitoy_music["shared_gen"]`；旧请求随后 `_open_reply` 读到新快照、反判为当前，覆盖新 sid 并发旧 STT | **修好**：回合快照改为**请求独占**（asyncio `ContextVar` 承载的不可变 dict），清理逻辑按任务归属 + gen 复核收手；Codex 复现脚本由 FAIL 转 PASS（`stt_order=['NEW']`、`old_overwrote_new_sid=False`） |
| ②' | fullcount 取证措辞过宽（`该凭据不支持` / `必然清空结果`） | **收窄**：只说「该次 fullcount 请求未返回 `results_fullcount`、且该次结果为空」；`total_exact` 降级为**当次查询末尾推断**（记 `total_exact_at` 时刻，满页越过它 / 空页与它矛盾即作废并写 `total_void_reason`） |

### 12.1 竞态修法（为什么用 ContextVar）

- 回合快照 `_new_turn(conn)`（:1350）在**受理时一次拍定**，含 `id`（请求标识）、`gen`（本模块代次）、`shared_gen`（受理当刻的主链世代）；它是**不可变 dict**，只挂在请求自己的 `call` 对象上（:1557 `call = {"sent": False, "turn": _new_turn(conn)}`），并被 `_TURN_CTX.set(call["turn"])`（:1558）带进本请求的 asyncio 上下文 —— 每个请求的任务各有副本，**后来的请求覆盖不到正在挂起的旧请求**。
- 判据 `_turn_stale(conn, turn)`（:1364）只读快照自己拍的 `shared_gen`；`_current(..., *, turn=None)`（:1417）与 `_stale_after_await(..., turn=)`（:1398）优先用它，**不再读会被覆盖的 `state["shared_gen"]`**；后者只留作旧调用点的兜底（:1383）。
- `state["shared_gen"]` 与 `_claim_shared_gen`（:1338）降级为**诊断值**（保留，供台账/排查），不再是回合判据。
- `_supersede(conn, state)`（:1576）**保持两参签名**（Codex 复现脚本与自测 R4-3c 直接包装它），回合快照改从 `_current_turn()` 读；三处并发保护：① 进入时快照已失效 ⇒ 一个字节都不动（:1590）；② 只取消/摘掉「上一代的任务」（`state["task_gen"]` 记归属，:1596-1602）；③ `await task` 与 `kill_all_procs` 之后各复核一次 gen（:1609 / :1613），已前进立即收手，**绝不删新请求的文件、也不重置新字段**。
- 三个 `_open_reply` 调用点各自在清理 await 之后复核：未知请求 `_decline` :1636（`playing=False` 移到确认有效之后 :1649）、点播 `_handle_play` :1676（`genre` 不再被旧请求改掉）、停止 `_handle_stop` :1945（不 abort 连接、不重置新请求的 `playing`）。后台任务 `_play_after_intro` 全程带 `turn=`（:1738/:1764/:1769/:1774/:1856/:1916）。
- 签名兼容：自测 `F3c/F3d` 直接 4 参调 `_current` ⇒ 位置签名不变（turn 是 keyword-only）；没有共享世代（离线自测/旧主链）时一律 **fail-open**，不拦截。

### 12.2 验证记录（本轮实跑，顺序执行，两文件共用 `_selftest_tmp`）

| 命令 | 期望 | 实测 |
| --- | --- | --- |
| `python selftest_music.py` | `SELFTEST PASS 263/263` | PASS 263/263，exit 0 |
| `python test_music_round4.py` | `ROUND4 PASS 72/72` | PASS 72/72，exit 0 |
| `python review_concurrent_claim_repro_codex.py` | 无断言失败 | `stt_order=['NEW'] old_overwrote_new_sid=False`，exit 0 |
| 同上三条，把 `$env:AITOY_MUSIC_MOD` 指向 `patches/aitoy_music_route.py.PREV` | 反向对照必须失败 | round4 `FAIL 35/72`（含 18 个 R4-5），复现脚本 `AssertionError: 旧请求复活并覆盖了新回复` |

本轮新增的复现测试 `R4-5a…R4-5ao`（4 组交错：清理窗口 play→play / play→stop，STT 窗口 stop→play / play→play）断言：旧请求**严格零 STT/TTS/GET/台账**、不覆盖新 sid、不删新任务与新临时文件、不重置新请求的播放状态；在 PREV 上有 18 项失败（只有「清理 await 窗口」一类是竞态，STT 窗口本来靠 sid 守卫就成立）。

- 详细报告：`ROUND5_MUSIC_RACE_FIX_20261014.md`。
- diff：`round5_race_fix.diff`（25 hunk / +228 −47，A 侧 = 上一版候选 `9c72f5df…`，sha256 `1d3d5fadacb78e7ef1ad98635a2f970929c67f9abe906998c675e9ae26d49a0d`；最小 diff）与 `round5_full_vs_prev.diff`（26 hunk / +457 −66，A 侧 = 真实 PREV `b82a3278…`，sha256 `760d7877de3d6e69ce5c693d95a40c7027f47d9ea99d45af1052971cb7a4a28d`；整功能 diff，可替代 `round4_music_fix.diff`）。两份都经独立应用器正反向应用后**字节一致**（`APPLY_BOTH_WAYS_IDENTICAL=True`；本机 `git apply` 是 rc=0 空操作，不作证据）。
- 抽样口径已按 §2 收窄，完整规格见 `RANDOM_SELECTION_DESIGN.md` §2.1；台账新增 `total_basis / total_exact_at / total_void_reason` 三键（:1809-1814）。
- **部署仍未执行**：本轮没有改任何 env、没有重启容器、没有动主链文件（hook / compose / 新闻 / 天气 / 灯控都没碰）；音乐保持关闭。
