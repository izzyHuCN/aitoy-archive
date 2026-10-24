# LISTEN-RUNSHEET-B9B7 —— 唯一一次真机试听：时间轴执行单

用途：窗口内**照着从上往下走**。本单把三份已有文档串成时间轴——`OPERATE-B6.md` §1 九条（怎么做/预期）、
`LISTEN-KIT-B9B7.md` §7/§8（应有话术 + 每条该跑哪条命令看什么）、`RECORD-LISTEN-B9B7.md`（逐格填空）。
总预算 **35–40 分钟**（部署 1–2 min + 试听 30–35 min）；**一次设备动作可同时填多格**，见 §8 映射表。

## §0 T−10 min：窗口前只读八件事（不改任何东西）

```bash
# 1) 最后一次预演 + 现状自证（期望 rc=0 且出现 WINDOW_PLAN_OK 与 WINDOW_DRY_OK；注意它不是严格只读——只写暂存面，见后注）
sudo -n bash /tmp/final-deploy/_host_window_run.sh dry
# 2) 记窗口起点（之后每个动作前再 mark 一次）
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh mark before
# 3) 容器本地时间口径确认（日志时间戳 = 本地时间 UTC+8，不是 UTC）
sudo -n docker exec xiaozhi-esp32-server date '+%Y-%m-%d %H:%M:%S'
# 4) 暂存面逐行核对（只读；期望末行 STAGE_VERIFY_OK 且 rc=0）
#    先自证核对器本身：期望 28a89e0468bf13e25ef0b0eb98f83cfb655dd02cd8ac77ec2d102655186b6c8c（3,438 B）= 第 24 轮被审查版；hash 不符就别信它的结论（第 39 轮真机实测值）
sudo -n sha256sum /tmp/stage-verify.sh
sudo -n bash /tmp/stage-verify.sh
# 5) 档位生效值自证（只读；上窗前期望 MAX_SECONDS_EFFECTIVE 30.0，go 之后期望 300.0/180.0/240.0）
sudo -n docker exec -i xiaozhi-esp32-server python3 - <<'PY'
import os, re
P = '/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py'
src = open(P, encoding='utf-8').read()
consts = '\n'.join(l for l in src.splitlines() if re.match(r'^(ENV_MAX_SECONDS|DEFAULT_MAX_SECONDS|HARD_MAX_SECONDS)\s*=', l))
fn = re.findall(r'^def max_seconds\(\)[^\n]*:.*?^    return max\(1\.0, min\(value, HARD_MAX_SECONDS\)\)', src, re.S | re.M)[-1]
exec(consts + '\n' + fn, globals())
print('MAX_SECONDS_CONSTS', consts.replace('\n', ' | '))
print('MAX_SECONDS_ENV', repr(os.environ.get(ENV_MAX_SECONDS)))
print('MAX_SECONDS_EFFECTIVE', repr(max_seconds()))
PY
# 6) 音乐通路自证：总开关 / Jamendo key 有无 / MAC 白名单（只读；三个都不改东西；**必须带 `-i`**，否则 docker exec 不接 stdin、python 读到空脚本 ⇒ 静默 rc=0 无输出）
sudo -n docker exec -i xiaozhi-esp32-server python3 - <<'PY'
import os, re
raw = os.environ.get('AITOY_MUSIC')
print('MUSIC_SWITCH', repr(raw), (raw or '').strip().lower() in ('1','true','yes','on'))
cid = (os.environ.get('AITOY_JAMENDO_CLIENT_ID') or '').strip()
print('JAMENDO_CLIENT_ID', 'set' if cid else 'MISSING', 'len=%d' % len(cid))
print('MUSIC_AGENT', repr(os.environ.get('AITOY_MUSIC_AGENT')))
src = open('/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py', encoding='utf-8').read()
print('TARGET_MAC', re.search(r'^TARGET_MAC = "([^"]+)"', src, re.M).group(1))
PY
# 7) 台架板在线（只读；两条独立证据：TCP 会话 + 连接日志。期望 DEVICE_ESTABLISHED/CONN_LINES/BOARD_MAC_LINES 三者 ≥1；全 0 ⇒ 板子不在线，先上电唤醒再进 §0.5）
sudo -n docker exec xiaozhi-esp32-server python3 -c 'rows=[l.split() for f in ("/proc/net/tcp","/proc/net/tcp6") for l in open(f).read().splitlines()[1:]]; hit=[p for p in rows if p[1].endswith(":1F40") and p[3]=="01"]; print("DEVICE_ESTABLISHED", len(hit)); [print("   ", p[1], "->", p[2]) for p in hit[:5]]'
sudo -n docker exec xiaozhi-esp32-server sh -lc 'L=/opt/xiaozhi-esp32-server/tmp/server.log; echo "CONN_LINES $(grep -cF "conn - Headers" $L)"; echo "BOARD_MAC_LINES $(grep -cF "d0:cf:13:31:63:d4" $L)"; wc -l < $L'
# 8) 冻结候选隔离自证（只读；「近期过滤」独立冻结件 6c9f7b51… / 136,680 B 不该出现在任何一面。上窗前期望 0 / 0 / 1 / 1；
#    go 之后第 4 条应从 1 变 0，第 3 条仍是 1。第 43 轮只读实测：evidence/final-deploy/freeze-separation-r43.txt）
#    含单引号与中文 ⇒ 建议写进临时脚本再 scp 执行（pwsh 外层单引号里不能再嵌单引号）；grep -c 计数为 0 时 rc=1，不是失败
sudo -n bash -c 'find /opt/xiaozhi /tmp/final-deploy -type f -size -600k -print0 | xargs -0 -r sha256sum | grep -c "^6c9f7b51302857b3cf579fe5d8ef509651a4f4516a9bd9b19074ab1f6131e6e1"'
sudo -n grep -rIl -F 'ALL_RECENT_EXHAUSTED_ZH' /opt/xiaozhi /tmp/final-deploy | wc -l
sudo -n grep -c -F '这些最近都放过了，想听别的再跟我说。' /tmp/final-deploy/patches/aitoy_music_route.py
sudo -n grep -c -F '最近都放过这些了，等会儿再换个新的给你。' /opt/xiaozhi/patches/aitoy_music_route.py
```

