# ROUND 11 候选报告（复审收口版，**未部署**）

日期：2026-10-14/15（Asia/Shanghai）｜范围：`aitoy_music_route.py` 单文件｜线上：**未部署、未改动**

## 0. 状态与产物

| 产物 | 路径 | SHA256 |
|---|---|---|
| 候选（唯一改动件） | `_music-r11c/aitoy_music_route.py` | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0` |
| 对照（现役原件副本） | `_music-r11c/PREV.py` | `0f5833976267378313d5824cc0f0d941899b3e423198ef18ed26234bf66e8e28` |
| 现役文件（本地副本，未改） | `_music-r11/aitoy_music_route.py` | `0f583397…e8e28`（与 PREV 一致） |
| 最小 diff | `_music-r11c/round11.diff` | 18 hunk，+342 / −32 行 |
| 本轮自测（含复审收口 A/B） | `_music-r11c/selftest_r11.py` → `selftest_r11.log` / `.json` | **60 PASS / 0 FAIL** |
| 既有回归复跑 | `run_legacy_suites_r11.py` → `evidence/legacy-cand-*.txt` | **8/8 套件 PASS（751 条断言；固定种子 265/265）** |
| **入口级续播集成用例** | `selftest_music_resume.py` | **24 PASS / 0 FAIL**（含 PREV 三用例对照） |
| 对照基线复跑 | → `evidence/legacy-prev-*.txt` | 8/8 PASS（749 条断言） |
| 套件重钉脚本 | `repin_suites_r11.py` + `repin_pairs.json` | 只作用于 `_regress11*` 工作副本，`_regress8` 原快照未动 |
| 构建脚本（可复现、幂等） | `fix1_request_accounting.py`、`fix2_review_round11.py`、`fix3_resume_consume.py` | 候选 = PREV + 11 处锚定编辑 + fix1 + fix2（13 对）+ fix3（4 对） |

构建链：`PREV` →（11 处锚定编辑，每处断言「恰好命中 1 次」）→ `fix1`（取消时如实计数）→ `fix2`（复审收口 13 对）→ 候选。
`python -m py_compile` 通过；fix1/fix2 重跑打印 `already applied`（幂等）。

**本轮不部署**：所有证据均离线（零网络、零真机、零新 Jamendo API 轮次），也没有要求用户再点歌。

## 1. round11 原本要修的三件事（用户投诉）

* **A 把「没查完」说成「查不到」**：旧版总期限只有 `PROBE_MAX_WAIT=5.0s`，默认限流 5s 下等待条件差 0.05s
  不成立 ⇒ 剩余探测全被跳过 ⇒ **只发 1 次请求却报「这首一时找不到」**。
* **B 失败提示把引导语又念一遍**：`patches/aitoy_reply_limit.py:67-80` 把 `store_tts_text` 永久换成写回
  「已口播累积」的版本 ⇒ 失败那次写回映射的是「引导语 + 失败句」，被 provider 实时分支当 FIRST 上屏。
* **C 空口承诺**：说了在准备/在放，实际没有；用户接着说「继续放」，角色 LLM 顺着上一轮意图继续承诺。

## 2. 复审收口 ①：只有**成功 API 响应**里的空页才算「查无结果」证据

### 2.1 归因规则（`probe_play` 收尾）

| 情形 | reason | 文案 |
|---|---|---|
| 找到可用候选 | `ok` | 正常交付 |
| 候选非空但全在「最近放过」里 | `all_recent` | `ALL_RECENT_ZH` |
| 有原文但全被许可/可播放门过滤 | `no_playable` | `NO_PLAYABLE_ZH` |
| **全部请求都失败**（网络异常或 `status!=success`） | `error` | `FAIL_ZH` |
| 部分请求失败且没跑完（没查全） | `unconfirmed` | **新增** `UNCONFIRMED_ZH =「这次没查全，过一会儿再点一次吧。」` |
| 预算用尽（有成功响应，只是没跑完） | `budget` | `PROBE_BUSY_ZH` |
| 全程成功、页面都空 | `no_result` | `NO_RESULT_ZH`（改为「这次在曲库里没找到合适的，过一会儿再点一次吧。」） |
| 被停止/换歌/新输入取消 | `aborted` | **一个字都不说** |

优先级（`if not pool` 分支内）：`全部失败 → error` > `预算用尽 → budget` > `部分失败 → unconfirmed` >
`全成功且全空 → no_result` > `有原文全过滤 → no_playable`。

### 2.2 关键实现点

* 计数：新增 `ok_requests` / `error_requests`；`error` 页**绝不**进入空页证据，且**两次**都不可能被记成空页
  （`fetch_page` 的 `_record_observation` 只在成功响应后调用，这一条本来就有，现在在归因层再钉一次）。
* 错误分类：`api_error`（`status!=success`，带 `code` 字段原样留证）与 `network_error`（异常/超时）分开，
  逐条写进 `sampling.attempts_detail`（含 `kind/offset/raw_count/filtered/error/code`）并落一行日志。
* `fetch_page` 的错误返回体补上 `status` / `code`（不新增任何网络调用）。

### 2.3 证据（`selftest_r11.log`，全部离线）

```
A1 三次全网络错        ⇒ reason=error        ok=0 err=3 kinds=[network_error ×3]
A2 三次全 API failed   ⇒ reason=error        kinds=[api_error ×3]  detail 带 code=5
A3 空→error→error      ⇒ reason=unconfirmed  kinds=[upstream_empty, api_error, api_error] ok=1 err=2
A4 error→空→成功       ⇒ reason=ok           kinds=[api_error, upstream_empty, ok]
A5 三次成功空页        ⇒ reason=no_result    ok=3 err=0
A6 err/网络混着        ⇒ reason=error，且**没有**任何 upstream_empty/random_empty_page 混入
A7 错误页带 code=5，成功空页 code=None
A8 unconfirmed ⇒ 只说「这次没查全，过一会儿再点一次吧。」
A9 error ⇒ 说 FAIL_ZH，且绝不出现「没找到」
```
## 3. 复审收口 ②：续播句**不得**回落普通聊天（按实情清理 + 如实回答）

### 3.1 复审指出的两个问题（都已修）

1. **自证伪**：原实现里「还在给你找呢 / 正在给你放呢」两个分支会被自己的动作否掉 —— 续播回答一旦走
   `_open_reply` 就会轮换 `conn.sentence_id`，把正在进行的加载任务与已交付的音频一起作废。
2. **仍然回落（本轮新增的边界复审）**：真实入口 `startToChat` 每次输入都会先
   `invalidate_lighting_reply`（共享世代 +1，在途探测/下载必然作废），speaking 时还会先
   `handleAbortMessage` 清队列。所以「在音乐函数里不消费续播句」**保不住任何东西**，只是把音乐控制
   交回 LLM —— 空口承诺照旧可能发生（Codex 复现：`route_handled=False`、`main_chat_will_run=True`）。

### 3.2 现在的契约（fix3）

* 音乐上下文内（`_resume_context_active`：「正在放/正在找」或最近一次音乐交互 300s 内）遇到**明确的无对象续播句**，
  一律由本模块**接管**（`route_music_command` 返回 True，主链不再往下走）。
* 接管后**按实情清理**：`_supersede`（取消上一代后台任务、杀 ffmpeg、清未交付临时文件）+ `_cancel_slow_notice`
  （防止慢提示跨回合说「我还在准备」）+ `state["playing"] = False`。
* 然后只有**一句**如实回答：
  `RESUME_ZH =「我这边还不能接着放上一首，你说想听什么，我重新给你找一首。」`
  —— 绝不出现「还在找 / 正在放 / 已继续」这类没有依据的声明，也不说「已交付」以外的播放状态。
* `_music_busy()` 保留，但**只用于判断音乐上下文是否仍有效**（不再是「消不消费」的闸门）。
* 交付事实的措辞仍是「（音乐已交付播放队列：<曲名> - <作者>）」，**不声称**已经开始/正在播放。
* 未实现能力如实降级：本模块没有续播能力，也不实现完整暂停架构（那需要框架侧媒体控制）。

### 3.3 证据 A：真实入口上的三个集成用例（`selftest_music_resume.py`，24 条断言）

驱动方式 = 复刻现役 `startToChat`：`invalidate_lighting_reply`（共享世代 +1）→ speaking 时
`handleAbortMessage` → lighting→local→news→city_weather→**music**→intent 的顺序 → `False` 之后才计
`intent/STT/chat`。三个用例 + 一个控制组 + 现役对照：

```
S1 加载中输入「继续放」（probe 停在 Event；入口带 speaking 自动 abort=2 次）
   music 接管=True  下游(intent+STT+chat)=0  末条=RESUME_ZH  无进行中声明
   旧任务真取消(task.done=True)  无 ffmpeg 残留  慢提示已撤  playing=False  引导语只上屏 1 次
