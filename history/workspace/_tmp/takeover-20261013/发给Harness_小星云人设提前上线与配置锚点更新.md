# 小星云人设提前建立：通知主线/App/机器狗支线

用户最新授权：即将烧录/展示，先做机器狗人设，音乐来不及就后加。App正常流程。Codex已经执行，不需要重复创建。

- 新agent：ag_dog_xiaoxing_zh / ag_dog_xiaoxing_en，名字“小星 / Little Star”。两条独立机器狗产品身份，不扩展成玩偶177行。
- 新TTS模型：TTS_DogR1Edge_zh / TTS_DogR1Edge_en；type=dog_r1_edge，专用原声provider，仅这两个模型使用。
- R1参数：中文云夏+6%/+0Hz、英文Ana+8%/-20Hz。隔离共享玩偶变调配方，旧Edge与火山文件未改。尚未真合成/真机试听，不标通过。
- chat_history_conf=1，Memory_nomem（设备级记忆隔离完成后再按正常流程接）。没有改任何旧绑定，目标ESP/机器狗板尚待读MAC。
- voice容器未重启/重建；旧agent/model/voice和绑定指纹不变；音乐仍f05d7300，gain0.25及其它音量不变。

重要部署锚点：compose现在有新provider的1条:ro挂载，SHA从776bb67688f25ba46c2cdebc1cd5d00c275dcc1cd13c84876af86ef98081bc71变为6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7。不要用旧compose覆盖、不回退机器狗配置。后续音乐部署若硬闸校验compose旧SHA，先对照仅这一条已授权变更，再更新已核锚点，不放宽其它检查。

host新增 /opt/xiaozhi/patches/dog_r1_edge.py，SHA765847213808bc88855f493ee04a870baf7840e70443ad872127299f22982863；当前容器新路径 /opt/xiaozhi-esp32-server/core/providers/tts/dog_r1_edge.py 已放入，下一次正常重建由新挂载提供，不需要为了它重建。

报告C:/AITOY/_tmp/takeover-20261013/dog-xiaoxing-demo/cloud-install-report.json；唯一备份 /opt/xiaozhi/backup/dog-xiaoxing-20261014-232450/。

机器狗支线接板/烧录需要先读目标端口、板型、MAC，使用独立“小星”唤醒资源和无触摸配置，不复用兔子名/绑定或桌面旧t键动作码。固件/语音动作协议未接通，不假装“现在可以动”。所有原主线测试门禁保留，音乐R12候选继续，不因用户暂不展示音乐而算音乐完成。

App此次不立即改源码或装包；将两个dog agent记为独立产品后续接入项，不代替177登记，不猜14个候选SKU。西语未上线，待音色与正常流程验收。