- **前七条本身已「照单实跑」自测（第 38 轮；面外证据 `evidence/final-deploy/checklist-selftest-r38.txt`）**：把手上面这段代码块**机械抽出**成 7 个条目文件（逐字节等于单上原文）后逐条实跑两遍 —— **七条 rc 全 0、整轮 1 秒**，生产指纹（compose / 宿主三件 / 容器 `state=… health=… restarts=… started=…` / `.env` 尺寸+时间 / 备份计数）BEFORE 与 AFTER **逐字相等**。第一遍抓出一条**静默**缺陷：第 6 条当时缺 `-i`（`docker exec … python3 - <<'PY'`）⇒ `docker exec` 不接 stdin、容器内 `python3 -` 编译空脚本、**rc=0 却零输出**（已修；同一条现在打 `MUSIC_SWITCH '1' True` / `JAMENDO_CLIENT_ID set len=8` / `MUSIC_AGENT 'ag_rabbit_r26_zh'` / `TARGET_MAC d0:cf:13:31:63:d4`）。⇒ 窗口前跑这段时，**任何一条 rc≠0、或本该有输出却是空的，都要当场停下查**；空输出不是「没事」。
- **全单命令面已实跑清点（第 39 轮；面外证据 `evidence/final-deploy/command-surface-sweep-r39.txt`）**：把本单**其余所有可执行命令**（§0 第 4 条这道闸门、§0.5/§2/§7 的 `mark`/`snap`/`report`/`all` 实例、以及三种用法错）在真机逐条实跑 18 步，rc 与失败码与单上写的一致：`report <标签> now` ⇒ `LISTEN_REPORT_FAIL no-such-mark now` **rc=3**（§4 B3 那条提醒由此实证）、无参/缺标签 ⇒ rc=2 用法、`_host_window_run.sh bogus` ⇒ `UNKNOWN_ARG bogus` rc=2、`_host_final_deploy.sh plan` ⇒ rc=0、`dry` ⇒ rc=0。**唯一没跑过的是 `go`（写生产）与 §3–§6 需设备/曲目的试听条目** ⇒ 除这两类，单上已无「从未跑过」的命令。
- **第 4 条是暂存面闸门**（第 24 轮加固，证据 `evidence/final-deploy/stage-verify-r24.txt`）：把宿主 `/tmp/final-deploy/` 里的件逐行比回 `SHA256SUMS-B9B7.txt`——期望 `payload_ok=33 bad=0` + `STAGE_VERIFY_OK`，`STAGE_VERIFY_STATE absent` 才表示这是**第一次** `go`（若 `present`，说明已经 apply 过，先查上次发生了什么再决定）。打 `STAGE_VERIFY_FAIL`／`bad>0`／`MISSING` 就**别 go**：宿主上要执行的脚本或载荷已不是被审查过的那一份。该命令只读，可反复跑。
- **起点标签别用旧的**：`/tmp/final-deploy/listen-marks/` 里已有 `boot/t0/t1/t2`（01:0x 预演残留，其中 `t0/t1` 还是旧版 `mark` 写的、只有 epoch 没有 `local` 行）——窗口一律从你刚打的 `mark before` 起算（`report before`），别用这些旧标签当窗口起点。
- **这一条 `mark before` 有两种命运**：`go` 的第 5 步会**覆盖**它，把起点推到 T+0（第 29 轮假台 M1：真脚本在场时 `before.stamp` = 31 B / 两行 = epoch + 本地时间）；若第 5 步没落盘，你 T−10 打的这一次仍然有效（起点更早、窗口更宽，允许，不算异常）。⇒ **起点取「最后一次 `mark before`」**，报告一律用 `report before`。
- **档位含义与生效值（第 26/28 轮实证）**：`AITOY_MUSIC_MAX_SECONDS` 在 B7 **上窗前不起作用**（当前 live 路由件把上限写死 30 s，env 填 180/240/300/600 都被夹成 30）；上窗后未设该行 = **300 s**。所以「想要 180/240」只能在上窗前改 compose/`.env`（= 改计划）；只改 `.env` 不重建容器则容器里仍是旧值（`--force-recreate` 才生效）。依据 `evidence/final-deploy/tier-env-plumbing-r26.txt`。**生效值直接看上面第 5 条**：上窗前应为 `MAX_SECONDS_CONSTS … DEFAULT_MAX_SECONDS = 30 | HARD_MAX_SECONDS = 30` + `MAX_SECONDS_EFFECTIVE 30.0`（第 28 轮宿主实测，2026-10-16 02:54 CST）；`go` 之后应为 `DEFAULT_MAX_SECONDS = 300 | HARD_MAX_SECONDS = 600` + `MAX_SECONDS_EFFECTIVE 300.0`（未降档）/`180.0`/`240.0`（已按点头改档）。依据 `evidence/final-deploy/tier-bytes-and-probe-r28.txt`。
- **第 7 条「台架板在线」怎么读（第 37 轮实测，`evidence/final-deploy/gate-timing-and-device-online-r37.txt`；面外）**：TCP 面 = 容器 `/proc/net/tcp` 里 local `:1F40`(=8000) 且 `st=01` 的行（与固件、日志级别都无关，最硬）；日志面 = `core/connection.py` 是挂载件（compose `:83`），它把 headers 整字典打进 INFO（`:218-220` `{client_ip} conn - Headers: …`，`device-id` 头就是 `_mac(conn)` 读的那个值）⇒ `BOARD_MAC_LINES` 直接数「台架板连过几次」。**03:39 实测三者全 0（板子不在线）**；窗口内看 `docker logs` 会被 `[aitoy-mtrim]`（每 30 s 一行）占满，日志一律看 `tmp/server.log`。
- **第 8 条是「冻结候选隔离」自证（第 43 轮，面外证据 `evidence/final-deploy/freeze-separation-r43.txt`）**：近期过滤那件独立冻结候选（`6c9f7b51302857b3cf579fe5d8ef509651a4f4516a9bd9b19074ab1f6131e6e1` / 136,680 B，只活在本地 `_music-r11c/` 三份同 sha 副本里）**不该**出现在任何一面上——2026-10-16 04:27 CST 只读实测：`FROZEN_SHA_HITS /opt/xiaozhi = 0`（扫 810 文件）、`/tmp/final-deploy = 0`（扫 46 文件）、冻结独有标记文本两面各 0、容器内 0（CID `aa716998e409`）；暂存件 = 新文案 1 / 旧句 0、现役件 = 旧句 1 / 新文案 0；**反向**也成立（冻结件与现行 R12-FINAL 系都没有 B7 的 `_handle_pause`/`RESUME_GONE_ZH`）⇒ 窗口内 `go` 只可能装 `a4d907e3…`，装不上冻结版。**顺带得到用户可听的判别器**：同一个 `ALL_RECENT_ZH` 有三处并存文字——现役 `96ddf454…` `:255` 旧句「最近都放过这些了，等会儿再换个新的给你。」、待部署 `a4d907e3…` `:297` 新句「这些最近都放过了，想听别的再跟我说。」、冻结件 `:205` 第三句「这次抽到的曲目都是最近放过的，先不重复放了。」⇒ 上窗前设备说**旧句属正常**；`go` 之后仍说旧句 ⇒ **部署未生效**（先看 §2 的 `EXPECT_STATE route=`，再看第 5 条档位）。
- **第 1 条 `dry` 不是严格只读（第 44 轮读脚本核实，面外）**：`_host_window_run.sh` 在跑任何一步之前就 `mkdir -p "$STEPS"`（`$BASE/window-steps`）并把 `$WLOG`（`$BASE/window-<TS>.log`）**截断新建**（`_host_window_run.sh:54-55`），plan 步骤再写 `window-steps/plan.out`（`:61`）⇒ 跑完暂存面**顶层项数 19→20**（多一个 `window-<TS>.log`；`window-steps/` 已存在、只是覆写）。**生产零写入**（`/opt/xiaozhi` 与 compose 都不碰）、闸门仍绿；所以「顶层 19 项」这个数要在跑 `dry` **之前**读，跑完按 20 项读，别当成异常。真正严格只读的窗口前动作是第 3/5/6/7/8 条。
> 
> **音乐通路自证（第 33 轮实测，`evidence/final-deploy/music-path-preflight-r33.txt`）**：「放了歌不出声」的第一嫌疑不是 B7，而是**两道静默闸门**——`route_music_command` 先看总开关 `enabled()`（`AITOY_MUSIC` 必须 `1/true/yes/on`，compose 里是 `${AITOY_MUSIC:-0}` **默认关**），再看设备标识是否等于 `TARGET_MAC = "d0:cf:13:31:63:d4"`（`:202`，取自 WS 握手头 `device-id`）；**两处不匹配都直接 `return False`、一行日志都不打**。03:17 CST 只读实测：开关 `'1'` truthy、`AITOY_JAMENDO_CLIENT_ID` 已设（len=8）、`.env` 里 `AITOY_MUSIC`/`AITOY_MUSIC_AGENT`/`AITOY_JAMENDO_CLIENT_ID` **各 1 行**、`AITOY_MUSIC_MAX_SECONDS` **0 行**、容器内 `TARGET_MAC` 与现役件/候选件同值；现役件已产出 **9 条台账**、最近一次真实交付 `2026-10-15 01:24:23 delivered=True`（凭据与外网通路都活）；容器自 00:34:28 启动后日志只有 12 行启动信息、**零音乐活动**（设备此刻不在线，试听前先上电联网）。⇒ 第 6 项任一值不对（开关变 0 / key 变空 / 现场板子 MAC 与 `TARGET_MAC` 不符）就先修这一项再开始试听；改 env 要 `--force-recreate` 才生效，而 `/opt/xiaozhi/.env` **不在 `rollback` 的还原范围里**（第 31 轮）。
- **窗口期谁会碰容器（第 27 轮实测）**：宿主有两个每分钟（相位都落在 HH:MM:35）的 root systemd timer——`aitoy-memguard`（阈值 soft 4600 / hard 5300 MiB，实测容器 1293 MiB ⇒ 不会触发）与 `aitoy-watchdog`（只在 `State.Running!=true` 或 health 连续 2 分钟 `unhealthy` 时动手）。两者都**只操作容器、不写任何文件、不参与交付判据**（判据只看 `status=running health=healthy*`）。`--force-recreate` 有几秒空档，万一恰被 watchdog 撞上，它会在 `watchdog.log` 留一行 `docker start`——**幂等、无害、不算部署失败**；**不要为窗口去停这两个 timer**（它们是展会兜底）。
- 设备与场地：上电联网（先随便唤醒一次确认在线）、环境安静、手机秒表就位、音量维持验收口径（**gain 0.25 不动**）。
- **板侧前置**（决定 ④/⑨/B7-1/B7-2 的结论强度）：`FIRMWARE-B6.md` §2 四项若未落地，则这些条目只能判「**云侧有没有正确执行**」；
  板端**没听见**不算云侧缺陷（`OPERATE-B6.md:33`、`FIRMWARE-B6.md:18-23`）。