S2 交付/播放结束后输入「继续放」（FILE 已交付、playing 仍为真）
   music 接管=True  下游=0  末条=RESUME_ZH  FILE 仍只有 1 条  playing=False  无残留
S3 失败后输入「继续放」（no_result ⇒ 失败提示已上屏）
   music 接管=True  下游=0  末条=RESUME_ZH  旧失败提示只出现 1 次（不跨回合重发）  playing=False
S4 控制组：音乐上下文里「继续讲故事」 ⇒ music=False 且下游=3（仍走原聊天）  零音乐副作用
对照 PREV(0f583397)：S1/S2/S3 全部 music=False 且下游=3 —— **旧版把音乐控制交回 LLM**（用例失败）
```

### 3.4 证据 B：真实状态机上的单元/半集成断言（`selftest_r11.py` B 组，14 条）

* B1–B4 加载中「继续放」：接管 + 旧任务真取消 + 只有一句如实回答 + 引导语只上屏一次；
* B5–B7 交付过 FILE 之后：照样接管（playing 不再永久阻断续播解释）、FILE 不重复、playing 归零；
* B8–B11 真实失败之后：playing 已归零、接管、只有一句、旧失败提示不重发、事实写进 dialogue；
* B12–B13 控制组：「继续讲故事」仍走原聊天；带对象的「继续放一首爵士」不算续播、不冒充能力；
* B14 文案层：`RESUME_ZH` 不含任何进行中声明。

### 3.5 能力边界（如实登记，不假装解决）

1. 本模块**没有**续播/暂停能力；用户说「继续放」时如实告知并请其重新点一首（真正的媒体控制属后续任务）。
2. 已交付 FILE 的 `playing` 标志没有「播放结束」回执 ⇒ 它**不再**作为「能否解释」的门槛：一律受理并如实回答。
3. 交付后设备是否仍在放，本模块无法区分；因此回答里不出现任何关于「此刻在放」的断言。
## 4. 既有回归复跑（按**候选真实模块路径**，不拿旧结果替代）

做法：把 `_regress8` 复制为 `_regress11`（候选）与 `_regress11_prev`（现役基线），把两处
`patches/aitoy_music_route.py` 换成对应版本，然后按 round10 的顺序原样复跑 8 个套件。

| 套件 | 候选（f05d7300） | 基线（0f583397） |
|---|---|---|
| selftest_music | PASS 265/265 | PASS 264/264 |
| selftest_music_loading | PASS 65/65 | PASS 64/64 |
| selftest_music_gain | PASS 110/110 | PASS 110/110 |
| test_music_round4 | PASS 72/72 | PASS 72/72 |
| review_concurrent_claim | PASS（`stt_order=[NEW] old_overwrote_new_sid=False`） | PASS（同） |
| selftest_music_intent | PASS 148/148 | PASS 148/148 |
| integration_starttochat | PASS 85/85 | PASS 85/85 |
| check_logger_placeholders | PASS 6/6 | PASS 6/6 |
| **合计** | **LEGACY_R11_ALL PASS bad=0** | **PASS bad=0** |

保留项全部由这些套件实测通过：增益 0.25（GAIN）、所有非音乐音量不变、30 秒试听上限（E37/E38/E39）、
意图严格保护（INTENT 148）、ContextVar 并发（CONCURRENT + round4）、取消时进程清理（F 段）、
slow_notice 撤销（LOADING）。

### 4.1 套件重钉（有意、且只动了工作副本）

* 四个套件的 `CAND_SHA` 冻结值 ⇒ 新候选 sha（见 `repin_suites_r11.py`，幂等）。
* `loading L4h` / `gain G4s`：`NO_RESULT_ZH` 的措辞是 round11 **有意**改的 ⇒ 改成「各自绑本模块常量 +
  显式记录改动」，非 round11 模块仍走原来的逐字比较。
* `selftest_music G2/G2b`：旧断言要求「网络全挂 ⇒ 说 `NO_RESULT_ZH`」，正是复审第 1 条要修的缺陷
  ⇒ round11 模块改为断言 `FAIL_ZH`，并新增 `G2d`：`NO_RESULT_ZH` **不得**出现。
* 这些改动只落在 `_music-r11c/_regress11*` 工作副本；`_regress8` 原始快照未改动（已复核：其 `CAND_SHA` 仍是
  `0f583397…`、L4h/G4s 仍是旧写法、无 `UNCONFIRMED_ZH` 引用）。
* **行尾统一 LF**：fix1/fix2 早先经 `Path.write_text()` 在 Windows 上写出 CRLF，导致 diff 退化成整文件替换；
  现已把候选规范化回 LF（与现役一致），并把两个脚本改成 `open(..., newline="\n")`，重跑不会再引入 CRLF。
  规范化后：diff 18 hunk / +328 / −32，候选 sha 见 §0。

### 4.2 一个**既有**自测 flakiness（不是本轮引入，已如实取证）

`selftest_music.py` 的 F 段（换一首）用的是**无种子** `random.Random`（`env_set()` 会清掉全部音乐 env，
包括 `AITOY_MUSIC_RANDOM_SEED`），而夹具池 `TAG_POOL_SIZE["happy"]=2`：当第二次抽到的 offset 落在 {1,2,3}，
页面只剩「刚放过的那首」⇒ `all_recent` ⇒ F3/F5 失败（有时 F7 因 `rows[1]` 不存在而 IndexError）。

* 现役基线 8 次重复：**2 次** F3/F5 失败（25%）。
* 候选 11 次重复：3 次同类失败（27%），与基线同量级。
* 固定种子后两侧都稳定通过（见下表），且逐字段复现同一采样：

```
seed=0  PREV T1 offs=[24,12,0] pick=9000002 / T2 offs=[6,3,0] reason=ok rows=2
        CAND T1 offs=[24,12,0] pick=9000002 / T2 offs=[6,3,0] reason=ok rows=2   ← 完全一致
