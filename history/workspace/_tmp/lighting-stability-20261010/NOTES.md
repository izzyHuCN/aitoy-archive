# 当前英文8灯试验板：本地指令与唤醒复查

2026-10-10；本次不更新150基础发布，不参与DeepSeek基础云迁移。

本次真实串口证据在 `_tmp/lighting-v2-20261010/codex-resume-live.log`。串口打开后出现USB_UART_CHIP_RESET，因此这次是重新启动后的复查，不能声称保留了用户先前失效时的全部现场状态。

约41930ms识别名字command_id=1、prob=0.308571，进入connecting；随后连接缓存ws://192.168.0.104:8000/xiaozhi/v1/。本机实际WLAN为192.168.0.111，Docker四服务运行，111:8000可达。后台104:8002失败code113。用户反馈测试red/blue/名字均无反应；日志没有成功灯光识别。名字检测成功与云端进入失败需分开判定，不能归为单一灵敏度问题。

词表确实安装14基础灯光+维护+6效果；名字/灯光门槛均0.14。共享AFE任务安装后日志stack_words=508；此SDK的原始高水位需按字节理解，字段名有误导。音频处理约每2秒输入约2秒，无证据证明有固定10秒指令冷却。

试验修复：静态词表减少栈占用；只在8灯GPIO8配置下限定明文TCP连接等待5秒（DNS/后续握手另计），保留非试验配置原行为；灯光候选门槛0.12、名字最终接受门槛仍0.14。源码before保存在同目录before。必须编译和上板实测后再评价，不提前标记通过或accepted。

临时本地WS地址修正应仅当前试验构建/指定MAC、精确匹配旧104地址，保持NVS/token/version和所有资源不动，云端迁移完成后使用已验收新地址，不将本机111当永久产品配置。

## 当前已上板：试验v3，未完成用户验收

最新：v3已被下述v4原始音频对照版替换，保留本节历史。

`build-final.exit=0`；应用 `lamp-v3.bin` SHA256 `07516215c1d3049506d027203242ca5df54d4b4baa2db8d24f9011e655252f03`。重新核对MAC63:d4后，安全helper备份原完整活动app并仅写ota_0@0x20000，verify_flash通过。备份在flash/previous-active-app.bin，flash.exit=0。资源/身份/NVS/分区表未写入。

当前试验构建通过可选CMake参数AITOY_TRIAL_WS_URL给一个协议源文件加入覆盖；只有MAC63:d4且缓存URL精确等于旧104才改为111的运行时连接地址。新云URL不匹配，不会覆盖；其他发布构建未开启。未修改本地服务器运行配置/数据库或150发布件。

live-v3.log：约6440ms进入Idle，词表role0.140/lamp0.120 revision3，AFE安装后stack高水位2012，实际灯光动作后1804。旧OTA104:8002约5秒失败并有限后台重试，本地识别持续工作。约33230ms red候选prob0.139313命中（低于旧0.14），随后applied并恢复检测；49720ms off候选prob0.244707命中并恢复检测。日志中的applied只是驱动执行证据，物理灯光与名字/云端连续测试仍等用户反馈。维护命令最终门槛与名字一样保持0.14，不随灯光下调。

## 当前已上板：v4原始音频对照，尚未验收

最新：v4后已完成v5/v6，当前板为下节v6；本节保留对照证据。

应用lamp-v4-raw.bin SHA256 `7bca55f2d43119eeeef66df6e66374421fb5b48d68ce17e5a03966728233eaf9`。build-raw.exit=0、flash-raw.exit=0；再次核实MAC63:d4、活动布局，并在写入前verify_flash验证板上v3与保留的07516215镜像相同，备份已验证v3镜像供恢复，仅更新app。v3以前的完整活动分区备份仍保留在flash/。

可选AITOY_TRIAL_RAW_LOCAL仅在当前8灯试验构建启用：单次I2S读取仍喂同一个AFE，拥有的一份原始单声道帧进入有界队列，由同一AFE worker喂MultiNet，云端仍用原AFE输出。没有第二AFE或第二MultiNet。注意feed=160、fetch=512，必须聚合所有待处理原始帧，不能只取一帧造成漏掉2/3音频。队列最多8帧，溢出打日志，此类数据不能视为有效对照；切换本地/云端/播放静音状态时清队列。

