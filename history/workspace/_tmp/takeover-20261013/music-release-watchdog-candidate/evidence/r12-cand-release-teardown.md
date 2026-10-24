# 增量证据：播放通道强清 + 停止收尾观察层补装（R12 候选）

状态：**离线候选（WIP，未部署）**。生产模块与配置未改动、未重建。

> **状态更新（2026-10-15，Asia/Shanghai）**：本文档是**增量①**（交付后 FILE 上 WS 观察层 + 三处显式 max 有界化 + 播放通道强清 / 停止收尾补装）当时的快照。文中 SHA 与数字（候选 `97a133e6…`/183335 B、探针 `03ea135f…`/46478 B、离线 123 断言、diff +1004/−5）**均为历史值，已被增量②③取代**；其中与 race / 帧数泄漏有关的旧结论请以增量③ §4 的夹具重塑说明为准（旧断言在原理上不可满足）。
> 
> 定稿以 `HANDOFF-R12-CAND.md` 与 `evidence/r12-cand-intro-withhold.md` 为准：候选 `8c9cd4102bb1e978078ed758c0edc77d3545436933add67ce2a04815f147071e`（190714 B）、探针 `2bfa5625f59a10b6e018a2f1bc602f805edaf35952cce480114acc8a4c87d5f7`（58342 B）、离线 `CHECKS=148 FAILURES=0 RESULT=PASS`、diff `b6d3286f…`（1208 行 / +1115 / −5）、f16 九场景全绿。

## 文件与摘要

| 角色 | 路径 | SHA256 | 大小 |
| --- | --- | --- | --- |
| 候选 | code/aitoy_music_route.R12-CAND.py | 97a133e677eadeb8d93ae23aa9851b346cb3f54f4f8cfdfd6501213f63d48d8f | 183335 |
| 现役基线（只读保全） | prev/aitoy_music_route.PREV-R11.py | f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0 | 134595 |
| 真 provider 探针 | tests/_probe_layer2_cand_two_turns.py（由 tests/_make_cand_probe.py 生成） | 03ea135fb49aa7603a813ab5f53dc998b58f83087925925a9e41fbaa40b9230b | 46478 |

## 本增量改了什么（候选）

- `_purge_playing_audio(conn, tts, sid, *, why)`：同步、有界、只对本连接生效的播放通道强清：`audio_rate_controller.stop_sending()` + `reset()`，失败只记账不抛。交付 ③（真 stop）之前执行。
- `_handle_stop`：`state['playing']=False` 之后先补装观察层（`_watch_for(conn, conn.tts)`，因为 `_supersede` 刚 `_drop_watch`），再强清播放通道，之后才走 `handleAbortMessage`。停止回复的 sentence_start 因此可被归属、不再成 orphan。
- 记账：`_bounded_release_teardown` 的 warning 增补 `purged=<stop_sending>/<queue_cleared>`。

## 离线段

- `python tests/test_release_watch_offline.py` → `CHECKS=123 FAILURES=0 RESULT=PASS`，exit 0（evidence/r12-cand-offline-suite-run6.txt）。新增 T18：强清成功/无控制器/控制器抛异常三态 + 接线守卫（`_purge_playing_audio` 必须在 `_handle_stop` 中且早于 `import handleAbortMessage`，`_bounded_release_teardown` 必须调用）。
- 候选与探针 `py_compile` exit 0。

## 真机（SSH → 云主机 8.138.210.26 → 容器 xiaozhi-esp32-server，只用容器活件 + 假上游协议）

命令模板（在远端宿主执行；`--expect-sha` 门禁拒绝生产件）：

```
docker exec -e AITOY_MUSIC_SETTLE_BOUND=3 -e AITOY_MUSIC_ANNOUNCE_BOUND=4 xiaozhi-esp32-server \
  python3 -u /tmp/codex-layer2/_probe_layer2_cand_two_turns.py \
  --helper /tmp/codex-layer2/_prove_dup_fix.py \
  --music /tmp/codex-layer2/aitoy_music_route.R12-CAND.py \
  --expect-sha 97a133e677eadeb8d93ae23aa9851b346cb3f54f4f8cfdfd6501213f63d48d8f <MODE>
```

`AITOY_MUSIC_SETTLE_BOUND=3` / `AITOY_MUSIC_ANNOUNCE_BOUND=4` 是**短测试参数**，不是生产默认值（生产默认 12s / 8s）。