seed=1  PREV 与 CAND 同为 T1 offs=[8,4,0] / T2 offs=[1] reason=ok rows=2
seed=2  PREV 与 CAND 同为 T1 offs=[3,1]   / T2 offs=[0] reason=ok rows=2

固定种子整跑：CAND 265/265 PASS（seed=1,2,7）；PREV 264/264 PASS（seed=1,2,7）
```

> 结论：F 段的不确定来自自测自身（无种子 + 2 首夹具池），与本轮改动无关；证据在
> `evidence/legacy-cand-selftest_music.txt` 与上面的重复实验。

## 5. 部署与回滚（**本轮不执行**；命令照抄 round10 已验证的模板，不是新写的）

现役文件（宿主）：`/opt/xiaozhi/patches/aitoy_music_route.py`（单文件 bind mount，容器内
`/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py`，ro=true）；compose：
`/opt/xiaozhi/docker-compose.cloud.yml`（project `/opt/xiaozhi`）；服务名 `xiaozhi-esp32-server`。

```bash
# 1) 候选与复核脚本先落到服务器 /tmp（不进挂载目录）
scp _music-r11c/aitoy_music_route.py root@<board>:/tmp/_mv11/aitoy_music_route.py
# 2) 前置闸门：候选 sha/大小 + 契约符号在 + 现役必须正好是冻结基线 0f583397/114658
#    邻居哈希（receiveAudioHandle.py / compose / .env）与健康、空闲门也要先过
# 3) 备份（唯一目录，私有）=> /opt/xiaozhi/backup/music-r11-$TS/（含 module/hook/compose/.env + 前后日志）
# 4) 原地写、保 inode：cat 候选 > /opt/xiaozhi/patches/aitoy_music_route.py （inode 必须不变）
# 5) 仅重建 voice：
docker compose -f /opt/xiaozhi/docker-compose.cloud.yml --project-directory /opt/xiaozhi \
  up -d --force-recreate --no-deps xiaozhi-esp32-server
