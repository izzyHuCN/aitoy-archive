# round11短审：A/B方向认可，补两处后才放行

Codex独立跑selftest_r11.py：39/39、exit0。真实5秒间隔下空页后第二/第三请求可达、失败重置文本映射方向认可。当前模块F5335066BD998F7AF7A523630705ED7866F01A285EA7AE26F10171276524C1A2仍候选，不部署。

## 1. 三次真实请求都错误仍被归为no_result

额外复现（导入你现有selftest_r11 helper，零网络）：scenario(cand,[err_page('timeout')]*3,min_interval='5')。
实际：reason=no_result，actual_calls=3，kinds=['network_error','network_error','network_error']。
因此“请求计数跑满”不等于“成功查完曲库”，不能说曲库无曲。

只把成功API响应中的原始空计为查无结果证据；全错返回error，部分错误导致未确认完整结果要明确错误/未确认；预算用尽为budget，许可空与近期排除分别保留。测试全网络错、全API failed、空→error→error、error→空→成功、三次成功空。状态failed错误要准确分授权/接口错误，不把它凭空当真实空页。

## 2. “继续放”守卫现在会使它自己的状态声明失真

额外复现用resume_case(cand,playing=True,delivered=False,sid='old-loading')：回复“还在给你找呢，准备好就放”，但_open_reply已经把conn.sentence_id改成新id，_current(...,'old-loading')=False；旧后台加载会自行丢弃，实际不会继续。
delivered=True同样reply“正在给你放呢”同时使旧sid失效。且state.playing成功交付后没有依据实际播放结束重置；已送过FILE不能证明此刻仍在播放。

最小收口：在现有真实播放回执/续播能力尚缺时，对续播请求保守明确说明未支持，不凭playing/delivered_for宣称进行中。若要保留仍加载/仍播放分支，必须让回复不作废正在进行的任务/音频，并有真实状态依据；不要为了这份小修阻塞在完整播放器重写。完整暂停续播保持另任务。
交付历史事实改称“音乐已交付播放队列”而非已经开始/正在播放，除非确有首帧/设备播放证据。

加正常音乐结束→用户继续放、加载await中用户继续放、已有FILE队列→回复不能丢旧流（或明确已取消且不承诺继续）的集成断言；三者不能只手工塞playing=True做同义反复测试。只叫角色名后的虚假放歌仍需明确覆盖，写事实给LLM只是帮助，不能宣称确定性禁止；先给测试/能力边界，不改177prompt。

## 3. 发布准备和既有回归

报告§5的/root/xiaozhi-server/root@<board>/mv路径是错误模板。实际现役/opt/xiaozhi/patches/aitoy_music_route.py；按唯一备份、现役0f583397硬闸、保挂载原件/仅force-recreate --no-deps voice、真实模块探针/健康/SHA核对。恢复文件但不重建不算已回滚。删除错误命令模板，不能照抄运行。

保留gain0.25、所有非音乐音量、30秒试听、意图严格保护、ContextVar并发、取消进程清理、slow_notice撤销。补两处后顺序复跑现有相关意图/并发/增益/加载套件（按候选真实模块路径，不拿旧模块结果替代），给最终SHA和差异。零新API诊断轮，不要求用户再点歌；部署另给放行，当前服务器不动。