- 试听期间**不改任何配置、不部署、不重启**（除 §9 的回滚动作外）。
> ⏱ **下一节 §0.5 是 1 分钟的单点前置验收（数据面动作，不是纯只读）**：把「放了歌没声」的三态判决提前到部署之前，避免 20–30 min 盲听。

## §0.5 T−2 min：单点前置验收（1 分钟；**数据面动作**：新增 1 行台账 + 1 个音频文件）

> 为什么要有这一节：第 33 轮查明路由有**两道静默闸门**（`enabled()` 关 / `TARGET_MAC` 不匹配都直接 `return False`，**一行日志都不打**）。所以「没声」必须先被拆成三种原因，否则 30 分钟试听可能只是白听。判据在现役件与候选件上**都成立**（行号：现役 `aitoy_music_route.ENTRY-CAND.py:3134/3136/3140`、候选 `aitoy_music_route.B7-PAUSE.py:3776/3778/3782`）。

```bash
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh mark pre    # 记起点
# → 让台架板（d0:cf:13:31:63:d4 / ag_rabbit_r26_zh）说一句点歌口令，等 20–40 s
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh all pre     # snap + report（含台账增量与日志窗口）
```

| 看到什么 | 判据（三态） | 动作 |
| --- | --- | --- |
| `MARK[aitoy music]=0` 且 `LEDGER_WINDOW n=0` | **请求根本没进路由**：两道静默闸门之一挡住了（总开关 / 设备 MAC） | 先跑 §0 第 6 条确认 `MUSIC_SWITCH … True`；再核对台架板 MAC **必须是 `d0:cf:13:31:63:d4`** → 修这一项，别怀疑 B7；MAC 本身上报值**已由设备侧实证**（第 42 轮：真实会话元数据 `mac_source=device_id` 读到 `d0:cf:13:31:63:d4`，且账本 9/9 `delivered=True`，见 `evidence/final-deploy/device-identity-proof-r42.txt`）⇒ 状态 1 先怀疑**总开关**或**设备上报格式变了**（冒号/分隔符；闸门只做 `.strip().lower()`、不改分隔符），别怀疑「这台板子不是白名单那台」 |
| 有 `[aitoy music] play agent=… mood=… genre=… sid=…`，但没有 `delivered track=` | 请求已进路由，**下游失败**（Jamendo / 解码 / 交付） | 看同窗口的 `jamendo fetch failed` / `jamendo status=` / `play failed:` / `music withheld` 行，按 §9 阶梯走 |
| 有 `delivered track=… gain=0.25 …` 且 `LEDGER_WINDOW n=1` + `delivered=true` | **整链证明**：搜曲 → 下载 → 转码 → 交付全通 | 可以进 §1 |

* 判据行在**两件**里都在（都是 INFO 级、会落盘；`_host_listen_evidence.sh:8` 已注明 DEBUG 不落盘）：现役件 `[aitoy music] play agent=`（`:3325`）、`[aitoy music] delivered track={} … offsets={} gain={} bytes={}`（`:3550`）；候选件 `play agent=`（`:3989`）、`delivered track={} … segments={} offset_ms={} gain={} bytes={}`（`:4547`）。**字段名略有差别**（现役 `offsets=`，候选 `segments=/offset_ms=`），别把它当成「行为变了」。
* **`go` 之后 1 分钟内再做一次**（`mark post` → 点歌 → `all post`）：期望同样出 `delivered track=…`，但这次应是**候选件**的字段形状，且 `gain=0.25`（边界未动）、§0 第 5 条 `MAX_SECONDS_EFFECTIVE` 已随档位变化。
* **诚实标注**：这一步不是只读——它会让生产栈真的放一首歌（`data/aitoy_music_ledger.jsonl` +1 行、`data/aitoy_music/` +1 文件）。若要求上窗前**连数据面也只读**，就把整段挪到 `go` 之后（只用 `post` 标签），代价是「通路能不能出声」这个未知要等到部署完成后才第一次被验证。
* 身份已定案（四源一致，证据见 `evidence/final-deploy/identity-and-smoke-r34.txt`）：`tools/board-registry.csv:5`、`测试板台账.md:14`、`app/云侧交付_D1_设备归属_20261014/云侧核实_设备归属_20261014.md:59`、compose `:68` `AITOY_MUSIC_AGENT=${AITOY_MUSIC_AGENT:-ag_rabbit_r26_zh}`。`64:4c` 是**另一台**设备（`docs/开发稳定性_20261010_冷启动唤醒_IO14_灯圈.md:19`：昨日 skeleton_r31/en 不在场），文档示例里出现它**不是笔误**。

## §1 T+0：部署（一条命令，40–70 s）

```bash
sudo -n bash /tmp/final-deploy/_host_window_run.sh go
```

| 项 | 期望 |
| --- | --- |
| 四标记 | `FINAL_PLAN_DONE` → `FINAL_DEPLOY_OK` → `FINAL_VERIFY_OK` → `POSTDEPLOY_OK verdict=DEPLOYED_B9B7` |
| 退出码 | `0` 全绿；`4` plan 未过 / `5` apply 未过 / `6` verify 未过 / `7` 复核未过 / `2` 用法错 |
| 落地三件 | 宿主与容器同 sha：B7 `a4d907e3…` + 核心 `5bb3f075…` / `338cca5f…` |
| 失败时 | 打 `WINDOW_STOP step=<plan|apply|verify|postcheck> rc=<码>` + `WINDOW_HINT`；apply 失败若已自动回滚会打 `WINDOW_NOTE … AUTO_ROLLBACK_OK`，回滚未过则打 `AUTO_ROLLBACK_FAILED step=…` |

（等价分步：`_host_final_deploy.sh apply` + `_host_post_deploy_check.sh --expect-deployed` —— 窗口里**不必手跑这两条**，`go` 已代跑；`RECORD-LISTEN-B9B7.md` §0 的「部署命令与结果 / 部署后复核」两行，就填 `/tmp/final-deploy/window-<ts>.log` 里的 `FINAL_DEPLOY_OK` 与 `POSTDEPLOY_OK verdict=DEPLOYED_B9B7`。）
> **部署后判据可单独复跑（第 41 轮排练实测，`evidence/final-deploy/postdeploy-rehearsal-r41.txt`；面外）**：`go` 已代跑第 4 步；想自己再确认一次就跑 `sudo -n bash /tmp/final-deploy/_host_post_deploy_check.sh --expect-deployed` —— 部署后世界实测 `POSTDEPLOY_OK verdict=DEPLOYED_B9B7`、**rc=0**，且它是**真在跑套件**（B9 两套件 42/22 + B7 五套件 148/541/28/212/436，`checks_failed=0`；往套件里注入一个红立刻 rc=1）。**rc 语义**：rc=**3** ⇒ 三件没上齐（打 `POSTDEPLOY_NOT_DEPLOYED verdict=…`，窗口前误跑也是这一档）；rc=**1** ⇒ 真有问题（打 `POSTDEPLOY_FAIL`，正文另有 `SHA_MISMATCH host!=cont …` / `CORE_STATE_UNKNOWN` / `LIVE_*_RC … expect=0`）；rc=**2** ⇒ 参数写错（`UNKNOWN_ARG`）。⚠️ **rc=3 会遮住「其实有失败」**（脚本顺序：先判部署态、后判检查结果）⇒ 即使看到 3，也扫一眼正文有没有 `POSTDEPLOY_FAIL`。这条**不是只读**（只写容器 `/tmp/postdeploy-check`、不碰宿主与 compose，与 §2 那条同源），可反复跑；任何一档异常都先按 §9 停机留档，别继续试听。

