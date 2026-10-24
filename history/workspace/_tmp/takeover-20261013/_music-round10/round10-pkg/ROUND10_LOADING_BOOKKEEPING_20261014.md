# ROUND10：点播引导语 + 慢提示 + 交付簿记清账（单文件热修，只动音乐通路）

日期：2026-10-14（部署 16:01:53 CST，复核 16:02 CST）
授权：用户 m03465 §1 —— ① 「点歌后要等十几到二十几秒」要给用户一句确定性引导语；② 引导语在板端被念/上屏两遍（2026-10-14 14:48:02 实测）要治根因。
状态：**已部署并复核通过**（§7）；验收在容器内用真实 provider 分支跑通五场景（§5），真机体验仍待用户点一次（§8）。

## 1. 改动是什么（只做两件事）

唯一被改文件：`/opt/xiaozhi/patches/aitoy_music_route.py`（patches 目录是单文件 bind mount，原地覆盖保 inode）。

1) **确定性引导语 + 慢提示**
   - `LOADING_ZH`(`:193`) / `LOADING_GENRE_ZH`(`:194`)：点播受理后立刻说「正在给你找{mood}的音乐，大概要等十几到二十几秒，准备好就播放。」
   - `SLOW_ZH`(`:196`) + `SLOW_NOTICE_SECONDS = 25.0`(`:197`，模块常量，**无 env 开关**，`<= 0` 关闭)：预估上界之后仍未 ready，才补「这次加载有点慢，我还在准备。」
   - 唯一的布防点 `_arm_slow_notice` 在 `_handle_play` 内、**在引导语说完之后**（`:1957` 的 `_say` 之后于 `:1961` 布防）；交付段 `_cancel_slow_notice`(`:2124`) 取消未发出的提示，失败路径 `_fail_once` 也取消。
2) **交付簿记清账（重复引导语的根因修复）**
   - 交付段顺序固定：`_put(tts,_dto_file(sid,wav))`(`:2115`) → `_clear_tts_text(tts,sid)`(`:2122`) → `_cancel_slow_notice`(`:2124`) → `_put_last_action`(`:2125`)。
   - `_clear_tts_text`(`:1670`) → `tts.clear_tts_text(sid)`：交付音乐前把本 session 的待播文本清空，迟到的实时音频包再也补不出 FIRST。

**口径**：`AITOY_MUSIC_GAIN` 本轮仍**未设置**（沿用默认 0.25，未改音量）；未改随机策略、限流、意图解析、交付格式（30 s / 24 kHz / 单声道 / opus）、失败文案。

## 2. 交付物与哈希

| 项 | 值 |
| --- | --- |
| PREV（部署前现役 gain8，已冻结） | 8f1642d9a7081fddc78523d41cc7c5f29ee9813a879335fd7bd25617e82b856a（109630 B，2220 行） |
| 候选（本次安装） | 0f5833976267378313d5824cc0f0d941899b3e423198ef18ed26234bf66e8e28（114658 B，2303 行） |
| diff | round10_loading_bookkeeping.diff 8748 B / 7 hunks / +94 −11 / e2e48e86f2eeb1dfafbc866c2dce0996c71aeced799b8b32b7558193ba8e2f3b |
| 部署 / 复核 / 预检脚本 | _deploy_music_r10.sh e9f0137a… / _verify_r10.sh f254d45c… / _preflight_r10.sh e073676b… |
| 容器内解析+契约检查 | _parse_check_r10.py dda67921…（零网络零资源） |
| 五场景验收装置 | _accept_r10.py 5fba98d4e2c37b984a637cf190cfbb2de66b664c3deb6dd6752756e02f7f1d4f |
| 根因证明装置 | tests/_prove_dup_fix.py 25cf03b3…（真实 provider 实时分支 + 真实限流补丁 + 假合成 PCM） |

## 3. 根因证据（跑在真实 provider 分支上，不是推理）

`tests/_prove_dup_fix.py` 在 voice 容器内用**真实 provider 实时 TTS 分支 + 真实 `aitoy_reply_limit.py` + 假合成 PCM** 跑完整音乐回合（零网络、零计费、不碰真实台账/音频目录），抓设备侧 JSON 与 `provider._sentence_text_map`：

