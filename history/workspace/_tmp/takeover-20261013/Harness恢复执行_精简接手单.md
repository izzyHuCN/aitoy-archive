# 音乐修复精简接手：允许离线WIP，禁止未验部署

目标：修云音乐ready后可能无界等待TTS结束响应、以及引导字幕被提前清空的问题。只改离线候选；不得部署、重建、烧板、调用真实ASR/LLM/TTS/Jamendo，也不需要用户再次授权这些离线工作。

执行位置明确：音乐真provider装置在云服务器8.138.210.26现有xiaozhi-esp32-server容器内执行，所有docker cp/docker exec均通过SSH在该服务器上运行。本机只编辑候选、运行不依赖Docker的离线测试、上传/保存证据；本任务不需要启动Windows Docker Desktop，不在本机创建或运行voice容器，不切换手机/板的云地址。云端容器与Windows Docker Desktop是两套独立环境，不得混用。

云D2隔离数据库是另一项工作；若准备本地测试库需另列环境与用途，不能因本单附带一句“云D2门禁隔离继续”就先启动本地Docker并跳过当前音乐修复。若本地Docker已启动，先确认是否有其它线的活动容器/任务，勿强停影响别人；不要创建或启动无关服务。

当前主线会话出现主动提前结束：第120轮第1步无工具调用，finish=stop、turn=completed。不是本轮有工具被拒。请恢复实际工作；不因“一轮做不完整批”就零改动结束。允许未验证WIP，明确标注；WIP不算正式交付，更不允许部署。

## 先做一个可验证增量

1. 创建独立music-release-watchdog-candidate目录；从服务器只读保全现役模块为PREV，校验完整SHA如下，不能拿近期过滤候选冒充现役。
2. 实现该连接/该provider实例的首次引导字幕实际WS发送确认与FILE首帧观察，透明委托原方法，sid/gen归属明确、重复安装幂等、失效包装可撤销。先完成代码与两回合正常/迟首PCM定向验证。
3. 再据确认状态修清空映射时机，并实施音乐释放看门狗的有界收尾。每完成一个增量就保存代码/证据；不能再只输出设计或下轮清单。若阻塞，交具体命令、错误、依赖与已保存的工作。

不要求一轮把全部矩阵跑完，但需要持续执行直到这项完成。正式交付前补完整回归/diff/SHA，未通过的不标通过。

## 已证事实，无需重做定位

- 生产模块SHA f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0；仅此生产文件的基线。
- 近期过滤独立候选6c9f7b51302857b3cf579fe5d8ef509651a4f4516a9bd9b19074ab1f6131e6e1已冻结，68断言+8套件，不能覆盖或混为本批基线。
- 真provider是core.providers.tts.REDACTED.TTSProvider，继承huoshan_double_stream；AudioRateController文件名驼峰，位置已确认。
- 单条30秒FILE：真实编码500帧，真实rate节奏正常。两回合假协议正常组首FILE帧在+1.063174s，交付后约72ms，实际stop在+31.243927s。
- 延迟夹具将SessionFinished延迟2秒，首FILE帧推迟1.999663秒；FILE放before_stop缓存后等结束响应释放。
- 迟首PCM：映射+0.988870s清空、TTSResponse+1.502956s读映射为空，第二回合无加载字幕。仅证明字幕丢失，不证明语音音频消失。
- LAST处理进入不等于stop已下发；其后30秒可包含音乐正常发送，不把生产LAST→listen34秒直接叫板端卡顿。
- 生产37秒等待的具体上游响应时间仍缺证据；假夹具只证明实现机制，不证明实际RTT。

## 可直接复用文件

目录C:/AITOY/_tmp/takeover-20261013/_music-r11c/：
- _probe_layer2_two_turns.py（真实provider/队列/编码/rate/录制WS；假上游协议，日志初始化离线隔离；禁网不放开）
- evidence/round11-layer2-two-turns-run2.txt
- evidence/round11-layer2-delay-run.txt
辅助协议：_music-round10/tests/_prove_dup_fix.py。不能调用旧helper的install_recorders，它会把真实sendAudio改成计数桩。
完整约束：发给主Harness_看门狗设计补齐后直接写候选.md，按需要读，不把全部历史119轮复制进新输入。

## 收尾必须真成立

queued_for与FILE首帧实际发送分开；provider已持有FILE不能靠_supersede自动撤销，文件消费者未退出前不能强删；_supersede递增gen后收尾回复必须使用有效sid/gen。看门狗不能取消/await自身。

失败句若走同一坏provider也可能卡；cancel请求成功不等于取消完成。恢复失败时有限退出、实际stop，诚实记口播未送达；迟到旧PCM/EOS不能污染新回合。client_abort不是替代完整隔离方案。

用明确never-finish夹具测试，不用有限大延迟冒充永不返回。正常/迟PCM/迟EOS/永不返回/取消关闭/新回合竞态/故障后第三回合都须最终覆盖；语音不丢不重、音乐不重复、不压过仍在播的引导语。

音乐增益0.25，其它音量、ASR/阈值、绑定、caps、录音不动。App候选与fixture v3冻结，云D2门禁隔离继续。真实暂停/续播/完整播放仍未实现，本批有界失败不是那些能力的完成。
