# 音乐最后竞态收口；天气新闻候选继续准备

Codex独立顺序复跑：selftest263/263，round4新增31/31，全部退出0。注意两文件共用_selftest_tmp，不并行运行它们。fullcount退化、跨普通输入generation、取消转码kill+wait的修复认可。

## 1. 还需修一个明确复现的双音乐请求竞态

_claim_shared_gen把请求快照写在同一个conn._aitoy_music state里。旧请求在_supersede等待任务取消/ffmpeg清理期间，新的音乐请求调用_claim_shared_gen覆盖state['shared_gen']。旧请求继续_open_reply时读到新快照，反而判为当前，覆盖新sid和发旧STT。

Codex复现脚本：C:\AITOY\_tmp\takeover-20261013\music-candidate\review_concurrent_claim_repro_codex.py。
零网络真实route→decline→open_reply，只暂停第一条_supersede以模拟其真实await：先NEW后OLD，输出stt_order=['NEW','OLD']，old_overwrote_new_sid=True。
脚本新增在清单外，请作为新交审证据入下一清单，先别拿原清单要求它存在。

修法：每次受理在请求局部/独立call对象保存不可变的generation和本请求标识，所有await后与它比较；不得用可能被后来的请求覆盖的state['shared_gen']作为旧请求唯一依据。共享state可保存播放状态，但回合快照必须请求独占。检查play/next/stop/decline三个_open_reply调用点与_supersede等待后的清理：旧清理不能删掉新请求的任务/文件或重置新state字段。

把上述脚本跑到PASS，并加正常play→play、play→stop、stop→play交错（清理await期间、STT await期间）的覆盖：最新输入唯一回答，旧输入return True但零旧STT/TTS/GET/台账，不覆盖新sid、不删新文件。保留263与31回归，顺序运行；先存真实PREV，交最小diff/SHA。这项修完即进入最终部署审，不再重做既有调研和合成基线。

## 2. 两条取证措辞收窄，不增加API轮次

fullcount两次请求改变了offset/limit，现证据只能说“该次fullcount请求未返回计数且结果为空，生产暂采用观察驱动抽样”；不能推出凭据导致不支持或fullcount必然清空结果。不要求再查，沿用实际有界在线随机。
短页可作为当次查询末尾推断，不能称永久钉死曲库总数；后续有满页越过旧total_exact时要作废旧推断，防曲库变化后永远锁小。文档、台账标明时间与推断口径即可，不宣称全库均匀。

## 3. 天气语义／新闻礼貌候选现在继续准备

已经授权，可并行制作，但不要与音乐修改同文件或提前部署。各留真实PREV：天气历史时态正确提示、同session明确城市后自然追问沿用、指代缺上下文问清城市；新闻支持“我想听新闻/请帮我播报两条新闻”及原保护。音乐先试听收口，之后再逐项部署这两份候选。

## 4. 音乐部署准备可以做只读与离线部分

核对容器ffmpeg是否存在、实际ReplyLimitedQueue是否允许FILE、真实TTSMessageDTO签名。准备基于现役hook ffc624e0与compose233ca922的最小接入diff与回滚。不要用PREV音乐模块回滚当作恢复现役（线上此前没有音乐模块）；回滚应还原hook/compose唯一备份并只重建voice。
启用后仅63:d4/中文兔子，许可明确by/by-sa而不是默认空表，随机种子不设；凭据私密读取不打印。保留现役新闻74a58446、天气d29a05b5、灯控、ASR、录音关闭态、caps/绑定。待本次最终diff与探针材料齐全再给部署单和30秒试听操作。