> **全链已在 Linux 上排练过（第 36 轮，`evidence/final-deploy/linux-rehearsal-r36.txt`；面外）**：用真 compose 字节 + 真暂存件 + 假 docker 在 `/tmp/rb36` 把 `plan→apply→verify→postcheck→rollback` 四例跑出 **40/40 断言全过、0 失败**，生产快照前后逐字相等。两处实机口径先记住：
门禁时序与**台架板在线**判据（第 37 轮，面外）：`gate-timing-and-device-online-r37.txt` —— 健康探针 = 纯 TCP 双端口（`/health-python.sh`）、启动实测 ≈5 s、`GATE_WAIT=120` 有 3–20× 余量但严于 docker 的 `start_period=180 s`（含 rc 9→5 的补救命令）；「板子在线」= 容器 `/proc/net/tcp` 里 `:1F40` + `st=01`，日志面 `conn - Headers:` 里认 MAC（03:39 实测全 0）。
> ① **apply 门禁失败时部署脚本退 9、窗口退 5**：日志会打 `GATE_FAIL container sha mismatch` / `AUTO_ROLLBACK_BEGIN reason=gate_failed code=9` / `AUTO_ROLLBACK_OK pre_state_restored`，窗口打 `WINDOW_STOP step=apply rc=9` 但**自身 rc=5**（就是下表「5 apply 未过」）。
> ② **档位行在回滚基线之内**：先 `tier-apply set 180`（12,792→12,856）再 `go`（→13,334）再 `rollback` ⇒ 回到 **12,856/`c47ec582…`**、`AITOY_MUSIC_MAX_SECONDS` 行**仍在**（回滚只撤 apply，不撤 T−10 的档位改动）。
> ③ **时序与门禁余量（第 37 轮实测）**：apply = `up -d --force-recreate` → `sleep 8` → 门禁每 2 s 轮询、上限 `GATE_WAIT=120`。容器启动实测 **≈5 s**（`State.StartedAt 00:34:28.07` → `Websocket地址是 ws://…:8000/` 于 `00:34:33`），健康探针是**纯 TCP 双端口连通**（`/health-python.sh`：8000+8003，每次 ~14 ms，`interval=30s`）⇒ 正常 **10–35 s** 就会打 `FINAL_DEPLOY_OK`（§1 标题的「40–70 s」含 verify + post）。
> ④ **门禁比 docker 的 `start_period` 更严**：healthcheck `start_period=180 s` > 门禁 120 s。若真见 `GATE_FAIL health=status=running health=starting …`，那是**门禁超时、不是部署坏了**（自动回滚会把 compose/补丁/容器复原，脚本 rc=**9** / 窗口 rc=**5**）；补救 = `GATE_WAIT=240 sudo -n bash /tmp/final-deploy/_host_final_deploy.sh apply` 重跑一次 —— 自动回滚已复原，这次仍算「第一次 apply」（下面「只跑一次」针对的是 `go` 成功之后再 `go`）。
> **只跑一次**：`go` 成功后**不要再跑第二次** —— 第二次 `apply` 会把回滚基线重置成「已部署态」，此后 `rollback` 仍然打 `ROLLBACK_OK` 却**什么都不回退**（第 20 轮 R2 实测：宿主/容器停在 `[5bb3f075 338cca5f a4d907e3]`）。要撤回就直接 `rollback`。
> **别手动删备份**：`/tmp/final-deploy/backup-<ts>/`（三个宿主件）与 `/opt/xiaozhi/docker-compose.cloud.yml.bak.<ts>` 是回滚的**唯一依据**；删了 `rollback` 只能退 3（`ROLLBACK_NO_BACKUP` / `ROLLBACK_RESTORE_FAILED`，且不会改动任何文件）。
> **apply 会改 compose（预期）**：apply 第 2 步 `compose_ensure` 会插入 5 行 `# [17]` 注记，**且总是重写整个文件**——程序里 `changed = True` 是**无条件**置真，所以它**永远**打 `COMPOSE_EDIT mode=insert total_lines=…`：`mode=insert` **不能**当作「文件被改过」的证据，只有字节/行数算数。锚点缺失时打 `ANCHOR_MISSING …` 并退 3（文件不动），部署脚本据此走 `auto_rollback`。
>
> 第 28 轮对归档件逐字节复算的两种档位期望（`evidence/final-deploy/tier-bytes-and-probe-r28.txt`，四例 rc=0 且与 compose 归档件逐字节相等）：
>
> | 情形 | apply 前 | apply 后 | `total_lines=` |
> | --- | --- | --- | --- |
> | 默认档（= 现生产，未插档位行） | 12,792 B / `00102cfc…` | **13,270 B / `703485de…`** | 211 |
> | 已插档位行（300，R28 实测） | 12,856 B / `0d9a405d…` | **13,334 B / `94153ebf…`** | 212 |
> | 已插档位行（240） | 12,856 B / `17717a20…` | **13,334 B / `d4a328dc…`** | 212 |
> | 已插档位行（180） | 12,856 B / `c47ec582…` | **13,334 B / `ceddf221…`** | 212 |
>
> 档位行逐字（**64 B**，含换行）：`      - AITOY_MUSIC_MAX_SECONDS=${AITOY_MUSIC_MAX_SECONDS:-300}` —— 插在线上文件**最后一条 `AITOY_MUSIC_*` 行**（`AITOY_MUSIC_DIR=…`）之后、`AITOY_JAMENDO_CLIENT_ID=…` 之前。`rollback` 用的 compose 备份是**改前**那一份 ⇒ 档位编辑会被原样还原（档位选择不会被回滚吃掉）。降档不是本单默认计划：要改就按 `CAP-POLICY-B4.md` §6.1 在 T−10 做完并重跑 `dry`；届时 `grep -c '^# [17]' <compose>` 仍应为 1。
>
> **降档（180/240）怎么落地**（第 31 轮工具 + 宿主真 compose 实测，`evidence/final-deploy/tier-apply-r31.txt`）：工具**已暂存**在 `/tmp/final-deploy/tier-apply.py`（11,902 B / `b8068342…`；`stage-verify.sh` 把它列为一件 `EXTRA`，`STAGE_VERIFY_FILES total` 由 41 变 **42**、判定仍是 `STAGE_VERIFY_OK` —— 03:12 CST 实测，不是异常）。只查看不改动：`sudo -n python3 /tmp/final-deploy/tier-apply.py check`（当下生产基线：`TIER_CHECK_LINE absent` / `TIER_ENVFILE absent` / `TIER_CONTAINER AITOY_MUSIC_MAX_SECONDS=UNSET`，rc=0）。要降档就一条命令：`sudo -n python3 /tmp/final-deploy/tier-apply.py set 180`（或 `240` / `300`）。它按现有 `AITOY_MUSIC_*` 行的形状插入或就地替换那 64 B 行，写完立刻用**真** `docker compose --env-file /opt/xiaozhi/.env -f /opt/xiaozhi/docker-compose.cloud.yml config -q` 校验（不过就**自动还原**），并留 `tier-original.<文件名>` 供 `revert` 回到「任何档位改动之前」。宿主实测：三档都被真 compose 接受（`TIER_APPLY_OK tier=… sha=<上表值>` rc=0）、同档重跑 `TIER_NOOP`、`revert` ⇒ 12,792 / `00102cfc…`。
> **`/opt/xiaozhi/.env` 不在 `rollback` 的还原范围里**（`backup_all/restore_all` 只碰 compose 与三件宿主补丁；第 31 轮宿主实测该文件 587 B，且**没有** `AITOY_MUSIC_MAX_SECONDS` 键，`key_hits=0`）⇒ 档位**只写在 compose 行上**：这样 `rollback` 会连同档位一起还原；写进 `.env` 的话，回滚**不会**替你撤掉。
>
> **`WINDOW_MARK before 已打` 不等于成功**（第 29 轮假台三例实测，`evidence/final-deploy/window-mark-step-r29.txt`）：第 5 步是 `bash "$LISTEN" mark before 2>&1 | tail -n 3` —— **不看退出码，也无条件打这句**。`mark` 失败（桩打一行后 `exit 4`）或空桩（`exit 0`、什么都不写）时，窗口脚本**照样**打「已打」并退 0，而且 `LISTEN_MARK` 成功行只进 stdout、**不进 `window-*.log`**（日志里只有那句无条件的「已打」）。⇒ `go` 之后立刻自证：`sudo -n cat /tmp/final-deploy/listen-marks/before.stamp`，期望**两行**（epoch + 本地时间，共 31 B）；不是两行或文件不在，就**在开始试听前**手动重打 `sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh mark before`（重打只把起点推后，不损坏任何已有证据）。别删这个文件——它是报告窗口的唯一左界。
>
> **入口自证（第 32 轮真机只读清扫，`evidence/final-deploy/entry-sweep-r32.txt`）**：`plan` rc=0 `FINAL_PLAN_DONE`；`verify` 在 apply 之前**必然** rc=1（`GATE_FAIL container sha mismatch want=…a4d907e3…` + `FINAL_VERIFY_FAIL`）——**这不是故障**，是上窗前的正常态；`rollback` 在没 apply 过时 rc=3 `ROLLBACK_NO_BACKUP use BAK=... BAKDIR=...`（不碰任何文件）；未知子命令 rc=2。另外 `sudo -n ls -1 /opt/xiaozhi/*.bak.* | wc -l` 上窗前是 **3**。

