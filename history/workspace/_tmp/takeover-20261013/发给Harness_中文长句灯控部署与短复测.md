# 中文自然表达补丁：复审通过，单独部署

Codex已审实际diff与helper，独立执行15项离线回归全部PASS、14项完整SHA清单全部MATCH。当前177包通过verify-pack-contents.py（177/177 ALL OK）。check-release-150.py基线的mummy-es 17!=21是历史严格检查器未兼容新12段包的独立缺口，不能当本批资源损坏，也不能把该旧门写成已全绿；后续全量发布时单独修兼容，本批不改其代码。

## 锁定

- 预期现役aitoy_lighting.py：`9f1d194f976f292db62bf0df69edac287c8dd78f6d11503c6c42fa3af67f0708`。
- 候选：`8f6be13eec4d5179ca8aec32ce7d4da1ce74ee8d02d71f83ff3799b5e8c678ef`。
- 只改这一云端路由文件，不改receiveAudioHandle（保持录音hook e9fb72ea…）、connection、ASR/天气/guard、DB、绑定、Intent、caps/302/账本、固件或资源包。录音模块保持关闭态，AITOY_AUDIO_CAPTURE_*不得重新启用。

## 执行

1. 用户暂不说话。只读确认当前真实语音会话空闲、四容器健康、宿主和容器路由文件都为预期基线。若出现活动对话，等其结束再重建；基线不同先回报，不覆盖未知新版本。
2. 备份实际现役路由文件至唯一时间戳目录，记录完整sha；保留当前现役compose与相关文件sha作为只读前后对账，不打印密钥/完整prompt。
3. 检验候选完整SHA，替换单个挂载源文件，保留现役容器可读权限与LF。仅`docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server`，web/db/redis不动；绝不down -v。
4. 等voice健康，宿主==容器sha逐字等于候选。容器内仅调用纯parse探针（不发ASR/LLM/TTS）：中文“把灯调成蓝色”“请帮我把灯圈调成红色”对应static蓝/红；短句蓝灯/关灯原值；“我不想把灯调成蓝色”“如果把灯调成蓝色会怎样”“这个蓝灯很好看”“把音乐换成蓝色”全部None；同中文长句在en/es为None。hook等现役文件sha保持不变，录音关闭、参数绑定无漂移。
5. 复用既有healthz/合法OTA探针，200与四容器健康；voice启动无新增Traceback/导入异常。无需付费预热或重新跑压测。候选文件回传takeover包，**本地仓库同步留给Codex**，不要临时整目录覆盖本地patches。
6. 自检失败：保留日志→恢复此批实际备份基线→仅重建voice→复核sha/健康；不碰数据与板子。

回传“部署就绪”与起止北京时间、备份路径、sha、自检/健康结果，随后等Codex开串口。

## 单轮用户短复测（先别自动测试）

当前仍rabbit_r26/zh、63:d4，先半米避免混入距离变量。

- 叫圣诞兔子，等问候播完。
- “把灯调成蓝色”：应物理蓝灯，无成功闲聊播报。
- “请帮我把灯圈调成红色”：应物理红灯，无成功闲聊播报。
- 可补“关灯”后一句普通聊天，保持原语义。

你同步采该session现有STT→route→MCP参数→device confirmed与TTS日志；物理灯色由用户确认。两句通过即收口，不重复全套长付费测试。

## 与计划衔接

中文灯控短复测完成→中文兔子先试B本地三工具→同一套英文/西语问句与原功能验收→最后再决定全177发布。B候选可继续离线制作，仍不得与本次补丁合并部署/改Intent。Jamendo等账号缺口不阻塞前三工具。
