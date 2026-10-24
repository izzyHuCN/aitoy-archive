# DEPLOY-B9B7 —— 最终部署包（B7 音乐路由 + B9 核心两件，一次部署）

日期：2026-10-16　状态：**已备好，待空闲窗口执行（本轮不执行任何写操作）**　范围：三件一起上
（2026-10-16 00:53 CST 增补：compose 编辑对真实 compose 副本的干跑通过；部署后独立只读复核脚本落地并实测窗口前基线 `CORE_ONLY_BEFORE_WINDOW`。）
（2026-10-16 01:05 CST 增补：试听期云侧只读取证套件落地并实测——`LISTEN-KIT-B9B7.md` + `_host_listen_evidence.sh`；实测发现 `docker logs` **看不到** loguru 的 INFO，模块日志须读容器内 `tmp/server.log`。）
（2026-10-16 01:16 CST 增补：部署后复核脚本新增**活体 B7 套件**阶段——用容器里正在运行的路由件跑 5 个 B7 套件；窗口前用暂存 B7 件预演 **1365 项判据全绿**，`POSTDEPLOY_OK`。见 §4。）
（2026-10-16 01:24 CST 增补：新增**窗口一键脚本** `_host_window_run.sh`（dry / go 两种模式，四步串跑、任一步失败即停并给回滚命令）；已在假 docker 演练台跑通 6 种情形。见 §3/§4。）
（2026-10-16 03:55 CST 校订：§5 回滚口径「只退路由」原写「删 compose 里那两条 core mount 行」= 方向写反，已改为「直接 `rollback`」并补「退 B9 核心 / 退路由挂载」三档关系；`RECORD-LISTEN-B9B7.md` §4 同处一并改正，`LISTEN-KIT-B9B7.md` §2 标题改为「前置」并注明第 3 条非只读。三件随后覆盖上传暂存面，按清单逐行复核。）
（2026-10-16 01:41 CST 增补：**回滚加固（v2）**——部署脚本升级为 17986 B 版本：自动回滚改成「五步复核全过才判成功」，apply 全路径失败都进回滚，重建一律 `--force-recreate`（compose 内容不变时 `up -d --no-deps` 不会重建容器）；并做了旧/新对照，证明旧脚本在「容器不健康」「回滚后容器 SHA 不符」两种情形下会**谎报** `AUTO_ROLLBACK_OK`。见 §4/§5、§1 与证据 `music-batch/evidence/final-deploy/deploy-rollback-hardening.txt`。）
（2026-10-16 01:48 CST 增补：**暂存面全量核对**——生产主机 `/tmp/final-deploy` 与交付清单 32 条载荷行逐行比 sha256/字节，**32/32 相等**；清单外只有清单自身、`production-b9-live-log.txt` 的同内容副本、试听 mark 戳 4 个与窗口 dry 实跑的两份日志。证据 `music-batch/evidence/final-deploy/staged-manifest-sweep-0143.txt`。）
包内三件：B7 音乐路由 `a4d907e3…`（271171 B）＋ B9 核心两件 `5bb3f075…` / `338cca5f…`

## §0 一句话

本轮按负责人 2026-10-16 指令补齐三项放行条件——**部署失败自动回滚**、**healthy + 三件 SHA 门禁**、**`up -d --no-deps`**（只重建 voice，不碰 redis/db/web）——并补跑了**共享发送层**（对所有 TTS 回复生效的 `core/handle/sendAudioHandle.py`）的普通对话/打断回归。部署包（脚本 + 三件 + 两套回归 + 证据 + 本单）已暂存到生产主机 `/tmp/final-deploy/`，只读 `plan` 真机实测通过；窗口到位后执行**一个 `apply`** 即可。

## §1 交付件与哈希