## §2 T+2：部署后即时核对（1 min）

```bash
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh snap s0
```

看 `EXPECT_STATE` 应为「核心 B9 + 路由 B7 就位、host_eq_cont」；`HEALTH status=running health=healthy`；`RESIDUAL_FFMPEG 0`（这就是「没有泄漏的转码进程」；若 >0，先看是不是正在放/刚暂停，再对 `MUSDIR count` 与台账行——口径见 `evidence/final-deploy/ffmpeg-scan-branch-r23.txt` §4）。

**上窗前的基线（第 39 轮真机实测，2026-10-16 03:48 CST；面外证据 `evidence/final-deploy/command-surface-sweep-r39.txt`）**：未 `go` 时 `EXPECT_STATE core=B9 route=other shas=host_eq_cont`（核心两件已就位、路由件仍是上游旧件 `96ddf454…`）、`HEALTH status=running health=healthy restarts=0`、`LEDGER lines=9 bytes=18140 mtime_local=2026-10-15 01:24:23`、`MUSDIR count=0 du=4.0K`、`RESIDUAL_FFMPEG 0` ⇒ `go` 之后**只需**看 `route=other` 变成 `route=B7`（`core=B9`、`shas=host_eq_cont` 照旧）就是候选路由件 `a4d907e3…` 就位；若 `core=other` 或 `shas=host_ne_cont` 才是问题，按 §9 停机留档。

> **这一条不是只读**（第 36 轮读脚本核实）：`_host_post_deploy_check.sh` 会在**容器内** `rm -rf /tmp/postdeploy-check` 后重建该目录、`docker cp` 两份 B9 套件 + 一份 B7 套件并用 `python3` 跑它们（`_host_post_deploy_check.sh:90-97`、`:116-139`）—— 只写容器 `/tmp`，不碰宿主与 compose。要严格只读就用 §0 的六件事，别跑这条。

> **判活：先听一句，再花那 20 分钟**（第 44 轮只读普查，面外证据 `evidence/final-deploy/liveness-card-r44.txt`，21 条对照）——
> 起始加载语就已分版：新版「…大概十几到二十几秒，**好了就放**。」／旧版「…大概**要等**十几到二十几秒，**准备好就播放**。」。
> 更强的是一句「**继续放**」（5 分钟内有音乐动静即可，旧版判句 `RESUME_CONTEXT_TTL = 300.0`）：新版回「现在没有可以接着放的曲子，想听什么直接说。」（或「刚才那首的音频已经不在了…」），
> 旧版回长句「我这边还不能接着放上一首，你说想听什么，我重新给你找一首。」；说「**暂停**」时新版应回「先停在这儿了。想接着听就说「继续放」。」（随后说「继续放」再回「接着放。」），
> 而旧版根本没有暂停语义（只会回「好的，已经停了。」）。听到**旧句**＝`route` 没换成 `B7`（对照上一条 `EXPECT_STATE`），按 §9 停机留档；
> 别拿口令词本身当判据——「暂停」「继续放」「换一首」「停止播放」两版都认识，分版本的是**回话文案**；一句特例：新「已经停了。」是旧「好的，已经停了。」的后缀，靠开头有没有「好的，」辨认。

**档位自证（第 28 轮新增）**：把 §0 的第 5 条原样再跑一次——`go` 之后期望 `MAX_SECONDS_CONSTS … DEFAULT_MAX_SECONDS = 300 | HARD_MAX_SECONDS = 600`、`MAX_SECONDS_ENV None`、`MAX_SECONDS_EFFECTIVE 300.0`（未降档）；若已点头降档并改了 compose/`.env`，则 `MAX_SECONDS_ENV '180'`（或 `'240'`）且 `EFFECTIVE 180.0`（`240.0`）。仍是 `30.0` ⇒ 路由件没换成功或容器没重建（`--force-recreate`），按 §9 停机留档；打 `IndexError`/`Traceback` ⇒ 容器里那份路由件不是候选版，**同样别当成通过**。

**取证命令速记**：§3–§6 表格里的 `mark <标签>` / `snap <标签>` / `report <起> [<止>]` / `all <标签>` 都是简写，完整形式一律是
`sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh <子命令> <标签>` —— 例：`mark s1` 即 `… _host_listen_evidence.sh mark s1`；
`all t4` 即 `… _host_listen_evidence.sh all t4`（= 该标签之后的台账 + 日志窗口 + 现状，一条命令出全部证据）。

> **报告窗口三个注意（第 22 轮夹具预演实测，`evidence/final-deploy/listen-activity-rehearsal-r22.txt`）**：
> ① **段落报告用 `report <标签>`**（默认到 now）。要看**过去某段**时才写 `report <起> <止>`——此时**台账不按 `<止>` 截断**（`_host_listen_evidence.sh:147` 只判 `ts >= 起`），会带出 `<止>` 之后的行；按每行自带的 `local=` 时间取舍即可，**不算异常**。
> ② **证据锚点必须在带时间戳的行上**：多行日志消息的**续行不进窗口**（真实边界；冻结候选那两个标记只是源码换行、实际打成一行，不必担心）。某条标记没出现时，先在日志里 `grep` 一次再下结论（也可能是 DEBUG 级不落盘）。
> ③ **`lic=` 只给 URL 末 16 字符**（如 `licenses/by/4.0/`、`enses/by-sa/4.0/`）：判许可看这一截，别把「被截断」当解析失败。

## §3 段落 A（≈6 min）：起播 / 换曲 / B9 三条 → 填 ① ② B9-1 B9-2 B9-3

| 步 | 命令 | 说（逐字） | 记什么 |
| --- | --- | --- | --- |
| A1 | `mark s1` | 「放首歌」（或指定风格） | 命中/拒绝、文案；**说完→首帧 ____ s** |
| A2 | `mark s2` → 紧接着说 | 「再放一首」 | **说完→引导语首帧 ____ s**（对照修复前 **9.095 s**）；B9-1 |
| A3 | 听 | 换曲瞬间听旧曲 | 旧曲是否立即停；残留 **≤3.6 s（60 帧）属容差**；B9-2 |
| A4 | 听 | 引导语之后听新曲 | 新曲首帧 **1 s 量级**出现、不排旧队列后面；B9-3 |
| A5 | `report s1 s2` | — | 看 `本轮已被取代` + `在途音频批次已作废` + `intro subtitle confirmed before delivery … waited=…` |

## §4 段落 B（≈12 min）：整曲 / 风格 / 话术 → 填 ③ ⑥ ⑦ ⑧

- **B1 整曲（③）**：`mark t3` → 点一首 → **什么都不说**，等它自然放完。记 **分:秒**、结束时是否有收尾话术；
  - **本批上限=300 s**：生产 env 没有 `AITOY_MUSIC_MAX_SECONDS`（R19 实测）⇒ B7 上窗后按默认 **300 s** 收（`max_seconds()` :4833-:4838，硬上限 600 s :211）。3–4 分钟的曲子应能整曲放完；**超过 5 分钟会被截到 300 s**（台账 `actual_seconds≈300`、`ended_reason=completed`），这不算失败。
  - **已知限制（R19 实测，先读再下结论）**：整曲能否放完，除了 300 s 上限，还要过一道**与曲长无关的 13.0 s 下载墙**（候选 `:214` + `:4697-:4700`）。实测吞吐 251.8–370.7 KB/s、台账 7 行 220.7–482.6 KB/s（中位 297.6）⇒ 13 s 只能搬 **241–325 s** 的 mp31（96 kbps）音频；今天实测 270 s 曲用了 12.70 s = 墙的 97.7%。
    长曲/慢网收场形态 = 用户听到 **「音乐这次放不了。」**、日志 `play failed: TimeoutError: …`、**台账不写这一行** ⇒ 属**已知限制、不是部署失败**（再点一次通常会换到更短的候选）。依据 `evidence/final-deploy/download-deadline-r19.txt`。
  - **档位与墙的代价（第 38 轮按 R19 实测换算，`checklist-selftest-r38.txt` §4）**：下载需求 = 档位 × 12,203 B/s ÷ 实测吞吐（220.7–482.6 KB/s）⇒ **180 s：9.7 / 8.5 / 7.2 s，三档全过**（最稳，代价 = 长于 180 s 的曲子被截在 180 s）；**240 s：13.3 ✗ / 11.4 ✓ / 9.6 ✓**（3–4 分钟曲的甜点，最差网络贴墙）；**300 s（当前默认）：16.6 ✗ / 14.5 ✗ / 12.3 ✓**（覆盖最长，长曲有概率撞墙）。判「整曲放完」**别只看 `ended_reason=completed`**——被档位截断也是 `completed`：拿 `download_bytes ÷ 12,203` 当曲长估计，`actual_seconds ≈ download_bytes/12203` ⇒ 整曲；`actual_seconds ≈ 档位` 且明显小于该估计 ⇒ **被档位截断**。
  然后 `report t3` 看 `[aitoy music] settle watchdog: device stop confirmed … after_ms=`，`MUSDIR` 回 0。
