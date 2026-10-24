# 真实入口恢复缺口：独立候选与复现证据

状态：独立候选，严格恢复及五项补充矩阵已执行通过，未部署。冻结 R12（8c9cd410）及生产 f05d7300 均未改；云端仅在专用 /tmp 装置运行假上游协议，真实 Opus/发送链，进程禁网，无真实 TTS/ASR/LLM/Jamendo 调用。

## 已执行

1. 原 R12 在真实入口对照中复现失败：`evidence/entry-race-strict.txt`，退出码 4；第 2/3 轮实际执行活件 handleAbortMessage。第 3 轮首 PCM 正常约 0.3 秒，但字幕映射空、intro 门拒绝 FILE；最终字幕 0、音乐 WS 帧 0。
2. 原 R12 的同装置正常两轮控制通过：`evidence/entry-normal-strict.txt`，退出码 0；最后一轮自己 sid 的字幕 1、音乐 WS 帧 500、first_sent_for 与 queued_for 一致，普通聊天控制到 executor。
3. 独立候选同入口 race 严格恢复通过：`evidence/entry-candidate-race-run2.txt`，退出码 0；第三轮自己字幕 1、FILE WS 500、首帧确认，旧轮没有 FILE 泄漏，第四轮普通聊天控制到 executor。
4. 原 148 项离线在独立候选复跑通过：`evidence/entry-candidate-offline.txt`，ENTRY_TEST_RC=0。
5. 7 组新增映射归属单测通过：`evidence/session-map-unit.txt`，MAP_TEST_RC=0。覆盖未确认 pending 保留并确认后清除、已确认/撤销/过期不复活、新 sid 超车不复活、包装卸载后不复活、已有 provider 过滤文本不覆盖；委托调用次数/返回值与卸载还原也检查。

## 已确认实现链

活件 hook：456525401cbd93b65b42c81137408b342f9bd15b4ceb2074e75117e96a42d807。
活件 base.py：8c9c6d9da3774d2f78d05e5d0e7c5081d750752466f36a593733911430bac00f。
活件 huoshan_double_stream.py：696179b8003b627956047be0c1066488be27b5f5098d1eb010bc039b7eba92c9。

已激活的上一轮被超车，下一轮 start_session 调 close；base.close 清整个 `_sentence_text_map`，于是此前登记的新轮字幕也被清空。新轮普通 PCM 正常返回，却读到空映射。真实自动 abort 清队列/发 stop 没有解除 provider 的 activate_session，所以入口补齐后仍红。

## 最小接线

`aitoy_music_route.ENTRY-CAND.py`：96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df。

- 观察包装在 FIRST 入队前安装，防止消费者抢先启动 session。
- 仅该音乐连接/provider 实例包装 start_session，先委托真实启动/close/重连，再复核当前 sid、包装归属、pending 未确认/未撤销/未过期；仅在真实 provider 映射缺失时，经过原 store_tts_text（保留 reply limit）恢复该 pending 文本。
- 不额外发 FIRST，不恢复已确认文字，不覆盖已存在的 provider 文本，不修改全局 provider 类/发送节奏，不放宽 8 秒不发音乐门；安装/卸载仍复用原实例透明包装机制。
- 独立保存 PREV-R12-FROZEN.py 与 session-map-only.diff；生成器 make_session_map_candidate.py 拒绝不同的冻结 SHA。

## 装置保真与红态留档

`make_entry_probe.py` 只从冻结探针生成独立副本。运行时读取活件 startToChat AST，校验 hook SHA，执行真实条件和路由顺序；灯控/local/news/weather/intent 采用明确无副作用适配器，音乐走候选的真实 route_music_command，abort 走活件函数。普通聊天只断言 executor 被调用，不调用真实 LLM。

第一版候选探针 `entry-candidate-race.txt` 红态保留：恢复字幕及首帧已经成立，但装置把本轮自动 abort 的 stop 误认为音乐尾 stop，提前采样仅 1 音乐帧。修正的是尾 stop 计数基线（排除入口 abort），未降低 FILE500 恢复断言；run2 完整真实 30 秒发完后严格通过。

