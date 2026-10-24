# 小星机器狗：云人设已建立，待目标板绑定与验证

用户临时展示授权已执行。中英独立agent：

| 语言 | agent | 基础童声 | 语速 / 原生音高 |
| --- | --- | --- | --- |
| 中文 | ag_dog_xiaoxing_zh | zh-CN-YunxiaNeural | +6% / +0Hz |
| English | ag_dog_xiaoxing_en | en-US-AnaNeural | +8% / -20Hz |

名字/中文唤醒显示暂定“小星”。本地声学唤醒需要相应固件/资源，云端新增人设不会自动改板侧词表。

人设：儿童机器狗伙伴，简短活泼，不沿用圣诞角色，不以名字触发点歌。实际动作/灯色/音乐必须有真实能力与结果；无触摸。动作期间只BGM，正常完成才说一句。在线音乐与运动离线BGM分开。未接的动作不能用口头假装完成。

本次新增机器狗专用R1原声provider，隔离共享玩偶的pitch/fx配方。现役通用Edge provider不改；对话设备音量不改，Jamendo gain0.25不改。

实际写入：2 agent + 2 TTS model + 2 voice。原有数据和绑定指纹不变。独立provider新文件与下一次重建使用的只读挂载已安装；当前voice容器ID/启动时刻不变，没有重建/重启。记录保存开启，跨会话记忆暂关闭，等待App/云设备归属门禁。

已验证：数据库字段及新prompt SHA、宿主新provider SHA、compose config -q、容器真实provider实例的voice/rate/pitch及无rubberband/aecho、现役音乐f05 SHA、voice容器未重建且healthy。未调用真实LLM/ASR/TTS。

未验证：目标板MAC/绑定、声学唤醒、实际对话出声、真机灯圈、动作MCP/运动主控协议、暂停/续播/完整音乐、西语、跨会话设备级记忆。不能称整只机器狗已验收或固件已可烧。

安装报告cloud-install-report.json， manifest.json；可重复构建prepare_cloud_install.py（安装器若ID已存在会拒绝覆盖，不能直接重复部署）。独立新文件dog_r1_edge.py。云端私密备份位于 /opt/xiaozhi/backup/dog-xiaoxing-20261014-232450/。

回滚须先确认没有设备绑定这两个新agent、没有正在使用该provider；删除仅本批两agent/two voice/two model及挂载/新文件。不要在主线已修改compose之后盲目恢复整份旧compose；应仅撤掉本批一条挂载。当前无需回滚。