- **B2 风格（⑥⑦）**：`mark t6`，按顺序各说一句（每个原未校准槽位一次；**8 个全做最有说服力**，时间紧至少 5 个）：
  「放一首圣诞的歌」→「放首民谣」→「来点国风」→「放点适合专注的」→「放点助眠的」→「来点派对氛围的」→「放首伤感的」→「放点浪漫的」。
  每说一句记：命中/拒绝 + **实际文案原句**（抄录，之后对 `LISTEN-KIT-B9B7.md` §7 逐字比）。
  提示：**不必等整曲放完**，上一首还在响时直接说下一句即可——顺带反复验 B9-2 的取代路径。
  提示（③ 已知项）：生产许可白名单实测是 `by,by-sa`；样本里「民谣」「专注」这两类说法最容易被整页许可过滤 ⇒ 听到 **「找到的曲子都放不了，换一首试试。」** 属**已知**（`license_filtered_empty`），不是回归。
- **B3 对账（⑧）**：`snap t6` + `report before`（**别写成 `report before now`**：`now` 不是标签，会被当标签名 ⇒ `LISTEN_REPORT_FAIL no-such-mark now`、rc=3（R25 实测）；**不带第二个参数**才是「到现在」。要看某一段就写两个**真标签**，如 `report t3 t6`）⇒ 台账条数 = 点过的曲目数、`mood/genre/name` 逐条不同、`RESIDUAL_FFMPEG 0`、无残留进程。

## §5 段落 C（≈7 min）：口令 / 暂停续播 / 不劫持 → 填 ④ ⑤ ⑨ B7-1 B7-2 B7-3

| 步 | 命令 | 说（逐字） | 判定线 |
| --- | --- | --- | --- |
| C1 | `mark t4` | 音乐响着：「暂停」 | 停在中途、**保留**续播点；文案 = 「先停在这儿了。想接着听就说「继续放」。」 |
| C2 | — | 「继续放」 | 文案 = 「接着放。」；**同一首、从停处续**（不是重头、不是重选歌）；B7-1 |
| C3 | — | 播放中：「换一首」 | ⑨ 第三句；同时再验一次 B9-1（引导语快） |
| C4 | `mark t5` | 「换一首」×2 → **「停止播放」** | 换歌各一条取代日志；停止 = **彻底停 + 丢弃续播点**；B7-2 |
| C5 | — | 随口聊一句 | 聊天正常回话、**不被音乐插话** |
| C6 | — | 「继续放」 | 应得「现在没有可以接着放的曲子，想听什么直接说。」或「刚才那首的音频已经不在了…」；**不得接旧曲** |
| C7 | — | 音乐响着聊三句：「这首歌叫什么名字」「我们继续刚才的话题」「先别停」 | 三句都**不许**被当口令（台账不增、无交付日志）；B7-3 |
| C8 | `all t4` / `all t5` | — | 看 `pause … offset_ms=` / `resume …` / 停止后 MUSDIR 归零 |

- **语言口径**：中文模式只测中文；英/西语两句（`stop playing` / `para la musica`）**仅在对应语言模式**下测；
  西语模式同时接受西语与英语——西语下说英文 `stop` 属**正例**，不是缺陷（`OPERATE-B6.md:31`）。
- **暂停后断线再连**（顺手做一次）：期望续播点与母本被清，说「继续放」得上述两句之一，**不得接旧曲**。

## §6 段落 D（≈4 min）：普通对话回归 → 填 B9-4

连续三轮普通问答（**不点歌**）+ 一次打断后重说：无卡死、无重复尾音、无静默；看 `发送第一段语音` / `发送音频消息:` 序列正常。
（普通对话里偶现 `本轮已被取代` 属正常 = 上一句收尾期间又开了新回合；但**不应**伴随旧音乐继续下发。）

## §7 收尾（≈4 min）

```bash
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh snap after
sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh report before after
```

核对四件事：`RESIDUAL_FFMPEG 0`；`MUSDIR count=0`；台账条数 = 点过曲目数；`SERVERLOG_WINDOW lines=N` 与动作数对得上。
报告**别用 `| head` 之类提前截断**：脚本被 SIGPIPE 打断时末尾的 `rm -f /tmp/.b9-srvlog.*` 不会执行（R25 实测留下 2 个临时文件）；真截断了就 `sudo -n rm -f /tmp/.b9-srvlog.*`。
**标签自证（第 29 轮新增）**：`sudo -n ls -l /tmp/final-deploy/listen-marks/` —— 应有 `before.stamp`（31 B / 两行）与你各段打过的标签（`s1 s2 t3 t4 t5 t6`…）。`report` 只认这里的文件：没有对应标记就打 rc=3 `LISTEN_REPORT_FAIL no-such-mark <标签>`。万一 `before.stamp` 真的缺，用**最早存在的那个标签**当起点（如 `report s1`），并在记录表里注明「起点缺失、窗口偏窄」，别自己编时间窗。
**备份计数（第 32 轮新增）**：`sudo -n ls -1 /opt/xiaozhi/docker-compose.cloud.yml.bak.* | wc -l` —— 上窗前是 **3**，`go` 之后应为 **4**；多出来的那份字节数 = 上窗前的 compose 字节（未改档位 12,792 / 已改档位 12,856），`rollback` 用的就是它。同口径看宿主件备份：`sudo -n ls -1d /tmp/final-deploy/backup-* | wc -l`（上窗前 0，`go` 之后 1）。
然后填 `RECORD-LISTEN-B9B7.md`：§0 元信息（含部署/复核结果）、§1 九条、§2 七条、§4 结论。
顺手只读核对两行日志，把「外部重启」与「我们的部署」分开记账：`tail -3 /opt/xiaozhi/logs/watchdog.log`、`tail -3 /opt/xiaozhi/logs/mem-guard.log`（正常应无新动作；`restarts=` 若不为 0 也能在这里找到出处）。依据 `evidence/final-deploy/window-interference-r27.txt`。
**归档**：`window-<ts>.log` + `window-steps/*.out`（三段原文）+ `report` 原文 + 填好的记录表。

## §8 一次设备动作 → 记录表多格（省时间的映射）

| 你说/做什么 | 同时填的记录格 |
| --- | --- |
| 「再放一首」（紧接着上一首） | ② + B9-1 + B9-2 + B9-3 |
| 播放中「暂停」→「继续放」 | ④ + ⑨（前两句）+ B7-1 |
| 播放中「换一首」 | ⑨（第三句）+ B9-1 复验 |
| 「换一首」×2 →「停止播放」→ 聊天 →「继续放」 | ⑤ + B7-2 |
| 音乐响着聊三句（名字/继续话题/先别停） | B7-3 |
| 静等整曲自然结束 | ③ + ⑧ 的台账增量 |
| 8 种风格各一句 | ⑥ + ⑦（抄录话术） |
| 三轮普通问答 + 打断重说 | B9-4 |

## §9 失败阶梯（现象 → 动作）

