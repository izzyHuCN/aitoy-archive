# R12 候选 · 增量③：引导字幕门升级为「不发音乐」闸 + 有界收尾的回合归属 + 竞态夹具重塑

日期：2026-10-15（Asia/Shanghai） 状态：**候选未部署**（生产件未改动、未重建、未重启）

## 0. 本轮定稿件与校验和

| 角色 | 路径 | SHA256 | 大小 |
| --- | --- | --- | --- |
| 候选 | `code/aitoy_music_route.R12-CAND.py` | `8c9cd4102bb1e978078ed758c0edc77d3545436933add67ce2a04815f147071e` | 190714 |
| 现役基线（只读保全） | `prev/aitoy_music_route.PREV-R11.py` | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0` | 134595 |
| 真 provider 探针（由 `tests/_make_cand_probe.py` 生成） | `tests/_probe_layer2_cand_two_turns.py` | `2bfa5625f59a10b6e018a2f1bc602f805edaf35952cce480114acc8a4c87d5f7` | 58342 |
| PREV→候选 diff | `evidence/r12-cand-prev-to-cand.diff` | `b6d3286f2b98d30236ff7cabd9a03575fbed38e9983067f3c009954de975bb83` | 61953（1208 行 / +1115 / −5，`tests/_make_diff.py` 现场重生成，SHA 与文件一致） |

## 1. 本增量改了什么（全部在候选件里）

### 1.1 引导字幕门从「提前清空」升级为「不发音乐」闸

- 新增 `INTRO_LATE_ZH = "开场那句话还没送到设备上，这次先不放音乐了，待会儿再点一次吧。"`（收尾话术，不是泛化失败句）与 `DEFAULT_INTRO_BOUND=8.0`（注释改为「超时不交付音乐」）。
- `_await_intro_subtitle(conn, watch, sid)` 改为三态：`"confirmed"`（本 sid 的 sentence_start 已实际发出）/ `"absent"`（没有待确认项）/ `"late"`（超时，或事件置位但未确认）。超时日志：`intro subtitle NOT confirmed in {}s; music will be withheld sid={}`。**任何分支都不自己清映射。**
- 交付块（`_play_after_intro`）在 `intro_state == "late"` 时走**新的不发分支**：日志 `music withheld: intro subtitle late sid=… waited=… bound=…`、记账 `state['intro_failed_for']=sid`、`_safe_unlink(wav)` + `files.discard`、`await _bounded_release_teardown(..., cause="intro", turn=turn)`，然后 **return —— 一个音乐帧都不进队列**。`watch.begin_release(sid, wav)` 仍在 `_put(tts, _dto_file(...))` 之前，另有 `release gate: intro_state={}` 记录实际取值。

### 1.2 有界收尾的回合归属（记账键 / 话术 / 被超车后闭嘴）

- `_bounded_release_teardown(..., *, cause="release", announce_text=None, turn=None)`：`failure_key = {"settle":"settle_failed_for","intro":"intro_failed_for"}.get(cause, "release_failed_for")`；话术 `announce_text or {"settle":SETTLE_TIMEOUT_ZH,"intro":INTRO_LATE_ZH}.get(cause, RELEASE_TIMEOUT_ZH)`；记账日志带 `label`（settle/intro/release）。
- **两次复核**（这是本增量最关键的止血点）：① cancel_session 等待之后、④ 设备 stop 等待之后，都用 `_owned()`（= `_current(conn,state,gen,sid,turn=turn)`）复核；若本回合已被新回合取代，则只做 `watch.revoke_pending(sid)` + `watch.drop_file_frames()`、只写 `state[failure_key]=sid`，并记 `… teardown stopped after cancel wait: turn superseded …` / `… during stop wait … (no closing line, channel left to the new turn)`，**不 purge、不 stop、不说收尾话、不动 `playing`/`failed_for`**。
- turn 贯通：`_arm_release_watchdog(..., turn=)` / `_watch_release(..., turn=)`、`_arm_settle_watchdog(..., turn=)` / `_watch_settle(..., turn=)`；`turn=None` 时取 `_current_turn()`，`_fail_once` / `_handle_stop` 的调用点均显式传 `turn=turn`。
- `_bounded_failure_announce(..., *, turn=None, cause="release")`：进门先复核（被取代则记 `… closing line skipped, turn superseded …` 并返回 False）；**改 `conn.sentence_id` 之前**的复核判据必须是**收尾 sid**（`_current(conn, state, gen, closing, turn=turn)`）——用旧 sid 会永远为假，把正常显示兜底也一起吞掉。

## 2. 离线单元证据（本机 Python 3.12）

`python tests/test_release_watch_offline.py` → **`CHECKS=148 FAILURES=0 RESULT=PASS`**，exit 0（原始输出 `evidence/r12-cand-offline-suite-run7.txt`）。本增量新增：

- **T19 `intro withhold`**：`cause="intro"` 的收尾话术/记账键正确；接线守卫用 `inspect.getsource(M._play_after_intro)` 断言 `intro_state == "late"` 分支**早于** `_put(tts, _dto_file(`，且该分支体内含 `cause="intro"`、`_safe_unlink`、`return`。
- **T20 `turn superseded during the cancel wait`**：cancel 挂起 0.3s 期间后台把 `state['gen']` 与 `conn.sentence_id` 换成新回合 → 旧收尾仍只请求旧 sid、不改新 sid、不 stop/purge、不发任何 ws json、不写 `playing`/`failed_for`，只写 `release_failed_for=旧 sid`；整段 < 1s。
- **T21 `overall deadline on the abnormal path`**：cancel + stop 双双永挂（bound 0.2s）时，`wait_for(teardown, 10)` 内返回且总耗时 < 0.2×3 + 1.0。

## 3. 真 provider / 编码 / 发送 / 假上游验证（云主机 8.138.210.26 → 容器 xiaozhi-esp32-server，全程禁网）

命令模板与短参数（`AITOY_MUSIC_SETTLE_BOUND=3`、`AITOY_MUSIC_CANCEL_BOUND=3`、`AITOY_MUSIC_STOP_BOUND=3`、`AITOY_MUSIC_ANNOUNCE_BOUND=4`，**不是生产默认值**）：`tasks/run_matrix_f16.sh`；单例：`tasks/run_race_f16.sh`。

### 3.1 f16 矩阵（9 场景，退出码全 0）

| 场景 | 命令要点 | 退出码 | 证据 | `file_source_frames` | `max_settle_ms` / `bound_sum_s` |
| --- | --- | --- | --- | --- | --- |
| 新回合竞态（重塑夹具） | `--mode race --rounds 3 --race-gap 0.5` | 0 | `evidence/ev-r12cand-race-f16.txt` | **0** | 11946 / 41 |
| 真永不返回结束响应 | `--mode never-finish --rounds 3` | 0 | `evidence/ev-r12cand-neverfinish-f16.txt` | 500 | 21719 / 41 |
| 停止（正常） | `--mode stop --rounds 2 --stop-round 2 --stop-gap 0.35` | 0 | `evidence/ev-r12cand-stop-b1-f16.txt` | 500 | 2245 / 41 |
| 停止（坏通道） | 同上 + `--fail-round 2` | 0 | `evidence/ev-r12cand-stop-b2-f16.txt` | 500 | 5074 / 41 |
| 迟首 PCM | `--mode late-first --rounds 2 --tts-delay 2.0` | 0 | `evidence/ev-r12cand-latefirst-f16.txt` | 500 | 32263 / 41 |
| 迟结束响应 | `--mode normal --rounds 2 --finish-delay 2.0` | 0 | `evidence/ev-r12cand-lateeos-f16.txt` | 500 | 33265 / 41 |
| 正常两回合（短参数） | `--mode normal --rounds 2` | 0 | `evidence/ev-r12cand-normal-f16.txt` | 500 | 31263 / 41 |
| 正常两回合（**生产默认 bound，无 env 覆盖**） | `--mode normal --rounds 2` | 0 | `evidence/ev-r12cand-defaultbounds-f16.txt` | 500 | 31252 / **58** |
| 引导字幕迟到（不发音乐） | `--mode intro-late --rounds 2 --tts-delay 10` | 0 | `evidence/ev-r12cand-introlate-f16.txt` | **0** | 13423 / 41 |

九个文件都含 `LAYER2_CAND_DONE` 且 `AssertionError` 命中 0；每个回合都记了 `settle_ms`，且都 ≤ `(bound_sum + 6.0)s` 的整体截止断言。

### 3.2 引导字幕迟到 → 不发音乐（`intro-late`，p6 + f16 两跑一致）

第 2 回合（`sid=e272a30e…`，`--tts-delay 10`）：

```
[aitoy music] intro subtitle NOT confirmed in 8.0s; music will be withheld sid=e272a30e08c24ee3ac6ba3b838823350
[aitoy music] music withheld: intro subtitle late sid=e272a30e08c24ee3ac6ba3b838823350 waited=8.008s bound=8.0
[aitoy music] purged released audio sid=e272a30e08c24ee3ac6ba3b838823350 why=intro-teardown stop_sending=True queue_cleared=True
[aitoy music] intro watchdog gave up sid=e272a30e08c24ee3ac6ba3b838823350 waited=8.43s cancel_sent=True revoked=1 frames_dropped=0 purged=True/True stop=send_tts_message
[aitoy music] release teardown: announcement NOT confirmed as spoken (display fallback=True) sid=9fe0d7f702b9421ea602e13f3ab2be7c
```

回合账：`intro_failed_for=e272a30e…`、`release_failed_for=null`、`ws_file_frames=0`、`stops` 1→3、`settle_ms=13423`；**全程 0 个 FILE 帧**。同类 p6 跑（`ev-r12cand-introlate-p6.txt`，`sid=9195fad6…`）日志逐行同形、同样 `display fallback=True`。

**口头边界（不标「已确认送达」）**：这两跑的收尾句都走了显示兜底——文本被下发但**未被确认上屏**，模块如实记录 `announcement NOT confirmed as spoken`。

### 3.3 新回合竞态（`race`，夹具重塑后才可达）

- `RACE_NEXT_ROUND number=1 gap=0.5 in_flight: true`、`number=2 … in_flight: true` —— **新回合确实在上一回合的音乐仍在飞行时到达**（这是本场景的前提，旧夹具做不到，见 §4）。
- 整个文件 `grep -c 'WS_OPUS.*FILE'` = **0**、`file_source_frames=0`：被超车回合的音乐一帧都没上 WS；三个回合的 `ws_file_frames` 全为 0。
- 最后一回合按新规则不发音乐（`intro_failed_for=5ab05e79…`、`settle_ms=11950`），且它的收尾句**已确认**上屏：`[aitoy music] release teardown: failure announcement confirmed sid=406233e9… cause=intro`，`sentence_start` 文本为「开场那句话还没送到设备上，这次先不放音乐了，待会儿再点一次吧。」。
- 记账：`release_failed_for=null`、`settled_for=null`、`subtitles=1`、`released_frames=0`、`ws_bytes_sent=3`、`ws_json_sent=3`（只有控制/收尾，没有音乐）。

### 3.4 其余场景的定向行（各短参数跑）

| 场景 | 关键证据行 |
| --- | --- |
| normal / late-first / late-EOS / defaultbounds | `release gate: intro_state=confirmed sid=…`；`delivered track=prove-0001 sid=… offsets=[19] gain=0.25 bytes=360908 ready_ms=990`；`settle watchdog: device stop confirmed … after_ms=423 cause=settle` |
| never-finish | 第 2 回合吞掉 SessionFinished 后：`release teardown: failure announcement confirmed sid=c954bcbe… cause=intro`；第 3 回合 `cause=release` 的失败句确认 + 自己的一次 stop |
| stop-b1 / stop-b2 | `purged released audio sid=9341047a… why=stop stop_sending=True queue_cleared=True`；`device stop confirmed … after_ms=423/841 cause=settle` |

## 4. 夹具重塑（只改测试侧，不改候选语义）

旧 race 夹具把交叉写在 `await asyncio.wait_for(state["task"], timeout=35)`（等本回合音乐任务结束）**之后**，因此「被超车时音乐仍在飞行」永不可达：那个时刻该回合要么已交付（帧是它在仍是通道主人时合法发的），要么已收尾（无音乐可泄）。旧断言因此只能报假警——f15 的失败原文正是 `race: a superseded round put 11 FILE frames on the wire`（那 11 帧发生在交叉之前）。

重塑后（`tests/_make_cand_probe.py` 的 rep E/F/G）：race 回合先只等 `--race-gap` 并宣布交叉（`in_flight=not music_task.done()`），**不 await 音乐任务**，让下一回合的 turn 真正超车；旧任务随后要自行判定「已被取代」并丢弃音乐。断言同时收紧为：逐回合增量 `ws_file_frames` 必须为 0、线上出现的 `source_sid` 只能有一个、且「没有任何回合交付音乐时线上必须没有任何 FILE 帧」。

## 5. 未验证 / 不标通过

- 只证 WS 侧「已发送/未发送」：不等于板端已播放或听得见；收尾句的「已确认」同样只到 WS。
- `intro-late` 的收尾句两跑都只到显示兜底（未确认上屏）；`race` 那跑确认了，属场景差异，未做「收尾句必达」的宣称。
- 异常路径（迟首/迟 EOS/永不返回/竞态/停止/字幕迟到）只跑 3s/4s 短参数；只有**正常路径**在生产默认 bound（12/20/8s）下整轮跑过（`ev-r12cand-defaultbounds-f16.txt`，`max_settle_ms=31252 ≤ 58s`）。
- 生产 37 秒等待的真实上游 RTT 仍缺证据；板端引导语与音乐的实际播放顺序仍未测。
- 生产件每次运行后复核仍为 `f05d7300…`（未改动、未重建、未重启）；候选与探针只存在于容器 `/tmp/codex-layer2`。