| 件 | 路径（相对 `takeover-20261013/`） | sha256 | 字节 |
| --- | --- | --- | --- |
| B9 核心（共享发送层） | `xiaozhi-server/patches/sendAudioHandle.py`（同 `music-batch/code/sendAudioHandle.B9-CORE.py`） | 5bb3f075f5e59ec2cda6a924bea6e4ee1c789681a89e3253aa22796db29e90f3 | 14585 |
| B9 核心（速率控制器） | `xiaozhi-server/patches/audioRateController.py`（同 `music-batch/code/audioRateController.B9-CORE.py`） | 338cca5ff0fc4599117f78f31029017a65e48392567e187392c79eed3b5c3a68 | 8748 |
| B7 音乐路由 | `music-batch/code/aitoy_music_route.B7-PAUSE.py` | a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef | 271171 |
| 部署脚本（四模式，v2 回滚加固） | `music-batch/tasks/_host_final_deploy.sh` | 002965e60d04a9055aa84b5b68331ff9f3ec073d23e72740cb6e84cd5e5c7c07 | 17986 |
| 共享层回归套件 | `music-batch/tests/test_b9_shared.py` | 778d4f22effcabff694e8671b9d806fe8f5b9223c1483d9e7c5f5803930cce7a | 17303 |
| 被取代等待回归套件 | `music-batch/tests/test_b9_cancel.py` | 01612ebf900a55dde6691997b77b7984503d53711a228c6eab73b5fdd73d0019 | 10167 |
| 部署后只读复核脚本（含活体 B7 套件） | `music-batch/tasks/_host_post_deploy_check.sh` | 1978353830cdbdcffd1733e1ba69f12e8c0307189b3dba8b6225795134157646 | 8446 |
| B7 活体回归（观察层/离线层） | `music-batch/tests/b7/test_b7_offline.py` | 587b0e4ae451f989309353d2b5ae4fdf92399455df83a908f5c3f5f943288187 | 42070 |
| B7 活体回归（标签） | `music-batch/tests/b7/test_b7_tags.py` | 0f9864bee14f1e71d1a77e33341e87723e19a191036c14e8106b2c3287536d7e | 15397 |
| B7 活体回归（close 竞态） | `music-batch/tests/b7/test_b7_close.py` | 86803960ccc0d6838bf9d045e61f372172ae86b0ff7ed49aa2f18f0debe59a44 | 10523 |
| B7 活体回归（媒体/下载） | `music-batch/tests/b7/test_b7_media.py` | a1d2b1594d6b8d689dfb18185c668557903a63920379ebbd9d2053e32b8c2769 | 41274 |
| B7 活体回归（口令/话术） | `music-batch/tests/b7/test_b7_commands.py` | 9da26ae199e905db13fc7767e659f838a65552309d09f95f73ac85432a5debe4 | 27968 |
| 脚本演练证据 | `music-batch/evidence/final-deploy/deploy-script-selftest.txt` | 41dd93b6447b1a47471e335920fef2fb108b60dde3929c935e005309eb184264 | 5077 |
| 容器内共享层回归证据 | `music-batch/evidence/final-deploy/shared-suite-container.txt` | e47dfb213782b003ff4577e52ab3dfb0e1acca8f019c51bfd45f4f854b121fbb | 4220 |
| 生产主机只读 plan 证据 | `music-batch/evidence/final-deploy/final-plan-server.txt` | cf7f5aa7fdb382203ee871c9ee7ee038c76227d6d42038ac89066f21bef1a8d2 | 2868 |
| compose 编辑对真实文件的干跑证据 | `music-batch/evidence/final-deploy/compose-dryrun-real.txt` | be2f8f3bfd8b121efdc1381416a505a0c41f5665c045997101c3e21de95a1c73 | 2898 |
| 部署后复核基线证据（窗口前） | `music-batch/evidence/final-deploy/postdeploy-before.txt` | fa18fa3ec913c6c95fb5fc725870af3421c28e65594cc88520b513d5237f7e57 | 1001 |
| 部署后复核门禁反例证据 | `music-batch/evidence/final-deploy/postdeploy-expect-notdeployed.txt` | 588e53744102a7b32a6924e5ea19efab9462663a0b0aa12378a5715e31866187 | 1011 |
| 试听记录表（窗口填空） | `music-batch/RECORD-LISTEN-B9B7.md` | 3a3bcde6885c93b55e9823949bb023a1b235192da609c1a6b71c67f513571068 | 5041 |
| 窗口就位核对证据 | `music-batch/evidence/final-deploy/staged-view-server.txt` | 0003e184e598a7eded3a7fee7322d056c47f8220814f23e5ab7f187d6b34566f | 2330 |
| 试听取证脚本（只读） | `music-batch/tasks/_host_listen_evidence.sh` | 4a856e508f854eb2485b9b252010707f1e6251a982414448f753c7de3c857f19 | 8279 |
| 试听套件说明（标记表/话术表/逐条指向） | `music-batch/LISTEN-KIT-B9B7.md` | b4b1f06d1cbf2869ea45800b440187d6e3503125179cd6c9941184e6bcb2b032 | 11490 |
| 试听套件自测证据 | `music-batch/evidence/final-deploy/listen-kit-selftest.txt` | f4c1f35acfaa726035390e71595dfc6b0c461aee4d74110d7ecb217e8e3b34a4 | 2883 |
| 活体 B7 套件预演证据（窗口前） | `music-batch/evidence/final-deploy/postdeploy-b7-rehearsal.txt` | fa2a976e2abc85cb8abd1d8996db061f70d8a893ea91ff21af5090c9fc529d2f | 5382 |
| 01:16 暂存面核对证据（25 件 ok） | `music-batch/evidence/final-deploy/staged-view-server-0116.txt` | 43bb720595f11177fe122ff84aef40e5a1c768f77d3b8952e328e7a322115d6c | 5758 |
| 生产运行日志现状（B9 已上 44 分钟） | `music-batch/evidence/final-deploy/production-b9-live-log.txt` | 8b6a21ecc410f4e331e13c1dc2595d3ab870be9681c7fc3da95ca905e8af2a16 | 2280 |
| 窗口一键脚本（dry / go） | `music-batch/tasks/_host_window_run.sh` | 1e90cfce03b68f0777cda4ec9b4e15826ccf5712d3bf1a655ede827a05f9e59e | 4808 |
| 窗口一键脚本演练证据（6 情形，v2 重跑） | `music-batch/evidence/final-deploy/window-runner-selftest.txt` | 99b734233d21be7e17f0e9327a4973d62d918826cad5fdb35633e068b994bd15 | 6229 |
| 窗口一键脚本生产主机 dry 实跑证据 | `music-batch/evidence/final-deploy/window-runner-dry-server.txt` | d16997b5d9a9f0d0148965193b3209d4876df31282f492cbc0adf8afbc985fc8 | 4409 |
| 回滚加固与旧/新对照证据（H1..H8 + A1/A2） | `music-batch/evidence/final-deploy/deploy-rollback-hardening.txt` | 7c4305c5da2caa1568e756884b1b59aa4079be6442e6984d501148debe7045dc | 40830 |
| 暂存面全量核对证据（32/32 与清单相符） | `music-batch/evidence/final-deploy/staged-manifest-sweep-0143.txt` | 3ea9b6383b8c0842168b4d9f8a95098dfc718f3cf339bd35c40eeeabb8d36e6b | 8591 |
| 本部署单 | `music-batch/DEPLOY-B9B7.md` | 见 `SHA256SUMS-B9B7.txt` | 32119 |

