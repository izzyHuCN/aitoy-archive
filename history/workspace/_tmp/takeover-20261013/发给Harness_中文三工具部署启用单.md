# 中文三工具：复审通过，关闭态自检后启用同一单板

用户已授权继续按“中文补齐→中文工具试用→英文/西语→全177推广”推进。Codex复跑49核心+27路由+5真实安装导入全部通过，并直接修候选两个微小遗漏：中文单位数量“两”导致三以后映射偏移；STT已发但旧回合被新回合替代时返回False可能双回答。补11个一至十数字映射与1个回合替代用例全部通过。无需再转一轮修订单。

**必须用本地当前最终候选包**，不要用你云端旧staging里5d8098…route覆盖。完整SHA清单21项已重算；README_B_ROUTE附Codex补正。原工具/hook哈希不变，仅route最终hash变更。

## 锁定五文件

- route：`f936a594b1d096f90d390c6d8f81dcea8460fd7d124abf43b0484f690524f28d`
- receiveAudioHandle候选：`26563bac921b5f33e1dfd3a4ec49d61795472aae6859d7680525b12bdf912892`
- 预期云端receiveAudioHandle基线：`e9fb72ea9858cb58256f0df0793bb65415d9a8ece4e1c5ee3fa5cfcbc8ca674a`
- calc：`2df9f2f1cdd5a462cfa74994ccb85d2e57da67126d977a7cd42c89b13993c4d4`
- countdown：`e8bf2afce2042e4c3bcce19aa36a95c8febc76f546051a51816fef3cb5c5dde6`
- datetime：`bd530250fb53b3a44dd4778fa8519174302f66719cf79c5d340a80fde19830ef`

## 范围

只限MAC63:d4当前rabbit_r26_zh中文试用。nointent不改；录音模块保持关闭；lighting现役8f6be13e…保持；ASR/天气/caps/302/账本/资源/固件/全177配置均不动。不部署新闻、词典、音乐，不切语言。不注册任何收费接口。

agent env是**人工部署声明**，并非conn实时agent鉴权。启用前只读核对ai_device.agent_id==ag_rabbit_r26_zh；此轮期间禁止切绑。真实agent字段若存在必须正常白名单。后续换语需重新核验绑定并同步声明，不能把env宣称全量per-agent控制。

## 本单执行（无需部署关闭态后再等一张单）

1. 用户暂不说话。先看当前活跃连接状态与最近listen/tts进行状态，不能仅凭过去5分钟计数猜空闲。等自然结束/空闲再重建，重建前保存相关旧日志，别等旧容器消失后补证。已有关闭态录音+长句路由无需重做付费回归。
2. 现场核基线receiveAudioHandle e9fb72…、lighting8f6be…和其他现役sha；基线不符先报告不覆盖。备份实际hook与compose到唯一时间戳私密目录，记录SHA，配置全文不输出。
3. 当前最终包sha256sum -c全OK。五文件逐字节安装：tools内calc/countdown/datetime放宿主patches同名文件、router放patches、hook替换现有挂载源。compose新增**四条**只读挂载（router+三个工具），原hook/录音/天气等所有挂载保留。默认AITOY_LOCAL_ROUTE关闭/未设，AITOY_LOCAL_ROUTE_AGENT先不设。
4. config校验后仅force-recreate --no-deps voice。核五文件宿主==容器SHA、hook调用绑定真实module不是fallback、_load_tools真实patches路径导入成功；原录音hook与长句路由存在。四容器healthy、healthz/合法OTA探针200、启动无新增Traceback；参数/绑定无漂移。
5. 新探针进程做纯函数和真实类签名验证：calc391/1m约39.37in/1kg=2jin/三米300cm；四个中文带问号问句parse正确；日期time/weekday范围正确；当前装载的Message/TTSMessageDTO/SentenceType/ContentType/tts.store_tts_text签名兼容。若测_send_answer，用隔离fake conn+fake队列+fake websocket，真实DTO类可用，绝不能让真实TTS worker消费合成消息或触发付费API。关闭态/错MAC/缺agent声明应回False、不建真实历史。
6. 上述全过后，同一单可进入**启用**：只加AITOY_LOCAL_ROUTE=1与AITOY_LOCAL_ROUTE_AGENT=ag_rabbit_r26_zh，再次仅重建voice；核env/绑定/健康及五SHA。仍不人工发真实语音、不“预热”付费TTS；等Codex开串口后由用户四句测试。
7. 回报“中文三工具试用就绪”：部署/启用时刻、备份、五SHA、四挂载、hook绑定/实际导入/真实类探针、env两项、agent绑定、健康、参数无漂移。本单运行成功不等于用户端通过。

## 回滚

任何步失败，保全日志→恢复实际备份hook/compose→仅重建voice→核原e9fb72/原路由8f6be/健康/参数。新增模块先保留做材料，移除挂载并重建后再考虑清理，避免空文件源变目录。不要down -v、不改DB/绑定、不碰板子。

## 用户四句测试（Codex开监听后才提示）

叫圣诞兔子、等问候完：①23乘17是多少（应391）②一米是多少英寸（约39.37英寸）③今天星期几（实际北京时间当天）④离圣诞节还有几天（当天动态日历差，不写死73）。每句等答完，再一句普通聊天/灯控确认不回归。

你同步导出实际ASR文本→[aitoy local]工具命中/结构化结果→TTS发送与用户/助手历史。查询该MAC/session的实际ai_agent_chat_history与audio_id/记忆影响，不能以dialogue.put日志代替App落库可见性。若本批历史未保存，报告独立缺口、不删库或造假记录。成本口径仍是少一次LLM请求但有正常TTS费用。