| 观测 | PREV（gain8） | 候选（round10） |
| --- | --- | --- |
| 设备侧 `tts/sentence_start` | **2 条**，同一句「好呀，给你放一首轻快的音乐。」（实测 312026.313 / 312029.142） | **1 条**「正在给你找轻快的音乐，大概要等十几到二十几秒，准备好就播放。」（312031.972） |
| `tts_states` | `[start, sentence_start('好呀…'), stop, sentence_start('好呀…')]` | `[start, sentence_start('正在给你找…'), stop]` |
| 交付后 `_sentence_text_map[sid]` | `'好呀，给你放一首轻快的音乐。'`（非空 ⇒ 迟到音频包会补 FIRST） | `None` |
| 迟到音频包之后 | —（已补发） | 仍 `None` |
| 音乐 opus 包 / STT 提示 / 台账行 / wav | 53 / 1 / 1 / 1 | 53 / 1 / 1 / 1 |

机制链（行号为现役代码）：`install_reply_limit` 把 `tts.store_tts_text` **永久**换成 `store_spoken_text`（`patches/aitoy_reply_limit.py:73-75`），于是交付前那次 `store_tts_text(sid, 曲名)` 实际写回**累积口播文本（引导语原文）**；迟到的实时音频包在 `core/providers/tts/huoshan_double_stream.py:526-536` 取到非空文本 → 补发 FIRST → `core/handle/sendAudioHandle.py:30-43` 只对 FIRST 发 `sentence_start` ⇒ 板端同一句上屏两次。候选改为交付时清账，链条在第一步就断掉。

## 4. 独立证明（不依赖生成器）

`_apply_round10_diff.py` 自己解析 diff：正向打到 PREV、反向打到候选，两次都逐字节重构出对方——`APPLY_ROUND10 OK forward/backward byte-identical`，且新增行仅引导语/慢提示/清账相关（AST 级断言见 §6 t01）。

## 5. 验收（容器内五场景，真 provider 网络 + 合成连接）

场景 `0=非音乐文本不抢`；`A=候选+默认 25 s`；`B=候选+SLOW_NOTICE_SECONDS=1.0`；`C=**PREV 对照**+默认`；`D=候选+1 s 慢提示+1.2 s 后「停止播放」`（D 用合成慢探针，不依赖外部数据）。每场景独立进程（模块级 `_LAST_CALL`/`_PAGE_CACHE` 隔离），provider 因页面无 CC-BY/BY-SA 曲目而如实失败时最多重试 3 次。

结果（evidence/t10-accept-r10-v6.log、t11-accept-scenarios.txt）：`SCENARIO 0` PASS(a1)、`A` PASS(a1)、`B` 第 1 发 `no_track_this_attempt`（该页无可放曲目，模块如实走 FAIL_ZH）→ 第 2 发 PASS、`C` PASS(a1)、`D` PASS(a1)；`SCEN_FAILED=0`、`ACCEPT_R10_ALL=PASS`。关键断言：A/B/D 均「1 FIRST + 1~2 TEXT + 1 FILE（在 LAST 前）+ 1 LAST」，**LAST 时点文本表已清**、`cleared==[sid]`、终态文本表空、引导语里无曲名、台账 `gain 0.25 delivered:true`+四相位 timings。

**PREV 对照（C）**：`C_LEFTOVER_AFTER=['好呀，给你放一首轻快的音乐。']`、`cleared==[]` —— 交付后文本表仍残留引导语，正是 §3 的现场复现；候选同场景 LAST 时点为 `[]`。

数据面：验收前后生产台账仍 **3 行**、音频仍 **3 个**（`PROD_LEDGER_UNCHANGED=yes` / `PROD_WAV_UNCHANGED=yes`）。

## 6. 回归（九步全绿，transcripts 见 evidence/t01..t09）

| 步骤 | 结果 |
| --- | --- |
| t01 independent diff applier | APPLY_ROUND10 OK forward/backward byte-identical |
| t02 selftest_music.py | SELFTEST PASS 264/264 |
| t03 selftest_music_loading.py（本轮新增套件） | LOADING PASS 64/64 |
| t04 selftest_music_gain.py | GAIN PASS 110/110 |
| t05 test_music_round4.py | ROUND4 PASS 72/72 |
| t06 review_concurrent_claim_repro_codex.py | stt_order=['NEW'] old_overwrote_new_sid=False |
| t07 selftest_music_intent.py | INTENT PASS 148/148 |
| t08 integration_starttochat_music.py | INTEGRATION_MUSIC PASS 85/85 |
| t09 check_logger_placeholders.py | LOGGER_CHECK PASS 6/6 |
| 汇总 | ROUND10_ALL PASS bad=0（t15） |

另：容器内 `_parse_check_r10.py`（AST 结构 + 音量矩阵 10 例 + 意图正负例 + hook 绑定）`PARSE_CHECK_R10 PASS bad=0`、`HOOK_BINDING_OK True`（部署脚本与复核脚本各跑一次，t12/t13）。

## 7. 部署与复核（已执行）