# 6) 复核：宿主 vs 容器内 sha 一致、health=healthy、healthz 8000/8002/ota/8003、
#    邻居模块 sha 未变、容器内真解析探针（零网络）、台账/音频目录未动
```

**回滚 = 把备份文件写回 + 再 `--force-recreate --no-deps xiaozhi-esp32-server` 一次**；
只恢复文件不重建**不算**已回滚（进程里仍是新模块）。

## 6. 复现命令

```bash
cd C:/AITOY/_tmp/takeover-20261013/_music-r11c
python -m py_compile aitoy_music_route.py                 # 语法
python -X utf8 selftest_r11.py                            # 60 条断言（零网络、零等待）
python -X utf8 selftest_music_resume.py                   # 24 条入口级续播集成断言（含 PREV 对照）
python -X utf8 run_legacy_suites_r11.py _regress11 legacy-cand      # 8/8 套件
python -X utf8 run_legacy_suites_r11.py _regress11_prev legacy-prev # 对照基线
python -X utf8 repin_suites_r11.py --root _regress11 --sha <sha>    # 重钉（幂等）
git diff --no-index --src-prefix=a/ --dst-prefix=b/ PREV.py aitoy_music_route.py
```

## 7. 明确不做 / 未验证

* 不部署、不动服务器、不碰数据库/录音/台账；不引入任何新 API 轮次；不要求用户再点歌。
* 不改 177 人设/prompt；不改 stop/next 语义；不动音量（gain 0.25 与非音乐音量由 GAIN/INTENT 套件实测）。
* 未做真机播放验收；真机验收需要另行放行（本报告只给离线证据与部署/回滚模板）。
* 播放结束信号、暂停/续播能力缺失 ⇒ 见 §3.4 的能力边界，属另一任务。
