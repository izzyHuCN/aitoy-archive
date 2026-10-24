# evidence/gate8/ 归档说明（gate8 门禁原始输出）

## 这是什么
2026-10-15 22:58–23:15（宿主本地时间 CST = UTC+8）在门禁宿主 `/tmp/b8-gate/` 上执行 `gate8.sh` 得到的**全部原始输出**，
scp 回本机后**逐字节归档**到本目录。本目录与 `../SHA256SUMS-gate8.txt` 均不在任何 B* 清单内（见 §6）。

门禁运行期间与运行之后，生产锚点均未被改动 —— `b8-gate.log` 尾部三行即证据：

```
96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df  /opt/xiaozhi-esp32-server/patches/aitoy_music_route.py
96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df  /opt/xiaozhi/patches/aitoy_music_route.py
ANCHOR_EXPECT 96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df
```

候选只在 `/tmp/b8-gate/` 下被 import（探针以 `--module` 指向该副本），从未装入生产路径。

## 来源与快照

| 项 | 远端路径 | 字节 | sha256 |
|---|---|---|---|
| 结果快照 | `/tmp/b8-gate-out.tgz` | 751228 | `82e10be98f870f85699c53c1f9e4ef1223fe3a45edfc55edd5103a9efcf52fc3` |
| 运行日志（159 行） | `/tmp/b8-gate.log` | 12571 | `5022293e2089b26c8ed1faa2c7c640ebcd1662e7ea30eb8731dfda5781af902d` |
| 门禁脚本 | `/tmp/b8-gate/gate8.sh` | 6587 | `3527197d1879f9e15bb97e4b9de292da7732662dbf1456eb12bb0b922f2b41d5` |
| 候选/探针/套件 | `/tmp/b8-gate/{code,probes,tests}/` | — | 逐件见 `b8-gate.log` 开头的 `=== host staged hashes ===` 段 |

本机落地点：`C:\AITOY\_tmp\gate\b8-gate-out.tgz`（tar sha 与上表一致）、`C:\AITOY\_tmp\gate\b8-gate.log`；
解包到 `C:\AITOY\_tmp\gate\b8-gate-out-x\b8-gate-out`，再逐文件复制到本目录（不重命名、不改行尾、不改编码）。
入树的门禁脚本副本是 `music-batch/tasks/_host_b7_gate.sh`（6587 B，`3527197d…`），与远端 `/tmp/b8-gate/gate8.sh` **逐字节相同**。

## 文件清单（完整 sha256 见 `../SHA256SUMS-gate8.txt`，22 行）

追踪（探针原始 trace，14 件）：

| 文件 | 行数 | 字节 | sha256(前 16) |
|---|---|---|---|
| b8-close-inflight.txt | 59 | 9807 | 15719f6bb3aee36d… |
| b8-cross-b6-baseline.txt | 6760 | 1270283 | 6e865df6be276143… |
| b8-entry-fault.txt | 4052 | 762651 | e833473ca85ee771… |
| b8-entry-late-first.txt | 3325 | 614143 | 7ae0ea54f59d058e… |
| b8-entry-stop.txt | 3422 | 630488 | 2d2cebe79fdf346f… |
| b8-late-first.txt | 3302 | 611677 | ebc829d459b134b4… |
| b8-music-b6-baseline.txt | 13798 | 2490638 | 61cbd7c6a8580399… |
| b8-music-path.txt | 15477 | 2787670 | c8f96f4dcee7badd… |
| b8-never-finish.txt | 1587 | 320879 | 855fd6d44ee4682f… |
| b8-normal-lateeos.txt | 3302 | 611588 | dd14982ea7b5d7ab… |
| b8-normal.txt | 3323 | 613714 | b752f34250fb0e9e… |
| b8-playing-switch.txt | 6708 | 1263165 | 68871c24db14d249… |
| b8-race.txt | 3306 | 613258 | cc209425a6a47a65… |
| b8-stop.txt | 3422 | 630526 | 8c5ab8aa861e0037… |