参照文档：`music-batch/CHANGES-B9.md`（B9 核心，已部署）、`music-batch/CHANGES-B7.md`（B7 音乐路由）、`music-batch/DESIGN-S5-INTRO-LATENCY.md`（S5 机理与修法）、`music-batch/OPERATE-B6.md`（九条试听单）、`music-batch/SHA256SUMS-B9.txt`（B9 全量清单）。

## §2 现在生产是什么状态（只读实测 2026-10-16 00:46 CST）

- 核心两件 = **B9 已部署**（`5bb3f075…` / `338cca5f…`，2026-10-16 00:34:28 CST）；路由 = **R12-FINAL** `96ddf454…`（未动）。
- `HEALTH status=running health=healthy restarts=0`。
- compose：两条 core mount 行已在（107/108 行），`# [16]` 注记在 37–43 行；`# [17]` 统一部署注记待 `apply` 时自动插入（compose 备份 `docker-compose.cloud.yml.bak.<ts>`）。
- 只读 `plan` 于 2026-10-16 00:50:04 CST 复跑一次，结果同上（证据 `music-batch/evidence/final-deploy/final-plan-server.txt`），生产状态未漂移。
- 本次 `apply` 只把**路由**换成 `a4d907e3…`；核心两件已是目标值，SHA 门禁按目标值核对。
- 窗口用交付面已全部就位（2026-10-16 00:55 CST 只读核对 `ls` + `sha256sum`，证据 `music-batch/evidence/final-deploy/staged-view-server.txt`）：`/tmp/final-deploy/` 下脚本两件、`patches/` 三件、`tests/` 两套件，加本单、记录表与清单，逐个 sha 与 `SHA256SUMS-B9B7.txt` 一致；窗口内只需四条命令（§3）。
- 2026-10-16 01:05 CST 增补上传（只读核对 `ls` + `sha256sum`，证据 `music-batch/evidence/final-deploy/staged-view-server-0105.txt`）：`/tmp/final-deploy/` 新增 `_host_listen_evidence.sh`、`LISTEN-KIT-B9B7.md` 与 `evidence/final-deploy/listen-kit-selftest.txt` 三件，并同步改后的本单、记录表与清单；宿主 sha 与本表逐行相等。
- 2026-10-16 01:16 CST 增补核对（只读 `sha256sum` + `wc -c`，证据 `music-batch/evidence/final-deploy/staged-view-server-0116.txt`）：暂存面 **25 件载荷全部就位且 sha/字节与本单、与本清单逐行相等**（`STAGED_FILES ok=25 missing=0`），含 `tests/b7` 五件、预演证据与全部历史证据件；本单与清单同批更新上传。
- 2026-10-16 01:18 CST 生产运行现状（只读，证据 `music-batch/evidence/final-deploy/production-b9-live-log.txt`）：容器 `StartedAt=2026-10-15T16:34:28Z`（本地 00:34:28）、`status=running health=healthy restarts=0`；容器内 `tmp/server.log` 自启动起共 **12 行、11 条 INFO、0 WARNING / 0 ERROR**，全是启动日志（GC/VAD/ASR/websocket 地址），**补丁标记 0 条、音乐模块标记 0 条、异常关键字全 0** ⇒ ① B9 核心已在生产运行 44 分钟**无异常**；② 该时段**设备无任何会话**（台账末条仍是 2026-10-14 17:24），故「真机回归」只能等试听窗口，日志只能证明「无事故」。
- 2026-10-16 01:33 CST 本轮加固（2026-10-16 01:28–01:40 CST 本机假 docker 演练）：部署脚本升级为 v2，重跑 H1..H8（失败注入 + 回滚行为）、W1..W6（窗口脚本）与 A1/A2（旧脚本同注入对照）全部符合设计；证据 `music-batch/evidence/final-deploy/deploy-rollback-hardening.txt` 与刷新后的 `window-runner-selftest.txt`。新脚本与两份证据随本单同批上传宿主（sha 见 §1）；**本轮所有演练都在本机，生产未被触碰**——宿主与容器三件仍是 [5bb3f075…, 338cca5f…, 96ddf454…]。
- 2026-10-16 01:25 CST 窗口一键脚本 dry 实跑（只读，证据 `music-batch/evidence/final-deploy/window-runner-dry-server.txt`）：`sudo -n bash /tmp/final-deploy/_host_window_run.sh dry` → rc=0、`WINDOW_PLAN_OK` + `WINDOW_DRY_OK`；plan 三段全绿（`SRC_SHA_OK` / `COMPOSE_CONFIG_OK` / `CURRENT_STATE_KNOWN`），宿主与容器三件仍是 [5bb3f075…, 338cca5f…, **96ddf454…**]，暂存三件 = 目标 [5bb3f075…, 338cca5f…, **a4d907e3…**]，`health=healthy restarts=0`；生产零写入，日志落 `/tmp/final-deploy/window-20261016-012527.log`、分步输出落 `/tmp/final-deploy/window-steps/plan.out`。
- 2026-10-16 01:43 CST 暂存面全量核对（只读，证据 `music-batch/evidence/final-deploy/staged-manifest-sweep-0143.txt`）：宿主 `/tmp/final-deploy` 下与清单 `12e40f4e…` 的 **32 条载荷行逐行 sha/字节相等（32/32）**；清单外文件只剩清单自身、根目录同内容副本 `production-b9-live-log.txt`（2280/8b6a21ec…）、试听 mark 戳 4 个（`listen-marks/{boot,t0,t1,t2}.stamp`，取证脚本运行产物）与 01:25 dry 实跑的 `window-20261016-012527.log`（2960/58976d6f…）、`window-steps/plan.out`（2463/784b0d7b…）。

