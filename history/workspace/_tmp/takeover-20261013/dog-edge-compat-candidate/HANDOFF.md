# 小星专属 Edge 兼容修复候选（2026-10-15，未部署）

本候选解决已实际复现的声音阻塞。旧独立 dog_r1_edge 走共享 edge-tts 7.2.6，上游 WebSocket 握手返回 HTTP403；候选仅机器狗改用隔离的官方 edge-tts 7.3.1，中英各一句实际合成成功。没有切换音色、调用付费TTS、升级共享依赖或重启服务。

## 原因与证据

- 原中文/英文两句均失败；新增最小诊断保存 WSServerHandshakeError/status403，进程rc1。完整URL不留存、不输出。
- 上游HTTP Date与云端UTC中点差 -0.676s，RTT0.308s；没有明显系统时钟偏差证据。
- 官方7.3.1相对7.2.6：Sec-MS-GEC-Version由1改2，DRM生成算法有实质更新；7.3.1另修locale相关Date解析。三个完整源码diff在本目录。两版本wheel均从官方PyPI获取并验证其JSON声明SHA。
- 候选用新的包名 core.providers.tts.dog_edge_vendor731 以相对导入加载；共享 edge_tts 包始终7.2.6。不向sys.modules替换共享包，不monkeypatch共享类。
- 原R1设置不变：中文YunxiaNeural/+6%/+0Hz，英文AnaNeural/+8%/-20Hz；volume100、recipes=[]、只loudnorm -18。

官方源：https://pypi.org/project/edge-tts/7.3.1/ 、https://github.com/rany2/edge-tts/releases/tag/7.3.1

wheel SHA256：
- 7.2.6：5e46b41bbc44f71eff6b7121a88194586835adaedbd07bfe02600673235162b0
- 7.3.1：2a3c79d6235a7a736d681233823ce5492e829b43eb47beae49aa181237a8f9a4

## 交付物

- dog_r1_edge731.py：建议正式启用的新唯一type，内容SHA256 46c414022869acbf7f19ac8df9eb80047c15c35c49a9c65812c0f545f43c9e14。
- dog_r1_edge.py：本次/tmp探针所载相同字节版本，仅供差异审阅；不要覆盖现役同名模块。
- dog_edge_vendor731/：官方wheel原样提取的私有包，含上游版本与许可证 UPSTREAM-LICENSE.txt，不需要pip升级。
- test_dog_edge_compat.py：6项无网络测试，真实合成另有云端证据。
- dog_r1_edge.diff：原旧dog模块到候选的差异；部署应使用新唯一文件名。

实测中文：30,764B、3.816s、24kHz单声道MP3、耗时1393ms，SHA64abfa8b482b11c3c26bca9ad97945363c5da9e4113323ee8af5cb7c9d2843a6。
实测英文：36,140B、4.488s、24kHz单声道MP3、耗时1336ms，SHAa13d3f1e6fe6e0b24515aa97eec49129571d63770692256718efeceee7a373af。
候选云探针退出0；现役provider/共享edge/音乐/容器启动时间未变。
证据及试听：C:\Users\26922\AIToyEvidence\dog_focus_20261015\cloud_voice\，包括candidate-probe.txt、clock-check.txt、production-unchanged.txt、offline-test.txt、xiaoxing-zh.mp3、xiaoxing-en.mp3。不把WS/文件合成当成真机麦克风/出声通过。

## 可审落地方案（未实施）

1. 备份仅两个小星TTS模型config_json及当前目标type，不备份输出完整DB配置给报告；核对两agent/绑定/提示词/其它模型不改。
2. 将新唯一模块 dog_r1_edge731.py 与 dog_edge_vendor731/ 专属目录安装在宿主patches的独立路径，校验SHA；将同一新文件/目录复制到现役voice容器对应 core/providers/tts/，不覆盖旧文件、不重启。
3. 原厂factory实码 core/utils/tts.py:create_instance 按class_name查文件并以模块名缓存sys.modules。采用新type dog_r1_edge731 避免旧 dog_r1_edge 模块缓存；第一次新实例会新import。禁止reload共享edge_tts或删全局sys.modules。
4. 只将 TTS_DogR1Edge_zh/en 的 config_json.type 改为dog_r1_edge731，声线、rate/pitch/volume、agent/绑定全保留。需先核验配置缓存刷新机制；只能对这两个模型/目标连接的已知缓存定向刷新，不允许FLUSHALL。新连接取到新type才算启用；旧连接继续用其旧实例，不假称热切。
5. 为未来recreate持久化，在compose只追加这两个专属只读挂载（新模块、新vendor目录），以现役compose锚点重新核对差异；不在本轮执行recreate。注意：当前运行容器dog_r1_edge的Mount实查为空，旧dog文件虽在容器内但来自docker cp；既有compose里旧dog挂载只是未来recreate生效，不能说当前已挂载。
6. 回滚只恢复两模型的旧type并定向刷新相应缓存，新连接回旧实现；新专属文件可暂留但不再被引用。不能因失败恢复整份旧compose或更动其它人设。旧Edge路径已403，回滚只恢复原状态不代表声音恢复。

## AI连接不要求同事更换动作协议

云AI仍由原遥控器/AI板WebSocket对话链承载：连接MiFi并能访问公网，OTA地址 http://8.138.210.26/xiaozhi/ota/；WebSocket按OTA下发配置，临时既有公网端点为 ws://8.138.210.26:8000/xiaozhi/v1/。保留设备真实MAC/UUID与既有鉴权字段，不用假MAC建立在线连接。agent选择由真实绑定决定，小星已有中英agent，不重建角色。

用户按AI键后应进入原有对话入口；运动遥控协议仍由同事原通道承担，不需要为测试小星声音替换动作码。语音动作执行与BGM同步只有在实际MCP/动作桥接接好后才能宣称可用；不能让LLM口头答应代替执行结果。