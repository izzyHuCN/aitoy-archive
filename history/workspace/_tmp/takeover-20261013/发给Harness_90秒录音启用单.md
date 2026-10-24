# 90秒现场诊断启用单（关闭态部署已通过）

关闭态已核对：辅助模块4d41994a…、hook e9fb72ea…宿主==容器，hook真实绑定，disabled status零session/零文件，四容器healthy，原有caps/302/绑定未变。允许本单范围的**一次限时启用**；不部署本地工具、音乐或新闻，不改agent/ASR参数。

## 启用与自检

1. 确认近几分钟63:d4无活动真实对话。用户先不要说话。备份当前关闭态compose（私密、完整SHA，终端不打印全文），核验两个文件仍为已审v3完整SHA；不一致先报告。
2. compose仅追加以下白名单env，保留所有原值/挂载；UNTIL现场生成“启用操作时刻+10分钟”的带+08:00绝对时间，不照抄文档旧22:30值。运行一次config校验后仅force-recreate voice。
   - AITOY_AUDIO_CAPTURE_UNTIL=<现场生成绝对北京时间>
   - AITOY_AUDIO_CAPTURE_MAX_SECONDS=90
   - AITOY_AUDIO_CAPTURE_MAX_BYTES=5242880
   - AITOY_AUDIO_CAPTURE_MAX_SESSIONS=2
   - AITOY_AUDIO_CAPTURE_MAC=d0:cf:13:31:63:d4
   - AITOY_AUDIO_CAPTURE_LOG=1
3. 等健康，核对宿主/容器SHA、实际env、hook绑定与healthz/合法OTA探针。已知模块配置在进程启动读取，必须重建；只改compose文件不算生效。
4. **启用状态绝不往真实采集观察点注入合成目标PCM做验证**：会创建假录音、占掉90秒或session预算。可独立进程只import/status，不调用observe；明确它仅验证导入/配置，不能冒充PID1实时统计。
5. 只读复核绑定rabbit_r26_zh、无近期拦截，caps与账本余量满足少量真实对话。此轮为90秒诊断、不是长压测，保持当前caps/302，不清账本、不扩限。正常ASR/LLM/TTS会产生原有少量消耗，取证录音与离线分析不新发付费识别。若额度不足，先报告并停，不自动改档。
6. 回报“启用已就绪”与绝对UNTIL时刻、健康、参数与录音目录现状。用户随后回Codex；Codex开启串口并给开始口令。采集90秒从**真实目标首个音频观察**开始，而非本单发送时开始；绝对UNTIL仍为兜底。只等这一轮，不反复重建重开窗口。

## 用户操作（Codex开串口后再提示，不提前测）

保持这块板和麦克风在玩偶外、拾音孔无遮挡、摆放固定；不要边测边转方向。正常音量，不喊。

1. 半米：只叫“圣诞兔子”，等问候播完；说一次完整“**请给我讲一个圣诞故事**”。
2. 等玩偶讲完，退到一米：说同一句完整“**请给我讲一个圣诞故事**”。
3. 等它讲完（若无应答等约8秒），仍一米：再说一次同句。

本轮最多三次请求；不在它讲话时插话、不连续连喊，避免当前auto模式讲话时关闭上行混淆证据。若接近90秒，宁可只保留前两次完整样本，不延长、不自动补测。

## 收尾与回传

1. worker应因global墙钟90秒或绝对UNTIL/预算自动停止（可有1秒VAD收尾宽限），检查关闭PCM/WAV生成。无新音频也必须自动收尾，不靠manual finalize补证。
2. 回传该MAC现场 .wav/.pcm/.meta.json/.timeline.jsonl 原件与完整SHA到 `_tmp/takeover-20261013/live-audio-round1/`；文件权限保持，目录忽略git，私密语音不上传仓库。文件不改名覆写合成样本；明确真实采集session与起止时刻。
3. 同时导出对应session原始日志（ASR final/已有partial、listen状态、输出、错误、关闭code/reason）。不输出密钥/完整人物prompt。按seq join给PCM/VAD三层对表；seen/queued/written/drop/writefailed/VAD漏事件统计完整，任何缺失只归为取证缺失，不能冒充主链丢帧。
4. 可离线听样本并分析时长/RMS/peak/分段音量/削顶比例，不再次调用付费ASR。不要拿整段RMS当SNR，不把云端收到的音频称为板端ADC原始录音。最终原话由用户回报对照。
5. 录音结束后先保全音频与日志，再移除本单env、仅重建voice回关闭态，确认enabled=false/healthz/OTA/四容器与参数无漂移。辅助模块留在已审关闭态，无需回退整个取证补丁。不得在仍活跃真实对话中重建；先等待该轮结束/连接空闲。

启用或自检失败：恢复本单前关闭态compose，仅重建voice，保留失败证据回报；不动数据卷、不改角色、不占板重烧。