## §3 一次部署：三条命令 + 期望标记

（优先用**一键脚本**，四条命令串跑、失败即停并给回滚命令；想逐步看输出也可以照下面四条手工跑。）

```bash
# 0) 一键（推荐）：dry 只跑 plan（只读）；go = plan → apply → verify → 部署后复核
sudo -n bash /tmp/final-deploy/_host_window_run.sh dry   # 窗口前先看一眼，不动生产
sudo -n bash /tmp/final-deploy/_host_window_run.sh go    # 窗口内用这条
#    退出码：0 全绿；4 plan 未过；5 apply 未过；6 verify 未过；7 复核未过；2 用法错
#    每步原始输出留在 /tmp/final-deploy/window-steps/<step>.out，全文进 /tmp/final-deploy/window-<ts>.log

# 1) 只读计划（随时可跑，不写 compose / 宿主件 / 容器）
sudo -n bash /tmp/final-deploy/_host_final_deploy.sh plan
# 2) 执行：备份 → 幂等编辑 compose → 装三件 → up -d --force-recreate --no-deps → 门禁（任一步失败自动回滚 + 五步复核）
sudo -n bash /tmp/final-deploy/_host_final_deploy.sh apply
# 3) 只读复核
sudo -n bash /tmp/final-deploy/_host_final_deploy.sh verify
# 4) 部署后独立只读复核（健康 + 三件 SHA 宿主/容器 + import 探针 + 用容器里正在跑的
#    两件当 core-dir 跑两个回归套件 + route=B7 时再加跑 5 个 B7 套件，共 1365 项判据）；
#    带 --expect-deployed 时未上 B7 会退 3；窗口前预演可加 --b7-src <宿主件>
sudo -n bash /tmp/final-deploy/_host_post_deploy_check.sh --expect-deployed
```

期望标记行（逐条比对，全部出现才算过）：

- `plan`：`SRC_SHA_OK` → `COMPOSE_CONFIG_OK` → `CURRENT_STATE_KNOWN host=… cont=…` → `HEALTH status=running health=healthy restarts=0` → `FINAL_PLAN_DONE`
- `apply`：`BACKUP compose=….bak.<ts> hosts=/tmp/final-deploy/backup-<ts> pre=…` → `COMPOSE_EDIT mode=insert|unchanged total_lines=N` → `INSTALLED host send=… rate=… route=…` → `UP_DONE --no-deps` → `GATE_HEALTH …` → `GATE_SHA cont=…` / `GATE_SHA host=…` → `GATE_IMPORT IMPORT_OK 0.05 True True True` → **`FINAL_DEPLOY_OK`**
- `verify`：`FINAL_VERIFY_OK`
- 部署后复核（第 4 条）：`HEALTH status=running health=healthy restarts=0` → `CORE_STATE B9` → `ROUTE_STATE B7` → `IMPORT IMPORT_OK 0.05 True True True` → `LIVE_SHARED CHECKS=42 FAILURES=0 RESULT=PASS` → `LIVE_CANCEL CHECKS=22 FAILURES=0 RESULT=PASS` → `LIVE_B7_SRC cont=/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` → `LIVE_B7_MODULE a4d907e3…` → 5 行 `LIVE_B7 <套件> … RESULT=PASS` → `LIVE_B7_TOTAL rc=0` → `POSTDEPLOY_SUMMARY verdict=DEPLOYED_B9B7 … b7_rc=0 checks_failed=0` → **`POSTDEPLOY_OK verdict=DEPLOYED_B9B7`**（窗口前同一脚本打 `POSTDEPLOY_NOT_DEPLOYED` 退 3，见 §4 末条）

