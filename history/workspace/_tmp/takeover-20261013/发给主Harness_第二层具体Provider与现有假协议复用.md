# 第二层直接执行：具体provider不可换成基类

阶段D只是base的方法图，不是两回合本体运行。无需继续扩方法清单。

现役配置此前已确认为TTS_HuoshanApiKey；第二层对象必须是容器活件的core.providers.tts.REDACTED.TTSProvider，并保留其继承的huoshan_double_stream具体实现。某些方法继承base正常，但不能只实例化或模拟TTSProviderBase来替代整个现役对象。

执行头部只打印对象类名/MRO、关键方法实际绑定模块与源文件（tts_text_priority_thread/start_session/finish_session/_start_monitor_tts_response），不打印配置或凭据。以实际绑定函数确认覆盖的是火山session/响应/文本队列路径。

已有可复用装配，不需从零猜协议：
`_tmp/takeover-20261013/_music-round10/tests/_prove_dup_fix.py`
- build_provider使用apikey.TTSProvider。
- FakeTTSWS、audio_frame、finished_frame与parser_response自检，已用于零网络真provider复现。
- run路径含open_audio_channels、假协议WS、真实响应监听，供两回合装置复用。

重要：旧脚本install_recorders把sah.sendAudio替换成counting_sendAudio，直接return，不保留实际发送节奏。只能复用假上游协议/装配，不能照搬该发送桩来做本次延迟证据。本次必须保留阶段B已经跑通的真sendAudio、真AudioRateController与录制型设备WS。所有方法插桩记录后调用原函数，不把生产等待或队列消费者换掉。

同一对象同一连接顺序跑：第一all_recent失败完整收尾；第二立即点歌成功FILE。保留真音乐模块的回复限流安装、store/clear映射操作、队列消费与实际发送。新增源帧观测编号判重复；原始事件按sid/代次分类。先交一次实际运行结果（成功或完整失败堆栈），不再仅交计划。

假上游协议能证明本机状态机在该响应条件下的行为，不能证明生产上游RTT，不能证明真机出声。现役模块、冻结候选、生产配置、0.25音乐增益及其它音量均不动，不占真实板、不新增外网API调用。