## 后续门禁

- `run_entry_matrix.sh` 五项已完成，`evidence/entry-review-matrix.exit` 原始数值退出全部 0，MATRIX_RC=0：intro-late（FILE WS 0）、late-first（自己 FILE WS 500/字幕1/首帧确认）、fault-recovery（只第 2 轮吞结束响应，第 3 轮自己 FILE WS 500/字幕1/首帧确认）、stop-normal（实际音乐帧8后收尾）、stop-fault（实际音乐帧0，有界收尾）。原始 stdout、真实退出码末行均已下载到 evidence；异常仍为短测试参数。
- 最新独立候选仍需既有音乐全套回归、默认 bound 异常路径、已交付音乐正在发送时被新轮超车、旧协议回包迟到归属与连接关闭等用例。不能从本次 pending 修复推导这些均已通过。
- 正式合并/部署前须复审独立 diff、结果矩阵和回滚演练；compose 用已授权 6dfc590f 锚点，gain 0.25 与其它音量不变。
- 这些证据只到实际 WS 发送；未声称用户听到、板端显示成功或真实上游 RTT 已解决。

## 补充执行：旧八套与生产默认异常参数

`run_legacy_entry.py` 将原 `_music-r11c/_regress11` 的脚本/夹具复制到独立 `legacy-verify-copy`，只重新指定候选字节及 CAND_SHA、必要 HARNESS 路径，固定原已知随机夹具种子 20261014；原回归文件前后 SHA 清单一致。未改任何旧断言。

| 套件 | 结果 | 原始退出码 |
| --- | --- | --- |
| selftest_music | 265/265 | 0 |
| loading | 64/65（L5a 红） | 1 |
| gain | 110/110 | 0 |
| round4 | 72/72 | 0 |
| concurrent | 通过 | 0 |
| intent | 147/148（H6 红） | 1 |
| startToChat integration | 85/85 | 0 |
| AST logger | 6/6 | 0 |

汇总 `evidence/legacy-entry-results.json`，各套原始输出末行 LEGACY_EXIT。此处是 **6/8 通过**，不能改写成全绿。

- L5a：旧静态契约只允许 `_say` 一处调用 store_tts_text；新独立修复明确增加 `_start_session_preserve_pending` 受约束写点，旧断言确实不再成立。需要在复审后同步契约及补新行为测试，不得只把红断言删掉；当前七类新行为测试、字幕一次清除和真实恢复绿色证据可供审查。
- H6：旧文本扫描把 R12 既有日志参数表达式 `"%s/%s" % (...)` 当成 logger 模板占位。对冻结 8c 与新 96dd 的 t_source 原样对照，二者都 H6 红；该 `_bounded_release_teardown` 函数 AST 两侧完全相同。不是本次映射恢复新引入。AST 日志体检仍 6/6。需要按真实 logger 第一参数的格式语义修正扫描契约后再复跑，不能以解释代替通过。

### 单独更新契约副本的结果（原套件红态保留）

经 root 指示，在第二份独立 `legacy-verify-copy-v2` 更新两项静态契约；未改原 `_regress11`、第一验证副本、候选代码或原红日志。

| 套件 | 原套件结果 | 更新契约结果 |
| --- | --- | --- |
| loading | 64/65，退出1 | 66/66，退出0 |
| intent | 147/148，退出1 | 151/151，退出0 |
| 其余6套 | 原对应96dd日志均退出0 | 无契约变更，沿用对应96dd原日志 |

更新契约组合覆盖为 8/8；这是六项未改结果加两项实际复跑，不能称“原八套全部绿”。v2 原始日志分别 `legacy-v2-selftest_music_loading.py.txt`、`legacy-v2-selftest_music_intent.py.txt`，数值末行 LEGACY_V2_EXIT=0。