耗时与影响：`apply` ≈ 40–70 s（含 8 s 启动等待 + healthy 轮询），voice 服务重建期间设备通话中断；redis/db/web **不动**（`--no-deps`）。

## §4 门禁与自动回滚（本轮补齐）

- **三件门禁**：①健康 = 容器 `status=running` 且 `health=healthy`（每 2 s 轮询，上限 `GATE_WAIT=120` s，同时打印 `restarts=`）；②三件 SHA **宿主与容器各一遍**，全部等于目标值（容器内 `sha256sum`）；③容器内 import 探针 `IMPORT_OK 0.05 True True True`（`SUPERSEDE_POLL_INTERVAL`=0.05、`AudioRateController.cancel_pending` 存在、B7 的 `_handle_pause` 与 `RESUME_GONE_ZH` 存在）。
- **自动回滚（v2：五步复核全过才判成功）**：任一门禁失败 → `AUTO_ROLLBACK_BEGIN reason=…` → 还原 compose（逐字节）+ 三个宿主件（逐件 `cmp`）→ **①**`config -q` → **②**`up -d --force-recreate --no-deps` → **③**等 `status=running health=healthy` → **④**宿主三件 SHA 逐项等于 `PRE_*`、容器三件 SHA 逐项等于 `PRE_CONT_*` → 五步全过才打 `AUTO_ROLLBACK_STATE …` + `AUTO_ROLLBACK_OK pre_state_restored reason=…`（退原码 5/6/9）。任一步不过 → `AUTO_ROLLBACK_FAILED step=restore|config|recreate|healthy|state`（还原/校验本身失败退 10，其余退 11，需人工介入）；`STATE_DIFF host_/cont_… got=… want=…` 逐项报出不一致。容器三件另有 `PRE_CONT_*` 快照（宿主文件可能是 MISSING 而上游代码仍在容器里，不能拿 MISSING 直接比容器）。
- **apply 全路径失败都进回滚**：`BACKUP_FAILED`(3) 之后——compose 编辑失败（退 5）、编辑后 `config -q` 失败（退 5）、装件失败 `INSTALL_FAILED <文件>`（退 5）、`up` 失败（退 6）、门禁失败（退 9）——全部走上面的五步复核；plan 阶段失败仍是零写入（退 4）。
- **重建一律 `--force-recreate`（本轮新增）**：compose 内容未变时 `docker compose up -d --no-deps` **不会**重建容器，只换宿主文件不会让新路由生效（旧脚本的隐患）；`force_up()` 在 apply、自动回滚、人工 rollback 三处都用该 flag。假 docker 演练已复刻该行为：不带 flag 时容器仍持旧路由 `96ddf454…`，带上即变 `a4d907e3…`（证据 `deploy-rollback-hardening.txt` §C H7a/H7b/H7c）。
- **演练结果**（假 docker + 失败注入；证据 `music-batch/evidence/final-deploy/deploy-script-selftest.txt`，RESULT=PASS）：A 成功路径 `FINAL_DEPLOY_OK` + verify OK + 重复 apply 幂等（coreLines 恒 2、`# [17]` 恒 1 次）+ rollback 回到 apply 前；E 单次 apply 后 rollback 逐字节还原（`compose_byte_identical=true`）；B `FAKE_FAIL=sha` rc=9 `AUTO_ROLLBACK_OK`；C `FAKE_FAIL=up` rc=6 同上；D `FAKE_FAIL=health` rc=9 同上；F 容器件被第三方改动 → plan rc=4 `UNKNOWN_CURRENT_STATE`（不放行）；G 暂存件缺失 → plan rc=4 `SRC_SHA_FAILED`；G2 apply 同样 rc=4 `FINAL_APPLY_BLOCKED` 且宿主/容器/compose 全未被触碰。
- **回滚加固演练 + 旧/新对照（本轮新增，2026-10-16 01:28–01:40 CST；证据 `music-batch/evidence/final-deploy/deploy-rollback-hardening.txt`，含 H1..H8 判据汇总与关键用例全文、A1/A2 旧脚本全文）**：H1 门禁 SHA 失败 → rc=9 + `AUTO_ROLLBACK_OK` + compose/三件/compose 注记全回动作前；H2 容器恒不健康 → rc=11 `step=healthy`（**不再谎报成功**）；H3 回滚后容器 rate 不符 → rc=11 `step=state` + `STATE_DIFF`；H4 回滚时重建失败 → rc=11 `step=recreate`；H5 装第 2 件失败 → rc=5 + 回滚 OK；H6 compose 编辑失败 → rc=5 且 compose/宿主件字节未变；H7a 正常 apply → rc=0、`FAKE_RECREATE force=yes`、三件=目标；H8 连续两次 apply → 第二次失败后回到「第一次之后的已部署态」。旧/新对照：同一注入下旧脚本打 `AUTO_ROLLBACK_OK`（A1 容器 `health=starting` 也报已还原、A2 自己的 `AUTO_ROLLBACK_STATE` 行里容器 rate 仍是上游件）而新脚本分别退 11 并给出 `step=`/`STATE_DIFF`。
- **共享发送层回归（本轮新增）**：套件 `music-batch/tests/test_b9_shared.py`（42 项：普通对话 FIRST/MIDDLE/LAST、四句连说、打断、打断后恢复、被取代早退、上游守卫）已在本机与**容器内 python 3.10** 各跑一次全绿（`CHECKS=42 FAILURES=0 RESULT=PASS`，证据 `music-batch/evidence/final-deploy/shared-suite-container.txt`，`--core-dir` 指向与部署件逐字节相同的两件）；复跑方式：把两件 `docker cp` 到临时目录后再指 `--core-dir`。

