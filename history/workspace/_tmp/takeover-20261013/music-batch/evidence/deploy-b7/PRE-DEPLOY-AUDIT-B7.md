# B7 部署前合并审计（预部署一页纸）

记录时间：2026-10-15 晚（第 8 轮）｜范围：本地装置 + 全部清单 + 门禁证据 + 部署装置｜**本件不做任何写入动作，只汇总可复算的数字**。

## 0. 结论

1. 生产在跑 **R12-FINAL**（`96ddf454…`/192341，2026-10-15 18:05:47 部署，`DEPLOY_RESULT=PASS`）。
2. 候选 **B7-PAUSE**（`a4d907e3…`/271171）在离线五套件与矩阵 11 例上全绿；唯一红项是 music-path 的 S5 三条，已定性为**容器侧既有缺陷**（B6 同败：B7 3 失败 vs B6 18 失败）。
3. 部署装置（`_host_deploy_b7.sh`）`--check` 已跑通（`DEPLOY_CHECK=OK`），试听第 ⑧ 条对账驱动（`_host_listen_recon.sh`）部署前基线 `RECON_RESULT=PASS`。
4. ⇒ **可以放行**；放行只需一条命令，回滚只需换回一个文件或置 `AITOY_MUSIC=0`。

## 1. 本地装置复跑（本轮，真实退出码）

| 装置 | 命令 | 数字 | 结果 |
| --- | --- | --- | --- |
| 冻结核对器 | `cd music-batch; python evidence/b7_verify.py` | `B7_VERIFY_CHECKS=81 FAILURES=0` / `B7_VERIFY_RESULT=PASS` | PASS（RC=0）|
| 五套件 | `cd music-batch; python evidence/_run_b7_suites.py` | `SUITES=5 FAILED_RC=0`；offline `RC=0 lines=48`；tags `541/0`；close `28/0`；media `212/0`；commands `436/0`（各 `*_RESULT=PASS`）| PASS（RC=0）|

注：offline 套件在本地以「RC=0 + 48 行」体现（其 `CHECKS=` 汇总行由容器内门禁变体打印，gate8 记录为 `CHECKS=148`）。

## 2. 九份清单逐行复算

| 清单 | 行数 | sha/字节不符 | 路径基准 |
| --- | --- | --- | --- |
| `SHA256SUMS-PREFLIGHT.txt` | 10 | 0 | `C:\AITOY\_tmp\takeover-20261013` |
| `SHA256SUMS-B1.txt` | 7 | 0 | 同上（该文件为 CRLF）|
| `SHA256SUMS-B2.txt` | 10 | 0 | `…\takeover-20261013\music-batch` |
| `SHA256SUMS-B3.txt` | 14 | 0 | `…\takeover-20261013` |
| `SHA256SUMS-B4.txt` | 17 | 0 | 同上 |
| `SHA256SUMS-B5.txt` | 20 | 0 | 同上 |
| `SHA256SUMS-B6.txt` | 21 | 0 | 同上 |
| `SHA256SUMS-B7.txt` | 29 | 0 | `C:\AITOY\_tmp` |
| `SHA256SUMS-gate8.txt` | 22 | 0 | `C:\AITOY\_tmp` |
| **合计** | **150** | **0** | — |

说明：`SHA256SUMS-B3.txt` 有一行是不带字节列的旧格式 —— `a284e631a9250bc29b97dae4043226a331ca0556d17631c4ed95ed20f5ee440b  music-batch/evidence/_run_b3_verify.py`；该文件在盘上 1275 B，sha 与本行一致，故不计为缺陷（复算脚本须允许缺 size 列）。

## 3. 门禁证据（gate8，已入树）

| 件 | sha256 | 字节/行 |
| --- | --- | --- |
| `/tmp/b8-gate-out.tgz` | `82e10be98f870f85699c53c1f9e4ef1223fe3a45edfc55edd5103a9efcf52fc3` | 751228 |
| `/tmp/b8-gate.log` | `5022293e2089b26c8ed1faa2c7c640ebcd1662e7ea30eb8731dfda5781af902d` | 12571 B |
| `SHA256SUMS-gate8.txt` | `f11a196d…` | 3017 B / 22 行 |
| `evidence/gate8/PROVENANCE.md` | `d594165a…` | 5910 B |

门禁结论（`matrix.exit`/`suites.exit`，已逐条复核）：五套件全 `FAILURES=0`；矩阵 11 例全 `rc=0`；`b8-cross-b6-baseline rc=0`；music-path `rc=4`（58 项 3 失败，S5 三条）；music-b6-baseline `rc=4`（58 项 18 失败）。

## 4. 部署装置与第 ⑧ 条对账

| 件 | sha256 | 字节 | 说明 |
| --- | --- | --- | --- |
| `tasks/_host_deploy_b7.sh` | `cae69720299a197a9ead912dab3bbe0cfd4b7da7f81cbfc223b3497334b3e1f3` | 11040 | `--check` 默认零写入；`--apply` 才落盘 |
| `evidence/deploy-b7/b7-deploy-check-20261015.log` | `23ed62068faeeb835213c1bb6e0e5315914494304fc80d2a9dddedca6be3a8a8` | 4567 | 末行 `DEPLOY_CHECK=OK`／`CHECK_EXIT=0` |
| `tasks/_host_listen_recon.sh` | `096f086f5658c2c11573a45d9f35f6d277aee7f111274841abbbda0e8b1cabdc` | 4971 | 只读；`--expect auto|b7|r12` |
| `evidence/deploy-b7/listen-recon-baseline-20261015.log` | `10a3ea9268b1e0c6b6f3bc48ca187bdf2f888f3f2226fd568a32ede727dc964e` | 3706 | 部署前基线 `RECON_RESULT=PASS` |
| `evidence/deploy-b7/compose-drift-20261015.txt` | `13bb1fcb…` | 3251 | compose 漂移记录 |

## 5. 锚点（改一个字节即失败）

| 角色 | sha256 | 字节 |
| --- | --- | --- |
| 生产（R12-FINAL，已部署）| `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |
| 候选（B7-PAUSE，待装）| `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef` | 271171 |
| compose（现行）| `553b9ec24f8b1c56abfc32841e48e1e6425d37467ab014b5c6aa2aa0c2dcd50e` | 11781 |

`docker-compose.cloud.yml` 相对 R12 时代（`6dfc590f…`/11679）只多 1 行机器狗 TTS 挂载（`dog_r1_edge731.py`），音乐接线（:99 挂载、:60-64 五键 env）未变。

## 6. 放行与回滚

放行（一条命令，落到生产容器）：`bash /tmp/b7-deploy/_host_deploy_b7.sh --apply`

回滚三档：
1. 换回 R12-FINAL 文件（`96ddf454…`/192341）→ 重建容器；
2. `/opt/xiaozhi/.env` 置 `AITOY_MUSIC=0` → 重建容器（音乐功能整体下线）；
3. 驱动自带失败自动回滚（任何复核不通过即回装 R12-FINAL 并 `DEPLOY_RESULT=FAIL`）。

## 7. 复算命令（本页所有数字）

```
cd C:\AITOY\_tmp\takeover-20261013\music-batch
python evidence/b7_verify.py            # 81/0 PASS
python evidence/_run_b7_suites.py       # SUITES=5 FAILED_RC=0
# 清单逐行复算见 §2（150 行 / mismatch 0；B3 含 1 行无 size 旧格式）
```

