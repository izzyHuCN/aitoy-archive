# 音乐第五轮短审通过：执行阶段A→B，等待用户试听

Codex独立读第五轮竞态实现与两份接入diff，顺序复跑263/263、72/72以及review_concurrent_claim_repro_codex.py：stt_order=['NEW']，old_overwrote_new_sid=False，均exit0。音乐55条清单与部署准备16条清单逐项重算全部一致。

锁定音乐模块：2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba（95274B）。
现役hook基线：ffc624e09306694b7e0516c05820c5633b28b1624f508815f3bc20422e54a4b9。
现役compose基线：233ca922889b739276219b29b1b5e4083a2a84991b704050292316a55c06a4c2。
最终接入顺序：lighting→local_route→news→city_weather→music→intent。

## 部署批准：阶段A通过后直接B，不再问一次许可

只63:d4/ag_rabbit_r26_zh试用，仍Intent_nointent。每次重建前硬空闲门与健康核对，日志保全，唯一备份hook/compose/.env（权限私密，不输出内容）与完整SHA。基线不符先核对变化，不能直接覆盖未知版本。

A：按已审hook_receiveAudioHandle_music.diff、compose_music_mount.diff安装模块/挂载/hook，AITOY_MUSIC=0。compose config -q后仅force-recreate --no-deps voice；核对hook真实绑定非fallback、模块宿主==容器sha、关闭态隔离conn零副作用、healthz/OTA及4容器健康、参数无漂移。

A探针通过后B：私密读取既有Jamendo凭据，不打印明文、带key的URL或compose渲染全文。按准备方案更新/注入私密.env；保留其余键、权限和原有服务配置，不把.env用shell source执行。AITOY_MUSIC=1，AGENT=ag_rabbit_r26_zh，LICENSE_ALLOW=by,by-sa；随机种子不设；30秒硬上限保持。只重建voice，核对真实容器值时只报告开关、非密参数及凭据存在/长度，不打印值。

启用后先用真实TTS DTO/ReplyLimitedQueue + 隔离conn/假网络验证发送结构、共享gen与取消，不消费真实TTS。不向真机自动发音乐，留用户开口。容器ffmpeg真实短合成PCM/WAV转码探针可离线执行，检查目标采样率/时长/退出及取消后进程归零，不注入真连接、不产生付费调用。

不动天气d29a05b5、新闻74a58446、灯控、ASR、成本护栏/账本、绑定、录音关闭态；db/redis/web不重建。保留正常聊天fallback和当次匹配失败短说明。

回滚：恢复部署前hook+compose+.env唯一备份，只重建voice并核对基线。新增模块先留档，撤挂载后才可移除；不能拿候选PREV音乐模块当现役恢复，也不删除数据卷。回滚后保留试听证据/音乐署名账目，不清账本。软关开关同样必须重建生效。

## 交付就绪后由Codex开串口，用户测试

首次点播、换曲、停止、恢复聊天为本次最多两个真实曲目样本；每首最多现有3次API页查询，不追加诊断探测或批量下载。使用“我想听点轻快的音乐”或候选已确认句式。真机开始前由Codex给口令，期间云侧只读对账不重建。

逐项记录：ASR原话→music命中→标签与随机offset/真实请求数/范围依据→候选ID与许可→下载与转码→FILE/FIRST/LAST→用户耳听→停止与恢复。记录音乐不超过30秒的实际播放时长，不能把“30秒硬上限”说成“30秒内保证开始出声”。下一首应实际换ID；候选不足则如实说明，不假播成功。

播放期间语音“停止播放”的收音/打断能力仍未实测，不能据离线模块断言必然能听见；用户测试时如不能打断即记录具体板状态，进入已授权故障定位，不让用户反复大声喊。板侧与云侧证据分开记录。

目前是有界在线随机抽样、非固定本地曲库；没有证明全库均匀。首轮可看真实分页观察能否扩大覆盖，但不为把range_basis字段刷成某个值而重复收费语音试验。

## 后续两包

按既定顺序先音乐试听，天气第五轮／新闻第五轮保留候选，暂不部署；已收到材料，无需再次询问是否摆短审。音乐收口后Codex短审两份，随后中文覆盖、英文/西语、177推广。独立机器狗和精灵触摸素材继续各自目录，不混入云部署。
