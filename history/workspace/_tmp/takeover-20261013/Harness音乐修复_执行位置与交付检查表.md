# Harness音乐修复：执行位置与持续检查

此表补充当前任务，不要求重开会话或重做已完成阶段。当前新会话已经修正环境认识，SSH连通，云端宿主/容器SHA均与PREV一致，正在写观察层。继续已有代码工作。

## 环境对应

| 对象 | 位置与用途 |
| --- | --- |
| Windows工作树 | C:/AITOY，编辑候选、静态检查、保存证据 |
| 本批候选 | C:/AITOY/_tmp/takeover-20261013/music-release-watchdog-candidate/ |
| 云主机 | ecs-user@8.138.210.26，经现有SSH身份连接；不要输出密钥或索要新密码 |
| 云主机生产模块 | /opt/xiaozhi/patches/aitoy_music_route.py，本批只读，禁止写入 |
| 云voice容器 | xiaozhi-esp32-server，运行装置用的活件所在环境 |
| 容器项目根 | /opt/xiaozhi-esp32-server |
| 容器生产模块 | /opt/xiaozhi-esp32-server/patches/aitoy_music_route.py，本批只读 |
| 探针临时目录 | 云主机/tmp/_mv11、容器/tmp/codex-layer2；两者不天然互通，需要上传/docker cp |
| Windows Docker Desktop | 与云端独立，本音乐任务不依赖它，不创建/启动本机voice容器 |

所有docker exec/docker cp只在SSH远端执行，不能在Windows直接docker exec后把失败当作云端不可用。无需本地完整server依赖，真实provider/Opus/ffmpeg由云端已有容器提供。

## 当前校验锚点

- 生产音乐与PREV必须为f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0。
- 近期过滤6c9f7b51302857b3cf579fe5d8ef509651a4f4516a9bd9b19074ab1f6131e6e1为另一份冻结候选，不混作线上基线。
- PREV/候选分别保存。每个代码增量可标WIP，不能把“整批暂未验证”当不开始工作的理由。
- 2026-10-14用户另行授权“小星”云人设优先：Codex新增中英dog agent/voice/TTS及独立dog_r1_edge模块，voice未重建。compose仅新增其:ro挂载，最新SHA为6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7，原776bb676…不再是完整配置基线。该已授权改动不算音乐Harness越界；音乐模块仍f05d7300。详细证据见发给Harness_小星云人设提前上线与配置锚点更新.md。后续不可用旧compose覆盖新挂载。

## 按此顺序取得实物交付

1. 连接实例观察层与pending/sent字幕状态：实际WS sentence_start确认、FILE首帧确认分别计；观察包装委托真实方法、不全局修改，安装幂等和清理可测。
2. 在现役音乐基线上实现延后清空字幕，正常/迟首PCM两场景验证不丢不重复。若只完成这一增量，保存代码与证据并继续下一项，不停止在汇报。
3. 有界释放看门狗：queued与first_sent分开；provider持有FILE必须真正隔离；timeout后不能再无界依赖坏provider发送失败句；实际stop、新回合可用和迟到EOS/PCM隔离必须成立。
4. 新增never-finish、取消/关闭、timeout与新回合竞态、故障后第三回合，用既有真provider/真发送装置运行。没有实际执行的场景不能标通过。
5. 出真实PREV→候选diff、完整SHA、运行命令和原始输出、数值退出码，列仍未验证项。正式审查前不部署。

## 每次进展检查的证据

- 会话有没有真实工具调用，是否再次只输出设计/“下一轮再做”。
- 候选代码是否新增/修改，其路径/大小/mtime/sha是否真实；口头“已应用”不代替文件。
- 实测是否在SSH远端现有容器；不得将本机快照假模块测试冒充活件装置。
- 每次云执行保存真实退出码及stdout/stderr；不要用管道尾部工具的退出码替代。
- 生产模块/配置未改、未重建；音乐gain0.25与其它音量/ASR/阈值/绑定/caps/录音保持。
- 不触发真实TTS/ASR/LLM/Jamendo、不让用户反复复说、不占COM10。

出现明确工具异常：保全堆栈，修装置后同轮重跑；没有工具异常却停止：明确继续下一个可执行增量，不重复庞大的验收清单。任务硬阻塞需要具体缺失资源证据，不能只说“本会话无法完成”。

App候选与fixture v3冻结、云D2构建/双用户HTTP门禁属于隔离分支，不跳来替代当前音乐修复。真实暂停/续播/完整播放未完成，本批有界失败不是全部媒体能力的完成。
