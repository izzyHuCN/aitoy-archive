# 导入期阻塞：修探针，不放行真实配置请求

这次PY_RC=1发生在真实provider导入之前；还没进入两回合。它说明装置漏了离线初始化，不是音乐业务的新根因。Codex承担这一遗漏，已修探针。

不要将deny_network推迟到配置预热之后，也不要白名单放行/config/server-base。日志初始化的远程配置读取与本次队列/发送时序无关，应在探针进程中隔离，而不是访问线上补齐。

更新文件：`_music-r11c/_probe_layer2_two_turns.py`。
SHA256：b6c17404f2980d52678697269fc454ae7b941683d51112df404684f427ddc152。
旧文件已保留为`_probe_layer2_two_turns.before-offline-bootstrap.py`。

变更：禁网仍在导入之前安装；只在该独立python进程给config.logger提供日志门面（setup_logging返回本进程日志记录器），不执行生产配置自动发现、不创建生产日志文件；真实provider/base/sendAudio/AudioRateController/队列代码仍从容器活件导入。导入移入try/finally，失败也打印TRACE与明确退出码。

已经AST检查通过；本地默认Python没有loguru，所以未宣称本地或容器完整运行通过。容器已在之前实际provider/发送链运行中使用loguru，直接在那里验证。此次替身仅是日志/启动配置发现，不是假provider，不改生产模块磁盘文件。

重新上传并docker cp替换容器/tmp/codex-layer2中的探针即可，旧helper保留，不需要先清掉再重建场地。同一条命令立即重跑并保存新的stdout/stderr与真实退出码，旧失败证据保留。

预期阶段标识：BOOTSTRAP_BEGIN network=blocked → LIVE_IMPORT_BEGIN → LIVE_IMPORT_DONE → BIND/ROUND_BEGIN事件 → 两回合TRACE。如果再次失败，按具体堆栈修装置并在同轮重跑，不再用一个初始化小步骤结束整轮。若确有新外部依赖，则记录具体依赖和停点，不解除禁网、不改生产。

近期过滤候选6c9f7b51保持冻结；真实生产音乐f05d7300、0.25增益与其它既定边界不动，不让用户重新点歌。