- **部署后只读复核（本轮新增，独立脚本 8446 B；01:16 CST 起含活体 B7 阶段，初版 5789 B）**：`music-batch/tasks/_host_post_deploy_check.sh` 不写任何生产文件（容器内只用 `/tmp/postdeploy-check` 落临时目录）：健康 → 三件 SHA（宿主与容器各一遍并互校）→ `CORE_STATE`/`ROUTE_STATE` 判定 → 容器内 import 探针 → **把容器里正在运行的两件复制出来当 `--core-dir`，跑两个套件**（`test_b9_shared.py` 42 项、`test_b9_cancel.py` 22 项）→ `verdict=`（`DEPLOYED_B9B7` / `CORE_ONLY_BEFORE_WINDOW` / `UNEXPECTED`）。窗口前实测（2026-10-16 00:53 CST，证据 `music-batch/evidence/final-deploy/postdeploy-before.txt`）：`verdict=CORE_ONLY_BEFORE_WINDOW core=B9 route=R12_FINAL`、`IMPORT_OK 0.05 True False False`（后两个 False = B7 还没上）、两个套件在**实时生产文件**上 `42/0` 与 `22/0` 全绿、不带开关退 0 `POSTDEPLOY_OK`；带 `--expect-deployed` 退 3 `POSTDEPLOY_NOT_DEPLOYED`（证据 `music-batch/evidence/final-deploy/postdeploy-expect-notdeployed.txt`）⇒ 窗口后这条会直接翻成 `DEPLOYED_B9B7`。
- **活体 B7 套件阶段（本轮新增，2026-10-16 01:16 CST）**：`_host_post_deploy_check.sh` 在 `route=B7`（或给了 `--b7-src`）时会用**容器里正在运行的路由件**跑 5 个 B7 套件（观察层 148 / 标签 541 / close 28 / 媒体 212 / 口令 436 = **1365 项判据**），打 `LIVE_B7_SRC` / `LIVE_B7_MODULE`（= 实际加载件的 sha，用于确认「跑的就是要上的那件」）/ 5 行 `LIVE_B7 … RESULT=PASS` / `LIVE_B7_TOTAL rc=0`，失败时另打 `LIVE_B7_RC` 与 `LIVE_B7_TAIL`，并把 `b7_rc` 计入 `POSTDEPLOY_SUMMARY`；`route` 是 R12-FINAL 时按设计打 `LIVE_B7_SKIP`（不误报）。窗口前预演（用暂存 B7 件，`--b7-src /tmp/final-deploy/patches/aitoy_music_route.py`，2026-10-16 01:13:25 CST）实测：模块 sha = `a4d907e3…`、5 个套件全绿、`LIVE_B7_TOTAL rc=0`、`POSTDEPLOY_OK verdict=CORE_ONLY_BEFORE_WINDOW checks_failed=0`（证据 `music-batch/evidence/final-deploy/postdeploy-b7-rehearsal.txt`，内含预演抓到的两个真缺陷与其修法）。套件在本机 `music-batch/tests/b7/` 与宿主 `/tmp/final-deploy/tests/b7/` 各一份，sha 相等。
- **窗口一键脚本（本轮新增，2026-10-16 01:24 CST）**：`music-batch/tasks/_host_window_run.sh`（4808 B）把 §3 四步串成一条：`dry` 只跑 plan（只读）；`go` = plan → apply → verify → 部署后复核（`--expect-deployed`）。判定不只看退出码，还要求出现 `FINAL_PLAN_DONE` / `FINAL_DEPLOY_OK` / `FINAL_VERIFY_OK` / `POSTDEPLOY_OK verdict=DEPLOYED_B9B7` 才继续；任一步失败打 `WINDOW_STOP step=<名> rc=<码>` + `WINDOW_HINT`（含回滚命令），apply 失败且已自动回滚时另打 `WINDOW_NOTE … AUTO_ROLLBACK_OK`。假 docker 演练台跑过 6 种情形（证据 `music-batch/evidence/final-deploy/window-runner-selftest.txt`；本轮用加固后的部署脚本与复刻「内容不变不重建」的假 docker **重跑同一 6 情形，结果不变**）：dry 只读不改生产（rc=0）；go 全绿且宿主/容器三件都到目标值、compose 出现 `# [17]`（rc=0）；注入挂载缺失 → rc=5 + `AUTO_ROLLBACK_OK` + 三件/compose 回动作前；复核桩打未部署 → rc=7 且不谎报 `WINDOW_OK`；暂存件缺失 → rc=4 且 apply 一步未跑；错参数 → rc=2。
- **compose 编辑对真实文件的干跑（本轮新增）**：把 `_host_final_deploy.sh` 里那段 python（heredoc 正文逐字节取出，49 行，sha `31e3dda48042df51d72de0816bd537b9e0a6df3ba6cdc1219e804b8744745d52`）施加到**真实 compose 的副本**上（`/tmp/b9-dryrun/`，全程不碰 `/opt/xiaozhi/`）：`RUN1 COMPOSE_EDIT mode=insert total_lines=211` → `AFTER1 lines=210 sha=b688e38d…` → `RUN2` 后同 sha ⇒ `IDEMPOTENT_OK`；插入位置 = 路由 mount 行（111 行）之后的两条 core 行（112/113 行），`# [17]` 注记落在 44 行；diff 只含 **+5（注记）+2（挂载）= 7 行**、无其它改动；编辑后的文件用**真 docker** 跑 `docker compose -f <副本> --project-directory /opt/xiaozhi config -q` 通过（`DRYRUN_COMPOSE_CONFIG_OK`）。证据 `music-batch/evidence/final-deploy/compose-dryrun-real.txt`。
- **试听期云侧只读取证套件（本轮新增）**：`OPERATE-B6.md` 第 ⑧ 条「云侧只读对账」此前只有口径没有工具。现交付 `music-batch/tasks/_host_listen_evidence.sh`（8279 B；只读生产，唯一写入 `/tmp`）＋ `music-batch/LISTEN-KIT-B9B7.md`（日志标记表 / 台账字段表 / 应有话术对照表 / 逐条指向）。**关键前提（实测）**：本容器 `docker logs` 只出 62 行 `[aitoy-mtrim]` print，loguru 的 INFO 全在容器内 `tmp/server.log`（`config/logger.py` 双 sink、`log_level=INFO`），且 `tmp` 不是 volume ⇒ **容器重建即清空**；`log_level=INFO` ⇒ `等待音频发送完成` / `音频发送完成` / `音频发送任务被取消` 等 **DEBUG 行不落盘**，不能当证据。窗口内用法：试听前 `mark before`、每首歌前 `mark <label>`、听完 `snap after` + `report before after`（或一条 `all <label>`）。自测（2026-10-16 01:05 CST，证据 `music-batch/evidence/final-deploy/listen-kit-selftest.txt`）：`report boot`（stamp 设到容器启动 00:34:20）→ `SERVERLOG_WINDOW lines=11`（＝启动日志 11 行）、零宽窗口 → `lines=0` ⇒ 窗口过滤确实生效；当时六个 `MARK[…]=0`、`LEDGER lines=9`、`MUSDIR count=0`、`RESIDUAL_FFMPEG 0`、`EXPECT_STATE core=B9 route=other shas=host_eq_cont`。