套件输出 + 退出码 + 日志（8 件）：

| 文件 | 行数 | 字节 | sha256(前 16) |
|---|---|---|---|
| b8-gate.log | 159 | 12571 | 5022293e2089b26c… |
| matrix.exit | 14 | 285 | 99343dbe6eaac796… |
| suites.exit | 5 | 99 | 944e45b188be0372… |
| test_b7_close.py.txt | 12 | 717 | 760e377d8f5c67be… |
| test_b7_commands.py.txt | 13 | 790 | 8ba064b73a2a5dae… |
| test_b7_media.py.txt | 54 | 7626 | f277359ebcb4c605… |
| test_b7_offline.py.txt | 102 | 13180 | 8c7427a544e49a4d… |
| test_b7_tags.py.txt | 18 | 2425 | 8ae9212997326fe1… |

## 复算（不依赖远端）

清单行格式与既有清单一致（`sha256␠␠相对路径␠␠字节数`，路径基准 `C:\AITOY\_tmp`）：

```powershell
cd C:\AITOY\_tmp
python -c "import hashlib,pathlib;rows=[l.split('  ') for l in pathlib.Path('takeover-20261013/music-batch/SHA256SUMS-gate8.txt').read_text(encoding='utf-8').splitlines() if l.strip()];bad=[r[1] for r in rows if hashlib.sha256(pathlib.Path(r[1]).read_bytes()).hexdigest()!=r[0] or str(pathlib.Path(r[1]).stat().st_size)!=r[2].strip()];print('ROWS',len(rows),'MISMATCH',len(bad),bad)"
```

期望：`ROWS 22 MISMATCH 0 []`。

## 本次快照自带的判据（原文，未改写）

* `suites.exit` 5 行全 0：`test_b7_offline.py 0` / `test_b7_tags.py 0` / `test_b7_close.py 0` / `test_b7_media.py 0` / `test_b7_commands.py 0`；
  对应 `test_b7_*.py.txt` 里的 `FAILURES=0`（CHECKS 148 / 541 / 28 / 212 / 436）。
* `matrix.exit` 14 行：11 例 `rc=0`（boundary 4：close-inflight / playing-switch / stop / normal；layer2 4：race / never-finish / late-first / normal-lateeos；entry 3：entry-fault / entry-stop / entry-late-first）
  ＋ `b8-music-path rc=4` ＋ `b8-music-b6-baseline rc=4`；跨模式对照 `b8-cross-b6-baseline rc=0`。
* `b8-gate.log` 尾部：`82e10be9…  /tmp/b8-gate-out.tgz` 与 `GATE8_DONE`。
* 编译门：`=== py_compile candidates + probes under container python ===` 段为 `COMPILE_OK` / `COMPILE_RC=0`，解释器是**容器内 Python 3.10.21**。

music-path 的两行 rc=4 是**既有缺陷**（同一探针下 B7 失败 3 条、B6 对照失败 18 条，S5 三条逐字相同），判读见 `CHANGES-B7.md` §3.4 与 `DEPLOY-REVIEW-B7.md` §3.3，不视为发布阻断项。

## 与清单的关系

* 本目录 22 件与 `SHA256SUMS-gate8.txt`（3017 B，`f11a196d3896ee081cd0bd91d793fa1c17684dc03fd4a491fb97b4f46cdb90d0`）**不在** `SHA256SUMS-PREFLIGHT/B1..B7` 内；
  `SHA256SUMS-B7.txt` 仍为 29 行 / 3714 B / `7b93a43e7c397a40f4b75e659f2096ccb84063fe4868552ec50d7951f446700b`，未被本次归档改动。
* 归档**只新增**本目录与 `SHA256SUMS-gate8.txt`，不改动任何已发布文件。

## 局限

* 不覆盖真机听感（设备端扬声器/麦克风），真机验收见 `OPERATE-B6.md` 九条。
* 套件在门禁宿主上执行，宿主 Python 版本未写入日志；与容器解释器（3.10.21）的编译门是分开的两件事。