| 场景 | 命令要点 | 退出码 | 关键证据行 |
| --- | --- | --- | --- |
| stop 正常（B1） | `--mode stop --rounds 2 --stop-round 2 --stop-gap 0.35` | 0 | `purged released audio sid=642466ce… why=stop stop_sending=True queue_cleared=True`；`settle watchdog: device stop confirmed … after_ms=423/840 cause=settle`；`STOP_SENTENCE spoken=true bounded_failure=false` |
| stop 坏通道（B2） | 同上 + `--fail-round 2`（收尾响应永不返回） | 0 | `settle watchdog timeout sid=d8850e24… bound=3.0s cause=settle stops_seen=1`；`gave up … waited=3.422s cancel_sent=True revoked=1 frames_dropped=0 purged=True/True stop=send_tts_message`；`failure announcement confirmed sid=0648c573…`；`STOP_SENTENCE spoken=false bounded_failure=true closing_spoken=true display_fallback=false` |
| 正常两回合（**生产默认 bound**，无 env 覆盖） | `--mode normal --rounds 2` | 0（evidence/r12-cand-defaultbounds-p4.txt） |
| 正常两回合（短测试参数 3s/4s） | `--mode normal --rounds 2` + `-e AITOY_MUSIC_SETTLE_BOUND=3 -e AITOY_MUSIC_ANNOUNCE_BOUND=4` | 0 | `file_source_frames=500, unmapped_frames=0, map_reads_absent=0`；`settle watchdog: device stop confirmed … after_ms=423` |
| 迟首 PCM | `--mode late-first --rounds 2 --tts-delay 2.0` | 0（p4 复跑，evidence/r12-cand-latefirst-p4.txt） | `intro subtitle confirmed before delivery sid=4dab2dcc… waited=1.017s` |
| 迟结束响应（迟 EOS） | `--mode normal --rounds 2 --finish-delay 2.0` | 0（evidence/r12-cand-lateeos-p4.txt） |
| 永不返回结束响应 | `--mode never-finish --rounds 3` | 0（p4 复跑，evidence/r12-cand-neverfinish-p4.txt） | `never_finish_swallowed=6, synthetic_cancel_acks=3, file_source_frames=1000`；round1 `settle_failed_for` 有值、round2 `release_failed_for` 有值 |
| 新回合竞态 | `--mode race --rounds 3 --race-gap 1.0` | 0 | `RACE_NEXT_ROUND number=1/2 gap=1.0`；被顶替回合的 FILE 帧未上 WS；恢复回合自己下发 ≥500 FILE 帧、首帧已确认、playing=true、看到自己的 stop |

生产件在每次运行后复核仍为 `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0`（未改动、未重建、未重启服务）。

## 回归与 diff（本轮收尾实测）

- 离线回归：`python tests/test_release_watch_offline.py` → `CHECKS=123 FAILURES=0 RESULT=PASS`，exit 0。
- PREV→候选 diff：`evidence/r12-cand-prev-to-cand.diff`（unified，n=3），1097 行 / +1004 / −5，SHA256 ac549b853d6c38048f039a9f5cdbb64784ee52517540f08b136543e72ad556f5，54463 字节。生成脚本 tests/_make_diff.py。
- 六个真机场景的退出码：stop-b1=0、stop-b2=0、normal=0、late-first=0、never-finish=0、race(3 回合)=0（全部 LAYER2_CAND_DONE，无 AssertionError）。
- 生产完整性（最终复核）：宿主 `/opt/xiaozhi/patches/aitoy_music_route.py` 与容器 `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` 均为 f05d7300…，134595 字节，mtime 仍为 2026-10-14 18:21；容器 Up 5 小时（未重建、未重启）。候选与探针只存在于容器 /tmp/codex-layer2。
## 未验证 / 不标通过

- 只证 WS 侧的「已发送」，不等于板端已播放或听得见；失败提示的「已确认」同样只到 WS。
- 竞态模式下被顶替回合的收尾结论由夹具吞掉（这是场景设定），恢复回合才拿到真实结束响应。
- 生产 37 秒等待的真实上游 RTT 仍缺证据；本夹具只证明有界收尾机制。
- 生产默认 bound 已在**正常路径**整轮跑过（exit 0）；但迟首/迟 EOS/永不返回/竞态/停止这几路仍只跑过 3s/4s 短测试参数，未按默认值覆盖。