## §5 回滚（两条路径，30–60 s；两条都要过五步复核）

1. 脚本（推荐）：`sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback` —— 用 `last-apply.env` 记的 `PRE_SEND/PRE_RATE/PRE_ROUTE` 与 compose 备份整批还原，随后 **五步复核**（`config -q` → `up -d --force-recreate --no-deps` → 等 healthy → 宿主三件 = `PRE_*` → 容器三件 = `PRE_CONT_*`）；全过才打 `ROLLBACK_OK`，任一步不过打 `ROLLBACK_CONFIG_FAILED(10)` / `ROLLBACK_UP_FAILED(11)` / `ROLLBACK_HEALTH_FAILED(11)` / `ROLLBACK_STATE_MISMATCH(11)`（不谎报）。
2. 手动：`sudo -n cp -a /opt/xiaozhi/docker-compose.cloud.yml.bak.<ts> /opt/xiaozhi/docker-compose.cloud.yml` 然后 `cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server`；改完照 §3 跑一次 `verify`（宿主与容器三件应等于回滚前值）。

回滚口径：脚本是「整批回到 apply 前」。**关键**：compose 内容不变时 `up -d --no-deps` 不会重建容器（把宿主文件换回旧版本也不会生效）⇒ 必须带 `--force-recreate`。
**只想退路由、保留 B9 核心**：直接跑第 1 条那条 `rollback` 即可 —— 本批 `apply` 只换**路由件**（宿主 `sendAudioHandle.py` / `audioRateController.py` 与线上同 sha，见 §1 三件 sha），回滚后 = R12-FINAL 路由 + B9 核心两件照旧。
⚠ **方向易反**：删 compose 里那两条 core mount 行不是「退路由」，而是「退 **B9 核心两件**、保留路由」（需 `--force-recreate` 重建）；让路由完全不加载才是删 route mount 行（按 compose `# [15]` 注记）。本节与 `music-batch/RECORD-LISTEN-B9B7.md` §4 旧文都曾在此写反，2026-10-16 03:55 CST 一并改正。
自动回滚走的是与上面第 1 条相同的五步复核：`AUTO_ROLLBACK_OK pre_state_restored` 只在五步全过时出现，否则 `AUTO_ROLLBACK_FAILED step=restore|config|recreate|healthy|state`（退 10 或 11）。

