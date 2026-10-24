# 发送装置：文件定位订正，直接执行两层取证

Codex已核对现有只读源码快照：
`_music-round9/server_src/core/handle/sendAudioHandle.py:12`
明确导入 `from core.utils.audioRateController import AudioRateController`。

因此先撤回“不是独立模块，大概率在sendAudioHandle内部”的推断。文件名是audioRateController.py，驼峰有大写R/C。Linux上大小写敏感，查audio_rate_controller.py或find '*rate*'不会匹配它。以当前容器sendAudioHandle的实际import为准，只读确认模块的__file__，无需全盘猜路径。

下一轮实际执行，不再只交方案：

1. 发送层基准：真Opus/AudioRateController/sendAudioHandle + 录制WebSocket，不连接真实设备。单独测30秒FILE，取得首尾下发、队列等待、LAST与stop真正发送时间。现役代码需要的conn接口以实际属性访问为准，原报告仅四个字段不足以保证跑通。
2. 原故障两回合：必须加入真实provider的TEXT/FILE队列消费者、FIRST启动session、TEXT处理、LAST结束session及音乐模块簿记。仅直接调用base.py/sendAudioMessage不能复现上游provider等待。替换上游TTS网络为受控假协议响应/合成PCM，保留provider实际处理代码和真实调度。先all_recent失败，随后成功FILE，分别记录sid/代次。

第一层成功先交原始时序；第二层缺依赖或异常交完整必要堆栈与已走到的阶段，不把直接发送基准当两回合完成，也不再次停在可行性设计。

重复判定不能只比较Opus字节：静音等不同时间位置可有相同包内容，不代表重复。为逻辑源帧附观测编号（不改线上协议），记录源位置→编码→入队→WS实际发送映射；重复是同一逻辑源帧被再次发送，哈希仅辅助。包数预期500需由实际编码/尾帧核对。

真provider快照可见tts_text_priority_thread的FIRST/start_session、TEXT/text_to_speak、FILE/_process_audio_file_stream、LAST/finish_session均有串行处理路径。它是待验证路径，不是已确认根因。装置必须覆盖该队列，并逐等待点计时。

“零写入”限定为零生产文件/配置/数据修改；编码或ffmpeg必要临时产物放独立探针临时目录，收尾清理，不写生产台账/音乐目录，不覆写现存WAV。零外网、零真实TTS/ASR/LLM调用，不占真实板和COM10。

近期过滤候选保持6c9f7b51冻结；生产不部署不重建。音量0.25及其它既定边界保持。

App已冻结候选与fixture v3，等待云侧完整构建、双用户HTTP门禁、唯一绑定纪元或明确拒绝读取。门禁通过不自动代表生产接口已上线；给App线明确验证目标与接口可用证据，区分隔离环境联调和生产上线。
