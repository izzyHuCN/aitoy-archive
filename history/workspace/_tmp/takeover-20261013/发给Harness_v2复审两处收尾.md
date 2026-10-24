# v2复审：两处收尾后交部署版

已接受并复核：静默无新帧时worker自己到期停止、线程退出/PCM关闭；过期不创建新会话；硬上限夹紧；文件I/O移到worker；global墙钟/解码预算共用；停后post不创建会话。无需重做这些已闭环项目。

## 1. 必修：VAD与worker先后竞态（实测10/10丢逐帧VAD关联）

独立脚本：`_tmp/takeover-20261013/review_capture_v2_edges.py`；证据 `capture-v2-review-evidence/review-results.json`。

复现：10帧，每帧pre后等待25ms模拟VAD计算，再post(True)，随后等绝对截止自动收尾（不手动finalize）。实际timeline共10行、have_voice=True 0行、have_voice=null 10行；meta.vad_true=10，vad_by_seq残留10条。原因：worker先消费PCM并调用_timeline_row/pop(seq)，VAD计算结束后post才放入vad_by_seq，再没有worker回补。

请采用**按seq关联的独立VAD结果事件**或等效可靠方案：PCM写入事件和VAD结果事件可以分别到达、分别落timeline，离线按seq关联，不要求post先于worker。不阻塞主音频链，不固定sleep等VAD，不重复调用VAD。若用两个事件，明确event类型，PCM事件包含写入状态/sample_offset；VAD事件包含have_voice/client_have_voice/client_voice_stop与测量时间；关联后能得到完整逐帧记录。VAD事件入队失败/到期晚到要单独计数并显示，不能静默消失、不能泄漏vad_by_seq。原有丢PCM帧映射保持。

补测：pre/post延迟0/1/25/100ms、worker先完成写入、worker与post交错、最后一帧临近截止。验收按seq join后所有正常帧VAD可关联，不允许只检查累计vad_true=帧数。取证丢事件明确可见。保持入参、主VAD调用次数/顺序/结果不变。

顺带修同类一致性：_meta_payload当前dict(self.per_second)/list(self.gaps)在st.lock外复制，而pre在st.lock内修改；把这些快照也移进短锁，随后锁外json写盘。已有snapshot_concurrency只反复查status不等于覆盖meta序列化竞争，请测meta真实写入。worker自有timeline_tail可按同一个锁约定处理。

## 2. 必修：SHA256SUMS不是完整SHA256

v2清单16项均只16个hex字符（实测prefix16/16匹配），不能用于sha256sum -c。主模块完整sha为2f550604445e01f8e8594f178aa6d72f43bd11e7a167338abe89a17160d8369f；CURRENT完整sha仍2a762669429b67f5570486c7d736352149e0de4dfb19f7edad7094c12e705631。

修_pack脚本，清单每行必须64hex+两个空格+相对路径，运行sha256sum -c全部OK。报告正文可缩略，不可缩略校验工件。

## 交付

只在候选包修上述两项，不改现役、不部署、不重启。回传新增测试与当前完整hash、timeline示例（合成标明）、完整diff、README离线按seq合并解释。通过后我发**关闭态部署**单，随后再单独启用90秒窗口。无需新增功能或改ASR参数。