## §6 集中真机试听（一次做完；记录人/日期/设备 MAC/固件版本/APP 版本必填）

沿用 `OPERATE-B6.md` 九条（①首点歌 ②紧接着第二首必须出声，对照 85.02 s ③整曲自然结束 ④暂停/继续 ⑤换两首+停止播放+聊天 ⑥≥5 种风格不得空头承诺 ⑦抄录话术 ⑧云侧只读对账 ⑨播放中口令三连）；本次部署另加：

| # | 怎么做 | 预期 | 必须记录 |
| --- | --- | --- | --- |
| B9-1 | 放一首 → 说「换一首」 | 引导语**亚秒级**出声（修复前实测 9.095 s 才被播放线程取走） | 「说完 → 引导语首帧」秒数（两位小数） |
| B9-2 | 换曲瞬间听旧曲 | 旧曲立即停（残留 ≤ 3.6 s = 60 帧属容差） | 是否听到旧曲拖尾/串音 |
| B9-3 | 引导语之后听新曲 | 新曲首帧在 1 s 量级出现，不再排在旧队列后面 | 「引导语 → 新曲首帧」秒数 |
| B9-4 | 连续三轮普通问答（不点歌）+ 一次打断后重说 | 无卡住/无重复尾音/无静默；打断后立即恢复 | 每轮时延与异常现象 |
| B7-1 | 播放中「暂停」→「继续」 | 停在中途、从停处续上（不重选歌） | 是否同曲续播、位置听感、文案 |
| B7-2 | 显式宾语「停止播放」/ `stop playing` / `para la musica` | 彻底停止并**丢弃**续播点 | 「继续放」应如实拒绝或按无点处理 |
| B7-3 | 放着音乐聊「这首歌叫什么名字」/「我们继续刚才的话题」/「先别停」 | 三句都**不许**被当口令 | 是否被劫持 |

失败交付口径：设备现象 + 云侧日志行（含时间戳）+ 你实际说的原话；证据只到 WS 发送，「板端何时出声」由本条记录回答。

填空记录表：`music-batch/RECORD-LISTEN-B9B7.md`（九条 + B9-1..B9-4 + B7-1..B7-3，含判定线列与失败交付栏；窗口内照着填）。

⑧ 条云侧只读对账取证用法：`sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh mark before`（试听开始前）→ 每首歌前 `mark <label>` → 听完 `sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh snap after` 与 `… report before after`；标记表、台账字段、应有话术对照与逐条指向见 `music-batch/LISTEN-KIT-B9B7.md`。注意：模块日志在容器内 `tmp/server.log`（`docker logs` 看不到 loguru 的 INFO），**容器重建会清空** ⇒ `apply` 之后、试听之前的窗口要重新 `mark`。

## §7 边界与未动清单

- 本轮只部署这三个文件（+ compose 两条 mount 行与 `# [17]` 注记），无其它改动。
- 不动：`gain 0.25`（音量验收口径）、照明/天气/新闻/倒计时等其它功能、板侧固件；`6c9f7b51` 保持独立冻结。
- apply 前生产 =「B9 核心两件 + R12-FINAL 路由」；apply 后 =「B9 核心两件 + B7 路由」。
- 派生的既有修复项（暂停/续播、整曲播放、`close` 后重连等）由 B7 承载，随本次一并生效。
- 回滚加固的演练全部在**本机假 docker** 上完成（compose 内容哈希、健康状态、`up` 失败、装件失败、挂载未同步都是注入出来的）；真机上的 apply 时长、健康时序与 import 探针仍由窗口内的一次 `apply` + 部署后复核覆盖。

## §8 空闲窗口建议

- 建议选设备闲置、可中断 5–10 分钟的时段：`apply` ≈ 1 分钟，试听 §6 需 20–30 分钟。
- 窗口内三步：跑 `apply` → 看到 `FINAL_DEPLOY_OK` → 按 §6 试听；任何异常一条命令回滚（§5）。
- 窗口由负责人指定后，我按本单执行并回报（含 `verify` 输出与试听记录整理）。
