# R12 候选交付说明（定稿版，未部署）

目录：C:/AITOY/_tmp/takeover-20261013/music-release-watchdog-candidate

状态：**候选与探针均已定稿并全绿；生产件未改动、未重建、未重启。** 生产音乐路由（宿主 `/opt/xiaozhi/patches/aitoy_music_route.py`，经 compose 第 98 行 `:ro` 单文件挂载到容器 `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py`）两侧复核均为 `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0`（134595 B，mtime 2026-10-14 18:21:33）；2026-10-15 收口时再次复核未变。

## 1. 文件与校验和（定稿）

| 角色 | 路径 | SHA256 | 大小 |
| --- | --- | --- | --- |
| 候选 | `code/aitoy_music_route.R12-CAND.py` | `8c9cd4102bb1e978078ed758c0edc77d3545436933add67ce2a04815f147071e` | 190714 |
| 现役基线（只读保全） | `prev/aitoy_music_route.PREV-R11.py` | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0` | 134595 |
| 离线套件（T1–T21） | `tests/test_release_watch_offline.py` | — | `CHECKS=148 FAILURES=0 RESULT=PASS`（`evidence/r12-cand-offline-suite-run7.txt`） |
| 真 provider 探针 | `tests/_probe_layer2_cand_two_turns.py`（由 `tests/_make_cand_probe.py` 生成，生成器已内建 `py_compile` 自检，改探针必须改生成器再重跑） | `2bfa5625f59a10b6e018a2f1bc602f805edaf35952cce480114acc8a4c87d5f7` | 58342 |
| PREV→候选 diff | `evidence/r12-cand-prev-to-cand.diff`（`tests/_make_diff.py` 现场重生成一致） | `b6d3286f2b98d30236ff7cabd9a03575fbed38e9983067f3c009954de975bb83` | 61953（1208 行 / +1115 / −5） |

## 2. 候选解决了什么

1. **无界等待**：交付后由该连接/该 provider 实例的观察层确认 FILE 首帧真实上 WS；有界超时 → 有界 cancel 请求 + 隔离旧 sid 的 provider 文件缓存与队列 + 真实设备 stop + 忠实记账（`release_failed_for`/`settle_failed_for`/`intro_failed_for`）+ 有界失败提示（新收尾 sid；未确认时退化为显示兜底并如实记录未送达）。
2. **引导字幕提前清空**：清空动作从交付瞬间推迟到「该 sid 的 sentence_start 实际 WS 发送成功之后」；交付前有界等待引导字幕上屏，避免音乐帧压过尚未播出的引导语。
3. **引导字幕迟到 → 不发音乐**：8s 内未确认即**一个音乐帧都不排**（`music withheld …`），卸载 wav、记账 `intro_failed_for`、走 `cause="intro"` 的有界收尾并说「开场那句话还没送到设备上，这次先不放音乐了，待会儿再点一次吧。」。
4. **有界收尾的回合归属**：cancel 等待后与 stop 等待后两次复核本回合是否已被新回合取代；被取代就只记账、不 purge/不 stop/不说收尾话（`turn superseded …`），收尾句在改 `conn.sentence_id` 前再复核收尾 sid，防止吞掉正常显示兜底。
5. **非交付收尾**（失败句/停止句）：同样挂有界收尾守卫——坏上游吞掉 SessionFinished 时不再无界等待；停止路径先强清播放通道（rate controller `stop_sending` + reset）再真 stop。

增量说明文档：`evidence/r12-cand-release-teardown.md`（增量①，其 SHA/断言数为历史值，已被①②③取代）、`evidence/r12-cand-intro-gate.md`（增量②）、**`evidence/r12-cand-intro-withhold.md`（增量③ = 最终定稿全文）**。

## 3. 已验证（f16 矩阵，九场景，真机 + 数值退出码）

跑法：宿主 `bash /tmp/_mv11/run_matrix_f16.sh`（`tasks/run_matrix_f16.sh`）。异常路径用**短测试参数**（`AITOY_MUSIC_SETTLE_BOUND=3`、`AITOY_MUSIC_CANCEL_BOUND=3`、`AITOY_MUSIC_STOP_BOUND=3`、`AITOY_MUSIC_ANNOUNCE_BOUND=4`）；`defaultbounds` 一行**不设任何 bound 环境变量**（生产默认 12/20/8s）。

| 场景 | 命令要点 | 退出码 | 结果文件（本地 evidence/） | 音乐帧 | 最长回合 |
| --- | --- | --- | --- | --- | --- |
| 新回合竞态（音乐仍在飞行时交叉） | `--mode race --rounds 3 --race-gap 0.5` | 0 | `ev-r12cand-race-f16.txt` | **0** | 11946ms（bound_sum 41s） |
| 真永不返回结束响应 | `--mode never-finish --rounds 3` | 0 | `ev-r12cand-neverfinish-f16.txt` | 500 | 21719ms / 41s |
| 停止（正常通道） | `--mode stop --rounds 2 --stop-round 2 --stop-gap 0.35` | 0 | `ev-r12cand-stop-b1-f16.txt` | 500 | 2245ms / 41s |
| 停止（坏通道） | 同上 + `--fail-round 2` | 0 | `ev-r12cand-stop-b2-f16.txt` | 500 | 5074ms / 41s |
| 迟首 PCM | `--mode late-first --rounds 2 --tts-delay 2.0` | 0 | `ev-r12cand-latefirst-f16.txt` | 500 | 32263ms / 41s |
| 迟结束响应 | `--mode normal --rounds 2 --finish-delay 2.0` | 0 | `ev-r12cand-lateeos-f16.txt` | 500 | 33265ms / 41s |
| 正常两回合（短参数） | `--mode normal --rounds 2` | 0 | `ev-r12cand-normal-f16.txt` | 500 | 31263ms / 41s |
| 正常两回合（**生产默认 bound**） | `--mode normal --rounds 2`（无 env 覆盖） | 0 | `ev-r12cand-defaultbounds-f16.txt` | 500 | 31252ms / **58s** |
| 引导字幕迟到（不发音乐） | `--mode intro-late --rounds 2 --tts-delay 10` | 0 | `ev-r12cand-introlate-f16.txt`（另有 p6 复跑 `ev-r12cand-introlate-p6.txt`） | **0** | 13423ms / 41s |

九份证据都含 `LAYER2_CAND_DONE`、`AssertionError` 命中 0；每个回合都记 `settle_ms` 且 ≤ `(bound_sum + 6.0)s`。关键行摘录与「只到显示兜底」的边界见 `evidence/r12-cand-intro-withhold.md` §3。

## 4. 跑法

```bash
# 离线（本机）
py -3 tests/test_release_watch_offline.py     # 期望 CHECKS=148 FAILURES=0 RESULT=PASS, exit 0
py -3 tests/_make_cand_probe.py               # 重新生成探针（内部 py_compile 校验）
py -3 tests/_make_diff.py                     # 重生成 PREV→候选 diff（打印 DIFF_LINES / DIFF_SHA）

