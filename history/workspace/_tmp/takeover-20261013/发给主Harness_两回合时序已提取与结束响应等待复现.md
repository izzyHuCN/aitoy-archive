# 两回合已取到实测：不重跑基线，下一步测结束响应等待

Codex直接解析已保全run2的3230条TRACE：

| 第二回合事件 | 单调时刻 | 相对ROUND_BEGIN2 |
| --- | --- | --- |
| ROUND_BEGIN2 | 334739.064300670 | 0 |
| FILE开始消费/转换 | 334740.055118634 | 0.990818s |
| MUSIC_TASK_DONE（交付任务完成） | 334740.055304660 | 0.991004s |
| FILE转换完成 | 334740.125272314 | 1.060972s |
| 第一个FILE编码输出WS下发 | 334740.127474622 | 1.063174s |
| LAST处理进入 | 334740.151767860 | 1.087467s |
| DRAIN_BEGIN | 334740.151784381 | 1.087484s |
| 第500个FILE输出WS下发 | 334769.887933026 | 30.823632s |
| DRAIN_END | 334770.308021869 | 31.243721s |
| stop JSON实际下发 | 334770.308227645 | 31.243927s |

第一回合0.825525秒收尾。输出有SUMMARY、LAYER2_TWO_TURNS_DONE与双线程清理；原数字退出码未留存，如实记缺失，不为这一字段重跑基线。下次执行保存退出码即可。

订正：DRAIN_BEGIN不是FILE首帧，1.0875秒不能写成“provider队列→首帧”。本次开始消费到首帧约72.356ms；FILE交付任务完成到首帧约72.170ms。

关键：LAST处理进入与stop实际下发相差30.156秒，期间FILE正常发送。因此生产LAST日志→listen的34秒不能直接叫设备缓冲卡顿，更不能把LAST日志当stop已下发。实际长等待优先继续核对ready→FILE释放/首下发部分，而非将正常30秒音乐算延迟。

在该受控假协议下没有复现上一回合失败必然导致固定长锁；不据此排除生产上游响应慢、EOS迟到、异常等差异。

现有具体provider源码可见FILE编码结果先放before_stop_play_files，EVENT_SessionFinished触发_process_before_stop_play_files才入音频队列。以容器活件只读核对该路径（已有方法身份，不需新开一轮发现）。下一步用延迟假上游响应验证这一等待和晚到intro字幕，不动生产。

Codex已给同一探针增加两个独立夹具参数（默认保留0.30/0，原控制条件不变）：
- --tts-delay：第二回合假TTS首PCM回包延迟。
- --finish-delay：第二回合假SessionFinished回包延迟。
- UPSTREAM_RESPONSE现在记录协议事件与sid。

新脚本语法通过，未在容器执行。上传更新后只跑一个延迟场景即可：

```bash
docker exec xiaozhi-esp32-server python3 -u /tmp/codex-layer2/_probe_layer2_two_turns.py --helper /tmp/codex-layer2/_prove_dup_fix.py --tts-delay 1.5 --finish-delay 2
```

保留真实30秒音频/发送节奏；两秒夹具延迟只测因果，不拟造生产37秒。记录并对比：FILE ready、FILE编码结束、FinishSession请求、SessionFinished响应、before_stop释放、FILE首WS帧；以及clear映射时刻、晚PCM到达、是否缺sentence_start。

该实验若证明FILE被结束响应挡住/晚PCM字幕被提前清空，交最小修复设计与候选：限定音乐路径，有限等待并正确取消/收尾，避免未完成引导语与音乐重叠，不改全局TTS/ASR/阈值/音量。不要将假响应证明写成生产上游已实测慢；生产对应事件证据不足继续注明。近期过滤候选继续冻结。
