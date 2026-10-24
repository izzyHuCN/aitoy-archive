# 直接运行两回合，不再开新的方法发现阶段

Codex已准备：`_music-r11c/_probe_layer2_two_turns.py`。
语法检查通过，未在容器运行，不称装置通过。遇到活件接口差异按具体堆栈修装置，不改生产。

需上传两文件到宿主/tmp/_mv11：
1. 新探针 `_probe_layer2_two_turns.py`。
2. `_music-round10/tests/_prove_dup_fix.py`（作为只读导入的协议辅助文件，保留原名）。

旧helper只复用FakeConn、build_provider、FakeTTSWS、协议帧等；没有调用其preload_production/install_recorders，也没有替换sendAudio为计数桩。

两文件还需放进容器独立探针目录，例如docker cp到容器/tmp/codex-layer2/（容器/tmp允许探针临时材料，生产目录不动）。不能将宿主/tmp/_mv11路径误当容器内可见路径。之后：

```bash
docker exec xiaozhi-esp32-server python3 -u /tmp/codex-layer2/_probe_layer2_two_turns.py --helper /tmp/codex-layer2/_prove_dup_fix.py
```

在宿主保全stdout/stderr与真实退出码，不以管道tail退出码代替python退出码。预期本体约30多秒，整体保留120秒执行上限；失败即保全堆栈和TRACE。结束移除仅这两个容器/tmp探针文件；脚本自带独立TemporaryDirectory、线程/后台任务与ffmpeg收尾。

运行头部硬校验现役f05d7300完整SHA，未知版本即拒绝。对象真实apikey provider；第一回合all_recent失败收尾，第二回合成功生成30秒音乐FILE。模块和provider插桩只发生在本次python进程，不写生产模块。Jamendo查询/下载替成独立合成夹具，TTS使用受控假协议响应；socket连接被进程级禁止。不调用真实设备/付费API，不读.env、不改生产台账。

假TTS沿用0.30秒响应、每TEXT合成120ms PCM的明确夹具；不将这些模拟响应时间当生产RTT。音乐的ffmpeg生成与编码及发送节奏真实执行。TRACE包括队列PUT/GET、start/text/finish等待、文本表、FILE转换、PCM进入编码器、Opus编码回调、实际WS发送、DRAIN等待、stop JSON、线程收尾。

本版帧观测编号证明范围是“编码回调输出→入队/WS发送”，SUMMARY会明确这一范围；不冒充PCM原始采样位置已逐段校验。若活件将bytes复制导致标签丢失，会明确计unmapped并失败，不拿总包数宣称没有重复。

输出与退出码成功或失败均交；不再只回方法清单。第一层已通过、provider身份已确认，不需要重复跑定位阶段。生产/冻结候选/gain0.25与其它边界维持。