# 真机（SSH 到 8.138.210.26；只写容器临时目录，不碰生产件）
scp tests/_probe_layer2_cand_two_turns.py ecs-user@8.138.210.26:/tmp/_mv11/
scp code/aitoy_music_route.R12-CAND.py     ecs-user@8.138.210.26:/tmp/_mv11/
ssh ecs-user@8.138.210.26 'docker cp /tmp/_mv11/_probe_layer2_cand_two_turns.py xiaozhi-esp32-server:/tmp/codex-layer2/'
ssh ecs-user@8.138.210.26 'docker cp /tmp/_mv11/aitoy_music_route.R12-CAND.py xiaozhi-esp32-server:/tmp/codex-layer2/'
ssh ecs-user@8.138.210.26 'nohup bash /tmp/_mv11/run_matrix_f16.sh > /tmp/_mv11/matrix-f16.log 2>&1 &'
```

探针单例：`bash /tmp/_mv11/run_race_f16.sh`（`tasks/run_race_f16.sh`）。`docker exec` 里路径固定为 `/tmp/codex-layer2/_probe_layer2_cand_two_turns.py`、helper `/tmp/codex-layer2/_prove_dup_fix.py`、候选 `/tmp/codex-layer2/aitoy_music_route.R12-CAND.py`；探针带 `--expect-sha 8c9cd410…`，会拒绝生产件。

## 5. 未验证（不标通过）

- 只证 WS 侧「已发送/未发送」，不等于板端已播放或听得见；收尾句的「已确认」同样只到 WS。
- `intro-late` 两跑的收尾句都只到显示兜底（`announcement NOT confirmed as spoken (display fallback=True)`）；`race` 那跑收尾句已确认——属场景差异，不作「收尾句必达」的宣称。
- 异常路径只跑 3s/4s 短参数；只有**正常路径**在生产默认 bound 下整轮跑过。
- 生产 37 秒等待的真实上游 RTT 仍缺证据；板端引导语与音乐的实际播放顺序未测。
- 候选与探针只存在于容器 `/tmp/codex-layer2` 与宿主 `/tmp/_mv11`；**未部署**。
