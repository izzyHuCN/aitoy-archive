# R12 候选 · 增量②前半：交付前「引导字幕已上屏」有界门 + 字幕归属按当前 sid

日期：2026-10-14（Asia/Shanghai） 状态：**离线 WIP 已落盘 + 真 provider 定向验证已跑到（部分结论待最终 SHA 复跑）**

> **状态更新（2026-10-15，Asia/Shanghai）**：本文档是**增量②前半**（交付前引导字幕门 + 字幕归属按当前 sid；候选 `4c3c60f7…`、门构建 `df81cdce…`、T16、离线 90 检查）当时的快照，其 SHA/断言数**已被增量③取代**。
> 
> 变化要点：引导门由两态（确认/超时照常交付）升级为三态，新增 `"late"` —— 8s 内未确认即**一个音乐帧都不发**，卸载 wav、记账 `intro_failed_for`、按 `cause="intro"` 有界收尾并说 `INTRO_LATE_ZH`；同时有界收尾带上了回合归属（被新回合取代就只记账、不说收尾话）。定稿以 `HANDOFF-R12-CAND.md` 与 `evidence/r12-cand-intro-withhold.md` 为准：候选 `8c9cd4102bb1e978078ed758c0edc77d3545436933add67ce2a04815f147071e`（190714 B）、离线 T19–T21 后共 `CHECKS=148 FAILURES=0 RESULT=PASS`、f16 九场景全绿（含 `intro-late` 零帧）。

## 1. 本增量改了什么（都在候选件里，生产件未动）

- 新增 `ENV_INTRO_BOUND = "AITOY_MUSIC_INTRO_BOUND"` / `DEFAULT_INTRO_BOUND = 8.0` / `HARD_INTRO_BOUND = 60.0`。
- 新增 `async def _await_intro_subtitle(conn, watch, sid) -> bool`：有界等「本 sid 的 sentence_start 实际 WS 发送成功」。
  没有 pending → False；已确认 → True（不等）；超时 → warning + False。**任何分支都不会自己清映射。**
- `_play_after_intro` 交付块：`watch = _watch_for(conn, tts)` 提到 `_put(FILE)` **之前**；门返回后**复核**
  `_current(...) and _turn_token(state) == stop_token`，被取代则 `_safe_unlink(wav)` + `files.discard` + return（一个字节不发）；
  然后 `watch.begin_release(sid, wav)` 再 `_put(_dto_file(...))`（消除解码线程抢在 `_music_path` 设置前取帧的窗口）。
- `_note_subtitle` 归属改为：先按 `conn.sentence_id` 匹配**本 sid 最新的未确认 pending**；只有本 sid 完全没有 pending 才退回
  「最老的未确认 pending」。否则上一回合遗留的 pending 会抢走本回合的确认，门会白等 8 秒。

## 2. 离线单元证据（本机 Python 3.12.10）

- 命令：`python tests/test_release_watch_offline.py`（cwd = 候选目录）
- 结果：`CHECKS=90 FAILURES=0 RESULT=PASS`，exit 0 —— 原始输出 evidence/r12-cand-offline-suite-run4.txt
- 新增 T16 `intro gate bounded`：无 pending 不等待 / 已确认立刻 True / 未确认按 bound（0.2s）有界返回 False 且**不清映射**
  / 等待期间本 sid 的 sentence_start 到达即判 True / **它 sid 的陈旧 pending 不会被误确认**。

## 3. 真 provider 定向验证（云主机 8.138.210.26 → 容器 xiaozhi-esp32-server，假上游、全程禁网）

夹具：`/tmp/codex-layer2/_probe_layer2_cand_two_turns.py`（`--mode normal|late-first|never-finish`）+ helper `_prove_dup_fix.py`。
两回合夹具里只有第 2 回合真的交付音乐（500 个 FILE 帧）。

### 3.1 门之前（证据见 evidence/r12-cand-latefirst-gate-run.txt 之前的 b12 记录）

late-first（`--tts-delay 2.0`）第 2 回合：首个 FILE 帧 +1.07s 已下发，TTSResponse 到 +2.0s 才到 =>
带文本的 FIRST 排在 500 个音乐帧之后 => **整回合没有 sentence_start 上 WS**（全文件 7 条 WS_JSON）。

### 3.2 门之后（候选 SHA 4c3c60f7… 的**前一个**门构建 df81cdce…，PROBE_EXIT=0 无断言失败）

- normal：`file_source_frames=500, unmapped_frames=0, map_reads_present=3, map_reads_absent=0`；
  watch `first_frame_sent=true, released_frames=500, subtitles=1, subtitle_duplicates=0, subtitle_orphans=0, pending_confirmed=1`；
  日志 `release gate: intro_confirmed=True`。
- late-first：**WS_JSON 从 7 条变 8 条**，第 2 回合 sentence_start 真的上屏；关键时间线（同一文件内）：
  - 337707.353953 `WS_JSON` `{"type":"tts","state":"sentence_start",...,"text":"正在给你找轻快的音乐…"}`
  - 337707.353976 `clear_tts_text`（**在发送成功之后**才清映射）
  - 337707.354101 日志 `intro subtitle confirmed before delivery sid=f1d4e986… waited=1.019s`
  - 337707.356750 首个 FILE 帧编码（**晚于字幕 2.8ms**）
  => 引导字幕先上屏、音乐帧后到，顺序问题被门修掉；`map_reads_absent=0` 说明映射没被提前清空。

## 4. 尚未验证 / 边界（不标通过）

- 3.2 的证据来自**门构建 df81cdce**；最终件 4c3c60f7 只多了「按当前 sid 归属」这一处改动（有 T16 覆盖），
  仍需用最终 SHA 复跑 normal / late-first / never-finish 才算数。
- 引导语在音乐**之前**上屏只保证顺序；设备端实际播放顺序仍取决于板端，未测。
- provider 自身对「旧回合 TTSResponse 迟到 + 新回合已开始」没有 sid 校验（huoshan_double_stream.py:521-536），
  这条上游行为不在本增量范围；看门狗只做本模块侧的隔离（取消 + sid 换代 + 到期撤销 pending）。
