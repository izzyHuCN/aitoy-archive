# CHANGES-B6 —— 口令层重写（裸停 = 暂停、显式停 = 彻底停止、zh/en/es 三语）

- 日期：2026-10-15（容器门禁同日）
- 范围：**只改口令判定层**（`match_music_command` 及其词表/守卫）。交付、播放、下载、转码、
  文案、看门狗、入口恢复等路径**逐字节未动** —— B6 = B5 + 一次「整段替换口令层」的机械改动
  （§2 给出 hunk）。
- 部署状态：**未部署**。生产仍是 R12-FINAL `96ddf454…`，门禁跑前跑后各核一次（§4）。
- 本批后续补丁 **B7（尾部持有）** 修掉了 B6 门禁里暴露出来的「播放中说暂停会退化成彻底停止」，
  见 `CHANGES-B7.md`。

## §1 交付件与哈希（本机实算）

| 件 | 路径（相对 `takeover-20261013/`） | sha256 | 字节 |
|---|---|---|---|
| 候选 | `music-batch/code/aitoy_music_route.B6-CMD.py` | `fe9b6585ad63678a6f2502336c5ae26118d9d6e48cb9638399b4565940865fd7` | 267273 |
| 上一版（B5 口令） | `music-batch/code/aitoy_music_route.B5-CMD.py` | `4c66bb94b3719635bd95e5ccd620ce04e6159adad6d30636bdc0876b9846779c` | 262185 |
| 现役（回滚点） | `music-merge-final/code/aitoy_music_route.R12-FINAL.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |
| 差异 B5→B6 | `music-batch/evidence/b5-to-b6.diff` | `fcd444eeeb78522fe6e940269fcc42df2eb5ac845e0cbb4a9b1c1e95328f8ba4` | 14859 |
| 差异 R12-FINAL→B6 | `music-batch/evidence/r12final-to-b6.diff` | `a3573e53dabc34479ad41e110836378694c1c410fb8e92643e8e56ae1aacbf41` | 115494 |
| 口令层块（生成输入） | `music-batch/blocks/B6-COMMANDS.py.txt` | `8515fb593ca3fd4dd936a6b781b5c0ccb0546ff6218c17e9f8d4f96bb518aff4` | 18050 |
| 口令层测试块 | `music-batch/blocks/TESTB6-COMMANDS.py.txt` | `9ebb9af75acfa69118826193e484aec400b36b7f5017d0ef1fa4bfb31dd819b3` | 27968 |
| 生成器 | `music-batch/make_b6_command_candidate.py` | — | 18866 |
| 清单 | `music-batch/SHA256SUMS-B6.txt` | `4e498f16c0387913908247a44f96528ad0b8f9cebd1b9a988dac9ec3cbd181ee` | 2717（21 行） |

五套离线套件与核对器（同一目录：`music-batch/tests/`、`music-batch/evidence/`）：

| 套件 | sha256 | 字节 | 改了什么（相对 B6 前的一代） |
|---|---|---|---|
| `test_b6_offline.py` | `86f37690abe000a67d456f5f5ba499e8b7e2e924b6f0c08aeffcac3e83013466` | 42068 | 只有候选路径一行 |
| `test_b6_tags.py` | `61d8130bd4c942ec64b8bef9b68d835a1023178c80691937916119b1c7651134` | 15395 | import + 候选路径 + 标签 |
| `test_b6_close.py` | `2437098e3f656a5d73dd46dda8e3ec0728de76fd732aae73c4cc1a412a7a528e` | 10523 | import + 标签 |
| `test_b6_media.py` | `dfad1ca28ccf733b6ee7c225b175e362a57c5e6b9ec571ba333cb3486e1c8b52` | 41274 | import + 标签 |
| `test_b6_commands.py` | `9ebb9af75acfa69118826193e484aec400b36b7f5017d0ef1fa4bfb31dd819b3` | 27968 | 口令层测试块逐字节复制 |
| 核对器 | `evidence/b6_verify.py` | `92b325ce4375c5fbc677979ec26df4847f65dba84daedd501ec8d5adf0f6d479` | 44508（824 行，28 对） |
| 核对器生成器 | `tasks/_make_b6_verify.py` | `a40af4ca00b3d87bdcbaa7ab288b00fe76604eb51705b10419b52b37c7bd67e1` | 42638 |
| 多媒体路径探针 | `probes/probe_music_path.py` | `99fd96d23cf41a072ac7897f7c795b1516de0195ff42ef72876650acffe644b1` | 99683 |
| 探针生成器 | `tasks/_make_music_path_probe.py` | `f95e8c79e8a7235b2aab250318520313dd0f9a3958c48977b91d65b985a17ae6` | 6798 |
| 探针块 | `blocks/PROBE-MUSIC-PATH.py.txt` | `c091e9fc0542431b7f4de6e3e0ba11c5d2d7b5bd307dd97afd3c79a804b11d0a` | 26667 |
| 容器门禁脚本 | `tasks/_host_b6_gate.sh` | `409f330df1c447a35e6de526fd6a1b0a06d434064b8a1acd150fc7f4680180c0` | 4990 |

## §2 改动清单（B5 → B6，6 个 hunk / +135 −50）

1. `@@ -3459,18 +3459,24 @@` —— 横幅重写：四条纪律，③ 语言范围 = **zh 与 en 严格隔离，es 按用户
   明示同时接受西语与英语**，否定/引用两套都查；④ **裸停 = 暂停、显式停 = 彻底停止**。
2. `@@ -3515,16 +3521,18 @@` —— 英语裸停族从 stop 迁到 pause：
   `("stop",), ("stop","it"), ("stop","this"), ("stop","that"), ("stop","music"),
   ("stop","for","a","moment"), ("stop","for","a","second"), ("stop","for","a","bit")`；
   stop 族改为显式形状：`("stop","the","music"), ("stop","the","song"), ("stop","playing"),
   ("stop","playing","the","music"), ("turn","it","off"), ("turn","off","the","music"),
   ("shut","it","off"), ("silence",)`。
3. `@@ -3546,18 +3554,73 @@` —— 西语重写：删掉 B5 的「西语词折成英语」方案，新增西语原形表
   `COMMAND_ES_VERBS`（para/parar/parate/paren/detente→para；pausa 族；espera 族；
   apaga/quita；continua/sigue；siguiente/proxima；cambia/salta/otra）+ `COMMAND_ES`
   （pause / stop / resume / next 四族）+ `COMMAND_ES_FILLERS`（**不再含 musica/cancion/tema**
   —— 宾语说没说出口正是裸停与显式停的分界）+ 否定/引号词 + `COMMAND_TABLES` +
   `COMMAND_EN_COMPAT_LANGS = ("es",)` + `_command_attempts(language)`。
4. `@@ -3567,29 +3630,33 @@` —— 语言闸搬进 `_command_attempts`：**没有表的语言一律不接管**；
   es 先试西语表、再试英语表。
5. `@@ -3607,15 +3674,25 @@` + `@@ -3630,11 +3707,19 @@` —— `_command_blocked` 按 attempts 逐表取否定/
   引用词；`"do not"` / `"don't"` 对每张被尝试的表都成立；命中即短路、不进 LLM。
6. 中文三表**逐字未改**（生成器用 FREEZE 针逐条断言）。

生成器 `make_b6_command_candidate.py` 的守卫：B5 sha/字节/LF、块必须两末尾换行、
`CMD_START`/`BLOCK_ANCHOR` 各命中 1 次、被替换区间恰好 6 个 `def ` / 0 个 `async def `、
老中文三表逐字未改、`match_music_command(` 出现 2 次、`_command_ready(conn, text, command, language)`
1 次、口令层必须在 route 之前、判定必须在 `req = parse_request(` 之前、全文不得出现
`verified=False`、`check_families`（en/es 的 pause 与 stop 族不重叠、es 显式停形状 ⊆ stop）、
输出必须 LF、`py_compile` 失败即中止。输出 `CHANGES=1`。

## §3 证据（全部离线；装置在容器内独立 /tmp，假上游协议、真 Opus/发送节奏）

本机（`tasks\_host_b6_gate.sh` 之前先跑）：`B6_CMD_CHECKS=436 FAILURES=0 CMD_RESULT=PASS`、
`B6_VERIFY_CHECKS=420 FAILURES=0 B6_VERIFY_RESULT=PASS`（`evidence/b6-verify.txt`）。

容器门禁（`bash /tmp/b6-gate/gate3.sh`，job `pwsh-513`，执行环境
`python 3.10.21` / `xiaozhi-esp32-server`）：

| 项 | 结果（原文标签） |
|---|---|
| staging 哈希 | 与本地逐项一致 |
| py_compile | `COMPILE_OK` |
| offline | `CHECKS=148 FAILURES=0` / `RESULT=PASS` |
| tags | `B6_TAG_CHECKS=541 FAILURES=0` / `TAGS_RESULT=PASS` |
| close | `B6_CLOSE_CHECKS=28 FAILURES=0` / `CLOSE_RESULT=PASS` |
| media | `B6_MEDIA_CHECKS=212 FAILURES=0` / `MEDIA_RESULT=PASS` |
| commands | `B6_CMD_CHECKS=436 FAILURES=0` / `CMD_RESULT=PASS` |
| 矩阵 11 例 | `b6-close-inflight / b6-playing-switch / b6-stop / b6-normal / b6-race / b6-never-finish / b6-late-first / b6-normal-lateeos / b6-entry-fault / b6-entry-stop / b6-entry-late-first` 全部 `rc=0` |
| music-path 探针（门禁那一次） | `b6-music-path rc=4`：`MUSIC_PATH_CHECKS=56 FAILURES=30`、`MUSIC_PATH_RESULT=FAIL`（零交付 —— 探针自身分派 bug，已修，见下） |
| music-path 探针（修好分派、跑在 B6 上） | `rc=4`：`MUSIC_PATH_CHECKS=56 FAILURES=18`、`MUSIC_PATH_RESULT=FAIL`（**真实缺陷**：S1 整曲交付全绿，S2–S5 全红） |

修好分派后的 `MUSIC_PATH_NOTES`（这是 B6 侧最硬的一条证据）：
`s1_encoded_frames=1086`、按 `source_sid` 统计的 WS_OPUS 也是 **1086**（1:1 到线，
`s1_ws_span_s=63.83`）、`s1_segments=11`、`s1_drain_seconds=59.636`、
`s1_task_done_after_drain=true`；`MUSIC_PATH_BACKPRESSURE` 的
`provider_q_max=1085 / arc_q_max=1079 / before_stop_max=787 / wait_for_room_calls=11 /
wait_for_room_slept=0 / queued_ms_max=0`。

18 条失败全部落在「正在播放时下口令」：S2 `resume=False`、`offset_ms=0`、`master=None`、
话术是「已经停了。」；S3 不重启；S4 显式停未消费、`stops 3 -> 3`；S4b 西语裸停无恢复点；
S5 `selections 4 -> 4`、新旧 sid 相同。根因见 `CHANGES-B7.md` §0。

## §4 生产锚点

| 时点 | 路径 | sha256 |
|---|---|---|
| 门禁前 | 容器 `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` 与宿主 `/opt/xiaozhi/patches/aitoy_music_route.py`（同一文件 bind mount） | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` |
| 门禁后 | 同上，两处复核 | 同值（`ANCHOR_EXPECT 96ddf454…` 一致） |

生产文件 mtime `2026-10-15 18:05:47 +0800`。门禁全程只读生产文件（只做 `sha256sum`）。

## §5 已知限制与未修项（必须随包带上）

1. **暂停在真实播放时退化成停止** —— B6 门禁暴露，本批由 **B7** 修（纯新增 57 行，见
   `CHANGES-B7.md`）。B6 自身不修，因为改法要动交付核心。
2. **交付节奏闸在「10ms 入队完」这个时间尺度上失效** —— `_wait_for_room` 读的
   `_queued_ms` 与 sampler 的 `provider_q` 是同一个队列，交付循环那 11 次检查时 DTO 还在
   `tts_text_queue`（峰值 10）⇒ `queued_ms_max=0`、`slept=0`；真正的积压证据是
   `provider_q_max/arc_q_max/before_stop_max` 三个峰值。**本轮只记录、不修**（会动交付核心）。
3. **西语模式接受英语口令是用户裁定**（`COMMAND_EN_COMPAT_LANGS = ("es",)`）—— 属**正例**，
   不是缺陷；共享英语判句不等于西语自然说法已校准（西语自身正例、否定/引用/闲聊守卫另测）。
4. **板端未测**：容器证据只到「WS 发送」，不证明板端何时出声、何时停声（见 `OPERATE-B6.md`
   §5 与 `FIRMWARE-B6.md`）。
5. 探针的曲目是合成 65s 正弦 + 假上游（`_prove_dup_fix.py`），真机验证仍走
   `OPERATE-B6.md` 的九条试听单。

## §6 复现（本机）

```
cd takeover-20261013/music-batch
python make_b6_command_candidate.py        # B6_SHA / B6_TO_...  必须与 §1 一致
python evidence/b6_verify.py               # B6_VERIFY_CHECKS=420 FAILURES=0
python tasks/_make_b6_verify.py --check    # 核对器与磁盘一致
python evidence/_run_b6_suites.py          # 五套件，SUITES=5 FAILED_RC=0
```

容器：`scp b6-gate.tgz` → `bash /tmp/b6-gate/gate3.sh`（脚本入树副本
`tasks/_host_b6_gate.sh`，sha `409f330d…`）。