1. 硬门：候选 sha/大小、现役 == PREV、hook/compose/.env 冻结哈希、`AITOY_MUSIC_GAIN` 未设置、`ESTABLISHED_800X=0`、近 2 分钟业务日志 0 行、voice healthy、loadavg 0.00 → `IDLE_GATE_OK`。
2. 唯一私有备份 `/opt/xiaozhi/backup/music-r10-20261014-160153/`（700）：`aitoy_music_route.py.before-r10` = 8f1642d9…、hook/compose/env 冻结副本、部署前 5000 行容器日志、`BACKUP-SHA256.txt`；备份模块 sha 与 PREV 一致。
3. `cat STAGE > MODULE` 原地覆盖：`MODULE_INODE_BEFORE=130935 → AFTER=130935`（bind mount 单文件不被换掉），写后 sha == 候选。
4. `docker compose config -q` → 仅 `up -d --force-recreate --no-deps xiaozhi-esp32-server`；30×2 s 轮询转 healthy。
5. 宿主 vs 容器对账：`CONTAINER_MODULE_SHA=0f583397…`、`CONTAINER_HOOK_SHA=45652540…`（真挂载非 fallback）；四容器 healthy、healthz 8000/8002/8002-ota=200（web=404 与部署前一致）；`TRACEBACK_LINES=0`、`MUSIC_LOG_LINES=0`；`MUSIC_GAIN_ENV_AFTER=unset`；邻居 5 模块（news/city_weather/lighting/local_route/reply_limit）sha 全部未变；台账 3 行、wav 3 个未动。
6. 部署后只读复核 `_verify_r10.sh`（t13）：`HOST_MODULE_SHA=0f583397…`、`LOADING_CODE_LINES=3`/`CLEAR_TEXT_CODE_LINES=3`/`GAIN_CODE_LINES=2`、`CONT_RESTARTS=0`、`LAST_LEDGER_TIMINGS={probe:3412, download:11282, transcode:79, ready:14775}`（上一首历史行，仅存档不解释）、`POST_VERIFY_R10_DONE`。
7. 部署后只读预检 `_preflight_r10.sh`（t14）：模块 114658 B / 2303 行、`LOADING/CLEAR/SLOW=3`、容器内 sha == 宿主 == 候选、空闲门 `ESTABLISHED_800X=0`（`RECENT_BUSINESS_LINES_2M=16` 是本次容器重启的启动日志，非设备流量）。

## 8. 边界与未验证项（诚实分列）

- **真机未验证**：部署与复核期间 `ESTABLISHED_800X=0`（没有设备连接），所以「板端是否只上屏一次」「引导语停顿是否自然」「25 s 慢提示是否够早/够晚」都要等用户真机点一首才能确认。§3 证明的是主机侧只发一条 `sentence_start`、文本表交付后为空——板端上屏由主机侧 JSON 决定，但真机仍未跑。
- **慢提示无 env 开关**：`SLOW_NOTICE_SECONDS` 是模块常量，要调 25 s 只能再改文件（下一轮若要调，建议加 `AITOY_MUSIC_SLOW_NOTICE`）。
- **失败路径不清账（有意）**：provider 这一页没有任何 CC-BY/BY-SA 曲目时，模块如实说失败句并**保留**该 session 文本表（失败句就是当前要说的话）——所以验收 B 第一发 6 条 BAD 是数据条件触发，不是回归；重复上屏的修复只在**交付**路径生效。
- **引导语是区间表述**：「十几到二十几秒」不承诺精确倒计时；实测一次点播 `ready_ms` 6.5–14.8 s（A 场景两发），慢提示阈值 25 s 相对宽松，宁可少打扰。
- 本轮**不改**：设备音量、对话 TTS 音量、唤醒问候、其它 FILE 通道、灯控/天气/新闻/本地线路、随机策略、限流（`AITOY_MUSIC_MIN_INTERVAL` 验收期间未设置，即默认 5.0 s）。
- 回滚：`cat /opt/xiaozhi/backup/music-r10-20261014-160153/aitoy_music_route.py.before-r10 > /opt/xiaozhi/patches/aitoy_music_route.py` + 同 §7.4 重建 voice。

## 9. 复现

    cd C:/AITOY/_tmp/takeover-20261013/_music-round10
    python _apply_round10_diff.py            # 双向逐字节校验
    python _run_all_round10.py               # 九步全量复跑（transcripts 落 evidence/t01..t09）
    python _mk_sha256sums.py && python _check_sums.py
    # 服务器侧（只读复核 / 只读预检）：
    sudo -n bash /tmp/_mv10/_verify_r10.sh
    sudo -n bash /tmp/_mv10/_preflight_r10.sh