- L5a 保留完整允许写点约束：只能 `_say` 加 `_start_session_preserve_pending`；新增 L5a2 实际执行七类实例测试，要求已确认/撤销/过期/旧sid/卸载不写、现有 provider 文本不覆盖、未确认正确恢复且确认后清除，不是只删计数。
- H6 改为 AST 检查 logger 第一格式参数，增加真 printf 模板必须红、参数中已格式化字符串不误判、非logger调用不误判三条断言。线上 logger 行为完全未变。`compare_h6_frozen.py` 可重复产出8c与96dd同红原始对照，输出留在 `evidence/h6-inherited-check.txt`。
- 测试变更独立保存在 `legacy-contract-v2.diff`，原 Harness 合并时应一并复审，重新对最终 SHA 跑对应套件。

**生产默认参数真实异常一轮已完成**：没有设置任何 bound 环境变量，`--mode never-finish --rounds 3 --fail-round 2 --entry-auto-abort --require-recovery`，`evidence/entry-candidate-default-fault-recovery.txt`，ENTRY_PROBE_RC=0。第 2 轮真吞结束响应，0 个 FILE WS 帧，21.715 秒有限收尾；第 3 轮严格恢复，自己字幕1、FILE WS500、first_sent_for=queued_for，31.368 秒整轮（含正常30秒发送）。未将短参数结果冒充默认值。

现有 race 开关的前提仍是“probe 未完成时超车”，其断言要求被取代旧轮0帧、race_gap<2.0。不能把 gap 改到音乐发送期后继续沿用该 PASS 口径。真正首 FILE WS 事件触发新轮、旧 PCM/SessionFinished 迟到输入目前没有保真的现有组合开关，需要独立扩展装置再验证；本批未伪称覆盖。

## 给原 Harness 的合并单

1. 保留冻结 8c/R12 与独立近期过滤 6c 两件，先对 `session-map-only.diff`（8c→96dd）复审。只合并当前 provider 实例的 session-start pending 恢复及 FIRST 前包装安装；不改全局 provider、gain、字幕门、路由白名单或近期过滤。
2. 审查并同步 L5a 的新写入契约及 H6 的 AST/首格式参数判据；保留当前红日志，重新对最终合并 SHA 执行八套，不搬用其他 SHA 的全绿结论。
3. 复核 `ENTRY-CAND-HANDOFF.md` 的红绿对照与恢复严格断言；同时补已交付音乐发送中超车、迟旧回包/连接关闭门禁，未验项仍列出。
4. 先形成最终 SHA/diff/退出码/回滚失败注入证据后才提部署；当前不放行部署，生产 f05d7300 不动，compose 只接受已授权 6dfc590f 锚点变化。

## 可执行复核命令

本机：`py -3 make_entry_probe.py`、`py -3 make_session_map_candidate.py`、`py -3 test_entry_candidate_offline.py`、`py -3 test_session_map.py`。

云容器（前置：用 scp/docker cp 仅上传独立候选与探针到 `/tmp/codex-r12-entry-review`）：

```bash
sudo -n docker exec -e AITOY_MUSIC_SETTLE_BOUND=3 -e AITOY_MUSIC_CANCEL_BOUND=3 -e AITOY_MUSIC_STOP_BOUND=3 -e AITOY_MUSIC_ANNOUNCE_BOUND=4 xiaozhi-esp32-server python3 -u /tmp/codex-r12-entry-review/probe_entry_recovery.py --helper /tmp/codex-layer2/_prove_dup_fix.py --music /tmp/codex-r12-entry-review/aitoy_music_route.ENTRY-CAND.py --expect-sha 96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df --mode race --rounds 3 --race-gap 0.5 --entry-auto-abort --require-recovery
# 五项补充矩阵：bash /tmp/_mv11/run_entry_matrix.sh
```

当前独立探针 SHA：3fb6d019441bf9294f79e3310125339c2ac08ccfd26c594e5c054e98fbdfb4fe；独立最小 diff SHA：f2bba16eb98deed1e4f9612722ad22d31efeb80bff14f0c0538cd59a15b3e72d。
