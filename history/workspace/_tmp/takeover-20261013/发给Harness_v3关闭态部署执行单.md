# v3复审通过：关闭态部署执行单

Codex已审核实际v3源码与31行hook，并独立验证：17项完整64位SHA全MATCH；pre/post间隔25ms的10帧PCM/VAD按seq关联10/10、无未配对；不手动finalize，静默到期线程退出、PCM关闭、WAV存在。证据 `_tmp/takeover-20261013/capture-v3-review-evidence/review-results.json`，复现脚本review_capture_v3.py。你方33项离线记录配套保留。本次允许按下面范围实施**关闭态部署**，不是再次请求用户批准同一候选设计。

## 版本与范围锁定

- 辅助模块完整sha：`4d41994a8990982cf77eab076be89694f810ab9964690573aff02f82035b40b1`。
- receiveAudioHandle候选完整sha：`e9fb72ea9858cb58256f0df0793bb65415d9a8ece4e1c5ee3fa5cfcbc8ca674a`。
- 预期现役CURRENT完整sha：`2a762669429b67f5570486c7d736352149e0de4dfb19f7edad7094c12e705631`。
- 仅两文件与一辅助模块只读挂载。不得用本地旧patches整目录覆盖云端，不改ASR候选6、天气v10、灯圈、memory、任何模型、caps/302/账本、角色或设备绑定。
- 暂不设置AITOY_AUDIO_CAPTURE_UNTIL；如compose/容器已有该变量，关闭态先明确删除。不触发采集，不自动开下一轮，不调用付费API，不顺手部署免费工具候选。

## 部署步骤

1. 现场先查当前voice健康与活动session。用户之前已暂停测试；若出现仍活跃的真实对话，先等其结束，不在对话中强制重建。核实现役receiveAudioHandle宿主/容器sha均等于CURRENT；任何不符先报告差异，禁止覆盖未知新版本。
2. 备份**实际现役**receiveAudioHandle和活动docker-compose.cloud.yml（保留权限、完整sha，含机密的compose/配置不在终端或报告全文输出）。备份落唯一时间戳目录，离机回传到takeover目录中的私密备份子目录并不入git。保留现役caps五项/302/绑定的只读状态值供前后比较。
3. 核验完整SHA清单。安装v3辅助模块与候选hook到现役挂载源；保留现有所有environment/volumes条目，仅加模块:ro挂载，不替换整个段。宿主文件读权限符合当前容器身份。
4. 先跑docker compose config校验（输出内容可能含敏感配置，仅保留成功/失败与必要诊断，不打印resolved全文）。随后**仅force-recreate voice**；db/redis/web不重建，永不down -v。
5. 等voice健康。核对宿主/容器两个文件SHA逐字一致；运行容器内新探针进程，断言core.handle.receiveAudioHandle的两个hook实际绑定到patches.aitoy_audio_capture（不是异常fallback）。辅助模块status须enabled=false、reason=unset、sessions_used=0、global bytes=0、errors=0。
6. 在独立探针进程用合成PCM测试目标MAC和非目标MAC的关闭态观察，检查返回None、未创建任何新文件/session；绝不调用VAD/LLM/TTS或以真实语音预热。
7. 复用既有healthz/OTA探针（使用既有合法请求格式），HTTP及四容器状态达到现行判据；voice启动无新增Traceback/导入异常。只读对账caps五项/302/63:d4 agent绑定无漂移；新录音目录无现场音频生成，关闭态无需创目录。天气/ASR等现役文件sha保持原值。

## 失败回滚

任一启动、挂载、hook实效或健康门失败：保留失败日志→恢复此批实际备份receiveAudioHandle与compose→仅重建voice→核对CURRENT sha与健康。辅助模块不要先删导致ro源缺失自动变目录；先恢复compose/重建，之后可保留模块做回滚材料。数据卷、账本与绑定始终不动。

## 回传

部署起止北京时间、备份路径/sha、宿主==容器两个sha、hook绑定断言、disabled status简表、健康/OTA/四容器、前后参数一致性、是否产生录音、回滚锚点。关闭态部署通过只代表观察点就位，不代表漏字故障已解决、不代表已拿到现场录音。

回传后等Codex给**90秒启用与用户操作单**。不开UNTIL、不提前占用窗口。免费工具候选可继续离线制作，不能同批部署或改agent意图设置。
