# evidence/deploy-b7/ —— B7 部署前置证据（只读）

本目录是 B7 部署（尚未执行，等放行）的**只读**前置证据，全部由 `tasks/_host_deploy_b7.sh --check` 在宿主上产生，
不写任何生产路径。本目录不在 `SHA256SUMS-PREFLIGHT/B1..B7` 内（那八份清单逐字节冻结），只新增文件、不改动已发布文件。

驱动 `tasks/_host_deploy_b7.sh`（远端 `/tmp/b7-deploy/_host_deploy_b7.sh`）：`cae69720299a197a9ead912dab3bbe0cfd4b7da7f81cbfc223b3497334b3e1f3`/11040 B。

| 文件 | 字节 | sha256 |
|---|---|---|
| b7-deploy-check-20261015.log | 4567 | `23ed62068faeeb835213c1bb6e0e5315914494304fc80d2a9dddedca6be3a8a8` |
| compose-drift-20261015.txt | 3251 | `13bb1fcb70bd7aed29fcfb044c991f08582b071dc25079706ec3051273dd4a7f` |
| listen-recon-baseline-20261015.log | 3706 | `10a3ea9268b1e0c6b6f3bc48ca187bdf2f888f3f2226fd568a32ede727dc964e` |
| PRE-DEPLOY-AUDIT-B7.md | 5317 | `6f536afa203e62052b0822d4f08361a5a429f6f7b270867b16edc21d78314e93` |
| LISTEN-RECORD-TEMPLATE.md | 2440 | `df062c0309192712e4dda2a3f1520fbef5d882204266551b9e7dfc92cfb90424` |
| staging-recheck-20261015.txt | 1379 | `ded675ad78baea8bfd118594fa210ac97b0f819e0ecc73cb65dbb06b76fca7b6` |

## 如何复算

```powershell
# 1) 上传驱动（幂等覆盖 /tmp 下的副本）
scp -i C:\Users\26922\.ssh\aitoy-expo-key.pem C:\AITOY\_tmp\takeover-20261013\music-batch\tasks\_host_deploy_b7.sh ecs-user@8.138.210.26:/tmp/b7-deploy/_host_deploy_b7.sh
# 2) 只读预检
ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 "bash /tmp/b7-deploy/_host_deploy_b7.sh --check"
```

期望：`DEPLOY_CHECK=OK`（退出码 0），且日志里 `GATE_FAIL` 出现 0 次。

## 远端 staging 复核（2026-10-15 晚，第 8 轮）

`/tmp/b7-deploy/_host_deploy_b7.sh` = `cae69720…`/11040（与本地一致）；`/tmp/b8-gate/code/aitoy_music_route.B7-PAUSE.py` = `a4d907e3…`/271171；生产宿主与容器模块同为 `96ddf454…`/192341；容器 `running-healthy`；`/tmp` 余量 55G。原文见 `staging-recheck-20261015.txt`。

## 关键读数（2026-10-15 23:38 CST）

* 候选（宿主 `/tmp/b8-gate/code/aitoy_music_route.B7-PAUSE.py`）：`a4d907e3…`/271171 B，容器 Python 语法门 `SYNTAX_OK`；
* 现役模块：宿主与容器同为 R12-FINAL `96ddf454…`/192341 B；
* hook `45652540…`；compose `553b9ec2…`/11781 B（漂移见同目录 `compose-drift-20261015.txt`）；
* 容器 `healthy`、healthz 8000/8002 = 200/200、env 五键齐；
* 音乐数据面基线：`music_audio_files=0`、`ledger_lines=9`、`audio_helpers_running=0`；
* 空闲门：`established_800x=0`、`recent_business_lines=0`（apply 模式下为硬门）。

## 真机试听第 ⑧ 条（云侧只读对账）用什么跑

`tasks/_host_listen_recon.sh`（只读：sha256sum / wc / ls / docker inspect|logs|exec env / ss / ps / curl，不写任何生产路径）。

```bash
bash /tmp/b7-deploy/_host_listen_recon.sh --expect b7 --since 30m --label after-listen
```

判据：末行 `RECON_RESULT=PASS`（退出码 0）或 `RECON_RESULT=WARN`（退出码 1，逐条 `RECON_WARN` 给出原因）。
本目录的 `listen-recon-baseline-20261015.log` 是**部署前基线**（`--expect r12 --since 48h`，`RECON_RESULT=PASS` / `module_is=r12`），部署后与试听后各跑一次即可对照（模块 sha、日志计数、台账、残留）。

`--apply` 才会写生产：备份 → 装模块 → `compose config -q` → 只重建 voice → 复核（healthy/healthz/容器 sha/env 五键/Traceback=0）→ 任一步失败即回滚到 R12-FINAL 并 `DEPLOY_RESULT=FAIL`。