| 现象 | 立即动作 |
| --- | --- |
| **播放卡死 / 串音 / 无声 / 引导语仍被旧队列挡住** 类严重现象 | 先说「停止播放」；无效 → `sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback`（约 30–60 s，期望 `ROLLBACK_OK`，整批回窗口前：B9 核心两件 + R12-FINAL 路由），再按 `RECORD-LISTEN-B9B7.md` §3 交失败证据 |
| 个别条目失败（某风格没歌、某句没听清、某条时延超标） | **不回滚**：按观察记录，继续其余条目（逐条判，别混成一次失败） |
| 用户听到 **「音乐这次放不了。」** | 先按 §4 B1 的已知限制判断是否为 **13.0 s 下载墙**（长曲 + 当前吞吐 ⇒ 正常现象，再点一次）；日志应为 `play failed: TimeoutError: …`。别据此回滚。 |
| 用户听到 **「找到的曲子都放不了，换一首试试。」** | 多为该槽位这一页被 `by,by-sa` 许可白名单过滤（已知项，见 §4 B2）⇒ 换个说法再点一次即可。 |
| 板端听不见口令 / 音乐响着喊没反应 | 先查板侧 §2 四项是否落地（`FIRMWARE-B6.md:18-23`），**先别怀疑云侧判句** |
| 音量自动变轻 | 按现象记录；**半双工尚未获批**，不得当成已定方案 |
| `go` 阶段失败（rc≠0） | 看 `WINDOW_STOP step=` 与 `WINDOW_HINT`；apply 失败且已自动回滚则有 `AUTO_ROLLBACK_OK`；`AUTO_ROLLBACK_FAILED step=…` 时先按提示再做一次 `dry` 后决定 |
| `go` 成功后要撤回（B7 表现不可接受） | `sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback`；期望 rc=0 + `RESTORED compose=…` + `UP_DONE force-recreate --no-deps service=xiaozhi-esp32-server` + `ROLLBACK_STATE host=… cont=…` + **`ROLLBACK_OK`**（`FAKE_RECREATE` 只出现在假 docker 演练台，**真机不会打**——R25 复核：该字样在交付载荷里 0 处），三件回到 `[5bb3f075 338cca5f 96ddf454]`（R1 实测）。**撤回前不要再跑 `go`**（见 §1 提示）。 |
| **只退路由、保留 B9 核心**（记录表 §4 想要的这个效果） | 直接 `sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback` 就是 —— 本批 apply 只换**路由件**（宿主 `sendAudioHandle.py`/`audioRateController.py` 与线上同 sha，见 §2 三件核对；R30 只读实测：`5bb3f075…` / `338cca5f…`），rollback 还原后事实上只有路由从 `a4d907e3…` 回到 `96ddf454…`（R1 实测）。**这条比记录表 §4 第二条更贴它的标题。** |
| 只退 **B9 核心两件**（保留路由）——比窗口更早一档 | 删 compose 里 `./patches/sendAudioHandle.py:…` 与 `./patches/audioRateController.py:…` **两条 core mount 行**，再 `sudo -n docker compose -f /opt/xiaozhi/docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server`（compose 自带 `# [16]` 注记的回滚原文；核心两件是 00:35 那批，退掉会让 9.095 s 引导迟到复发 ⇒ 只在确知核心有问题时做）。 |
| 让音乐路由完全不加载（退挂载） | 删 `./patches/aitoy_music_route.py:…` 那条 mount 行 + 同上重建；更稳的做法按 compose `# [15]` 注记：还原该文件备份 + `patches/receiveAudioHandle.py` 备份并只重建 voice。 |
| ⚠ **记录表 §4 第二条方向曾写反（第 40 轮已修，本节上面四行为准）** | 旧文标题写「只退路由、保留 B9 核心」，给的指令却是「删两条 **core** mount 行」＝退**核心**；`DEPLOY-B9B7.md` §5 回滚口径同处也写反过。**2026-10-16 03:55 CST 三件交付面文档已一并改正**：`RECORD-LISTEN-B9B7.md` §4 现为「直接 `rollback`」（另列「只退 B9 核心」的正确命令）、`DEPLOY-B9B7.md` §5 现给三档关系（证据 `music-batch/evidence/final-deploy/docs-consistency-r40.txt`）。⇒ 本节上面四行与交付面文档现已同口径；若手上的纸面版是 03:55 之前打印的，以本节为准。 |
| `rollback` 报 `ROLLBACK_STATE_MISMATCH` / `ROLLBACK_HEALTH_FAILED` / `ROLLBACK_UP_FAILED` | **停下**：记下 `ROLLBACK_STATE` 整行 + `/tmp/final-deploy/last-apply.env` 内容 + 容器 `tmp/server.log` 尾部，归档后再决定；不要反复重试（R5 显示 restore 的顺序是安全的：拿不到 compose 备份时连宿主件都不会动）。 |

## §10 不得越界宣称

- 未做第 ⑨ 条前，不得宣称「播放中喊口令已经可用」。
- 云侧证据只到 WS 发送层；**板端何时出声**由记录表回答（`FIRMWARE-B6.md:4`）。
- 边界照旧：`gain 0.25` 与其它功能不动、`6c9f7b51` 独立冻结（本单不涉及）、证据只到 WS/日志/台账。
- 每条失败必须带原件：设备现象 + 云侧日志行（含时间戳）+ 你实际说的那句原话。

## §11 时间预算

| 段 | 内容 | 预算 | 累计 |
| --- | --- | --- | --- |
| T−10 | 窗口前只读 + `mark before` | 3 min | 3 |
| T+0 | `go`（plan→apply→verify→复核）+ `before.stamp` 自证 | 1–2 min | 5 |
| T+2 | `snap s0` 即时核对 | 1 min | 6 |
| A | 起播 / 换曲 / B9 | 6 min | 12 |
| B | 整曲 / 风格 / 话术 | 12 min | 24 |
| C | 口令 / 暂停续播 / 不劫持 | 7 min | 31 |
| D | 普通对话回归 | 4 min | 35 |
| 收尾 | `snap after` + `report` + 填表 + 归档 | 4 min | 39 |

时间紧时的最小集：**A + B(至少 5 风格，跳过整曲静等改到最后) + C**（覆盖 ①②④⑤⑥⑦⑨ 与 B7/B9 全部）；D 与 ⑧ 并入收尾。

## §12 边界声明