启动确认Raw marker、Idle、role0.14/lamp0.12、AFE栈余量1904，约2秒输入约2秒音频。用户真实叫名/灯光反馈待完成。原来免KEY通过的版本不能直接算当前词表/预处理版本也通过。

用户确认一直仅USB，无电池；当前记录无brownout/panic，不能归因于电池没电，但USB电气质量未做仪表实测。按KEY后真实对话正常；日志显示红/蓝/绿/黄/off收到设备数据发送确认。管理服务18:26恢复、Python18:27恢复，尚需名字唤醒路径单独验收。DeepSeek当前云迁移未发现修改本地上述源码证据，移交问题只读报告与实际本地故障一致。

## 最新当前板：v6，本地增益2.25倍

v4用户反馈：叫三次且最后靠近大声才进入，进入后蓝灯/关灯实际成功，判为唤醒体验未通过。

v5只将本地原始音频增益加到2倍并做int16饱和限幅，云端AFE未改。SHA256 `30bd36e240a79119b61428bd474c2ae98d570c00734e83aaa6226e4aed3c8c59`，用户反馈“可以的，现在正常了，但我觉得可以再灵敏一点点”。实际次数未逐条回报，不声称10次/cold/long-idle全部通过。此版本作为已获正面反馈的恢复点保存。

按用户要求，v6增益从2倍微调到2.25倍，约+1.02dB；名字0.14、灯光0.12不变，云端不变。SHA256 `6ba433e4fdf7e87f2b2c4fce93b9449b51b09693907c15ce6555869b0baf5630`，文件lamp-v6-gain225.bin。build-gain225.exit=0、flash-gain225.exit=0，MAC/布局/当前v5镜像匹配校验和新写入verify_flash均通过；v5已验证镜像保存flash-gain225/previous-verified-app.bin。

gain225-live.log启动6720ms Idle、revision6/raw x2.25、词表门槛一致、AFE栈余量1888，持续抓日志等待用户微调版反馈。当前试验不推广149套，不纳入基础云迁移；IO14未因此修复。


## 2026-10-11 v6 用户验收通过（定稿）

本地栈在成本护栏下恢复（Docker 引擎自启，四服务全部 Up；账本 data/cost-usage.sqlite3 已记账：TTS 242/20000 字符、ASR 50s/3600s，证明护栏在运行容器中生效）。

串口证据（_tmp/v6-tune-20261011/，seg3/seg5）：
- 名字 "Christmas Gnome"：prob=0.284397（门槛 0.14），一次命中；唤醒到开口 690ms，connecting→listening 510ms。
- red light：prob=0.125887（门槛 0.12）applied，贴线通过（余量约 5%），短口令分数天然偏低。
- lights off：prob=0.881370 applied，非常稳。
- 灯光两条均一遍过，用户两次确认"成功了"。v6（raw x2.25）定稿为当前试验版；仍不推广 149 套、不纳入基础云迁移。

现场建议：短口令用完整说法（"red light"优于"red"）。若展前实测短口令漏检多，再评估 v7（2.5x，+0.9dB）。

遗留观察（未修，不阻塞）：云端连接失败的 10 秒等待期间本地识别任务被阻塞（seg1 证据：WS hello 等待 10.2s 期间无识别窗）；服务在线时无此问题。

## 2026-10-11 晚 中文版（圣诞小矮人）上板，用户实测通过

63:d4 已烧中文试验固件 `lamp-cn-r4-ring8.bin`（SHA256 `57fe737a…`，2,335,696 B：CN multinet + r4 词表 turn on the lights + 2.25x 增益 + WS→111）@0x20000（写前 verify 板上 v6 通过、写后 digest matched）+ `gnome_r10-zh-assets.bin` 资源包（PACK_FLASHED），云端绑定回读确认 `ag_gnome_r10_zh`。开机日志 `flash-cn/boot-check-cn3.log`：`Command: sheng dan xiao ai ren / 圣诞小矮人`、`mn7_cn`、`STATE: idle`@6450ms、IO14 照常隔离、无 panic。用户口头确认"测试完美通过"。

已知点：中文板本地灯光词表未装（`InstallLightingCommands` 仅 en），中文口令目前走云端；显示文案 `lang_config.h:40` 仍是"正在连线圣诞老人..."（10-09 中文界面硬编码，观察项）。烧录档案 `_tmp/v6-tune-20261011/flash-cn/STATE.json`；回退件 lamp-v6-gain225.bin 在 flash-gain225/ 双份。