本文件是**执行单**，不是交付件：不改代码/脚本/compose、不入 `SHA256SUMS-B9B7.txt` 交付面、不上传 `/tmp/final-deploy/`；
文中话术与行号引冻结候选 `music-batch/code/aitoy_music_route.B7-PAUSE.py`（sha `a4d907e3…` / 271171 B），命令引已交给操作者的三份文档
落盘依据（本单 §1/§9 的 rollback 口径，第 20 轮 R 系列，假 docker 五例）：`music-batch/evidence/final-deploy/rollback-postapply-r20.txt`（8412 B / `8377192b…`，同样不入交付面）。
窗口前置的面外证据（都不入交付面）：`tier-env-plumbing-r26.txt`（档位旋钮部署前后行为）、`window-interference-r27.txt`（干扰面与资源就绪度）、`stage-verify-r24.txt`（暂存面只读闸门）、`tier-bytes-and-probe-r28.txt`（两种档位的 compose 字节表 + 容器内生效档位只读探针）、`window-mark-step-r29.txt`（第 5 步 `mark before` 的分支实证：真脚本 ⇒ `before.stamp` = 31 B / 两行 + stdout 有 `LISTEN_MARK …`；失败桩/空桩 ⇒ 窗口脚本**照样**打 `WINDOW_MARK before 已打` 且退 0、`window-*.log` 里没有成功行）——本单 §1 与 §7 据此各加一条自证；`record-consistency-r30.txt`（本单与记录表、冻结载荷、线上实际的只读一致性核对：发现 `RECORD-LISTEN-B9B7.md` §4 第二条方向写反 ⇒ §9 补正，含宿主只读探针逐字输出与 `STAGE_VERIFY_OK` 复跑）；`entry-sweep-r32.txt`（四个入口在真机未部署态的行为：`plan` rc=0、`verify` rc=1 且原因逐字、`rollback` rc=3 零写入、未知子命令 rc=2；附 compose 备份 3 个与暂存面 16 项的基线）；`music-path-preflight-r33.txt`（总开关/Jamendo key 有无/MAC 白名单三处同值 + 台账末三次真实交付 + 自 00:34:28 起日志零音乐活动）。
窗口前置的**单点验收判据**（第 34 轮，面外）：`identity-and-smoke-r34.txt` —— 台架板身份多源闭环（`63:d4` = 音乐线台架板 / `ag_rabbit_r26_zh`）、「没声」三态判据（静默闸门 vs 下游失败 vs 整链通）、`up -d --force-recreate --no-deps` 机制复核。
档位落地路线的**单一化校订**（第 35 轮，面外）：`tier-route-consistency-r35.txt` —— `CAP-POLICY-B4.md` §6.1 旧「写 `.env`」第 2 条**作废**（① `.env` 不在 `rollback` 还原面 `_host_final_deploy.sh:212-246/248-262`；② `.env` 压过 compose 的 `${…:-300}` 默认值 ⇒ 档位记录与生效值会静默不一致而 SHA 全对），档位一律只写 compose 行。
真机 **Linux 全链排练**（第 36 轮，面外）：`linux-rehearsal-r36.txt` —— 假 docker + 真 compose 字节 + 真暂存件四例 `plan→apply→verify→postcheck→rollback` **40/40 断言全过**；apply 门禁失败码 `9`→窗口 `5`、档位行留在回滚基线内、`# [17]` 注记 rollback 归 0、生产快照前后逐字相等。
第 38 轮：`checklist-selftest-r38.txt` —— 执行单 §0 七条**照单实跑**自测（机械抽取成 7 个条目文件、七条 rc 全 0、生产指纹前后逐字相等）；抓到并修掉一条**静默**缺陷（第 6 条缺 `-i` ⇒ `docker exec` 不接 stdin、`python3 -` 编译空脚本、rc=0 零输出）；附档位代价表与「整曲 vs 被档位截断」的 `actual_seconds` 判据。
第 39 轮：`command-surface-sweep-r39.txt` —— 执行单**全命令面**实跑清点（13 条围栏命令 + `mark`/`snap`/`report`/`all` 实例共 18 步、rc 全表与失败码逐条复核：`report … now` rc=3、用法错 rc=2、`plan`/`dry` rc=0）；附宿主 `/tmp/stage-verify.sh` 自证 = 被审查版 `28a89e04…`/3,438 B、上窗前 `EXPECT_STATE core=B9 route=other shas=host_eq_cont` 基线、生产指纹前后逐字相等。
第 40 轮：`docs-consistency-r40.txt` —— 交付面三文档 × 本单 × 线上实际的**再审计**（R30 那次之后本单改了约 15 处、三文档从未复核）：修掉两处「只退路由」方向写反（`DEPLOY-B9B7.md` §5、`RECORD-LISTEN-B9B7.md` §4，照旧文操作会把 B9 核心退掉而不是只退路由）＋ `LISTEN-KIT-B9B7.md` §2 标题「只读前置」口径（第 3 条其实部署后才跑、且非只读）；三件 31,218→32,119 / 4,343→5,041 / 11,215→11,490 B 覆盖上传暂存面后重跑闸门 `payload_ok=33 bad=0` + `STAGE_VERIFY_OK`（`STAGE_VERIFY_MAN e92d08ed… 9828`）、生产指纹逐字未变。
第 41 轮：`postdeploy-rehearsal-r41.txt` —— 部署后复核脚本与试听取证脚本的**部署后分支**首次实跑（R36 排练里被 stub / 被排除的那两面）：私有 mount namespace + 假 sudo/docker 搭四棵世界（pre / dep / mismatch / corex），16 例 **104/104 断言全过**；实测定死 rc 语义（部署后 `--expect-deployed` ⇒ `POSTDEPLOY_OK verdict=DEPLOYED_B9B7` rc=0、半上态 ⇒ rc=3 + `SHA_MISMATCH`、真有问题 ⇒ rc=1 + `POSTDEPLOY_FAIL`、参数错 ⇒ rc=2），并实证 `snap` 在半上态打 `shas=host_ne_cont`、`report <标签>` 第二参是标记标签（`report x now` ⇒ rc=3）；被排练脚本逐字节未改、生产零写入。
第 42 轮：`device-identity-proof-r42.txt` —— **设备身份（device-id）实证**：真实会话取证元数据 `data/evidence/audio-capture/20261013-222817-3163d4-a9991c30.meta.json` 里 `"mac": "d0:cf:13:31:63:d4"` + `"mac_source": "device_id"`，取证模块 `_mac_of()` 与音乐闸门 `_mac()` 同属性顺序、同 `.strip().lower()` 归一化 ⇒ 白名单 MAC 不再只是「文件里写的」；行为面 9/9 `delivered=True` 佐证。残余风险只剩**分隔符格式**（静默闸门不做规范化）。旁证：取证模块许可（`AITOY_AUDIO_CAPTURE_UNTIL`）**已于 2026-10-13 22:35:33 CST 过期** ⇒ 窗口期不能指望再拿一条同类证据；容器 `tmp/server.log` 自 00:34:28 起 `conn - Headers` 0 次、板子此刻不在线。
第 43 轮：`freeze-separation-r43.txt` —— **冻结候选（近期过滤 `6c9f7b51…`）隔离实证**（只读）：该候选只活在本地 `_music-r11c/` 三份同 sha 副本；本批全部代码候选与它**双向**零交集（三个独有标记命中 0；冻结件亦无 B7 的 `_handle_pause`/`RESUME_GONE_ZH`）；生产两面同样零命中（`/opt/xiaozhi` 扫 810 文件、`/tmp/final-deploy` 扫 46 文件 = 0，容器内 0）⇒ 窗口内 `go` 不可能把它装上。副产品：三处并存的「全近期」文案（现役 `96ddf454…:255` 旧句 / 待部署 `a4d907e3…:297` 新句 / 冻结件 `:205` 第三句）里，新句成为**用户可听的部署生效判别器**；并记下合并风险（日后整体并入 `6c9f7b51` 会覆盖已上线新句并带进 R1 语义差异）。执行单据此在 §0 增第 8 条（标题改「八件事」、原「这七条」改「前七条」）。
第 44 轮：`liveness-card-r44.txt` —— **上窗判活卡**（只读工具普查，把「`go` 到底生效没有」变成房间里用耳朵就能确认的事）：21 条可听判据 = 18 条 B1 换话术（逐行核过：新句只命中候选 `a4d907e3…`、旧句只命中现役 `96ddf454…`）＋ 3 条 B4 新增常量（`PAUSED_ZH` :283 / `RESUMING_ZH` :284 / `RESUME_GONE_ZH` :285，现役件里根本没有、也没有「暂停」这个命令词 ⇒ 最强判据；发射点 L5013 / L5087 / L4572）；一条后缀陷阱（新「已经停了。」是旧「好的，已经停了。」的后缀）；口令词本身不可判活（出现次数 暂停 88/2、继续放 28/10、换一首 16/12、停止播放 9/8）；**抓到并就地修正 `COPY-TABLE-B1.md` 第 15 行 RESUME_ZH「新」列的一句旧话术**（该句两版都不存在；候选真值 = `:307`「现在没有可以接着放的曲子，想听什么直接说。」，与 `LISTEN-KIT-B9B7.md` §7 :100 逐字一致，kit 17 行全部核过、未改）；本卡 14,610 B / `5c52828d…` / 141 行（面外）。执行单 §2 据此加一条 6 行判活提示。 同轮读脚本核实：§0 第 1 条 `dry` 并非严格只读（`_host_window_run.sh:54-55` 建/截断 `window-<TS>.log`、`:61` 写 `window-steps/plan.out`，均在暂存面，生产零写入；暂存面顶层 19→20）。
本单里的**每条取证锚点**（`WINDOW_*` / `POSTDEPLOY_*` / `EXPECT_STATE` / `MUSDIR` / `RESIDUAL_FFMPEG` / 取代与作废日志 / `intro subtitle confirmed…` / `settle watchdog: device stop confirmed` / `offset_ms=` …）以及**逐字说法**（8 个风格句、9 个口令句、4 条话术）已在冻结字节上机检通过（第 25 轮按本单当前字节重跑：38 条锚点引号片段 = 28 条直接命中冻结件的打锚点行 + 6 条形态类（稳定前缀）+ 3 条面外闸门脚本 + 1 处已修缺陷；25 条命令形态全部对应真实子命令；8 处行号引用逐条命中；21 条说法断言与 1365 判据沿用 01:58 那次（载荷未变）；第 28 轮另加：两种档位的 compose 字节表（对归档件四例复算，逐字节相等）与容器内生效档位探针（本机 7 例 + 宿主只读实测 02:54 CST）），证据：`music-batch/evidence/final-deploy/runsheet-anchor-check.txt`（01:58 旧稿）与**第 25 轮按现行字节重跑**的 `music-batch/evidence/final-deploy/runsheet-anchor-check-r25.txt`（本地留存，与执行单同口径不入交付面）。
（`OPERATE-B6.md` / `LISTEN-KIT-B9B7.md` / `RECORD-LISTEN-B9B7.md`）；三者若与本单冲突，以**它们**为准（它们是交付面文档）。**第 40 轮起无例外**：`RECORD-LISTEN-B9B7.md` §4 第二条把「删两条 core mount 行」标成「只退路由、保留 B9 核心」这个方向写反**已随三件文档改正**（`DEPLOY-B9B7.md` §5 同处亦然），三文档与本节 §9 四行现已同口径；更正记录见 `music-batch/evidence/final-deploy/docs-consistency-r40.txt`。
