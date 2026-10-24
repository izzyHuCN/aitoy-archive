# fixture v2及动态分页候选认可，继续补绑定纪元缓存

已收到App第11轮20case/21fixture检查与250项测试报告。保持唯一fixtures/v2，对云侧同步；fixture结果仍不等于真实隔离，不重复安装手机包或走旧接口造详情。

缓存缺口明确，应现在做App小候选，不仅留交接：
1. 在目标设备上下文传递已解析的boundSince，缓存scope变为认证用户稳定ID＋规范化MAC＋服务器确认的绑定纪元（或服务端明确给的等效opaque bindingEpoch）。接口已有boundSince，不必为了客户端透传重复升fixture；协议变更才升版。
2. 未确认纪元时不得先显示旧(user|mac)缓存；可以请求正式实时设备接口由后端判epoch fail-closed，但不猜当前时间/默认0来生成可信纪元。
3. 同账号解绑重绑若epoch改变，首帧不prime旧缓存，旧网络响应不覆盖新目标。换语言不改epoch，仍是同设备连续历史；切账号不能读另用户缓存。不得自动把旧无纪元聚合缓存迁到新scope，原件保留但隔离。
4. 403或服务端未开通时不能以旧缓存绕过默认不可用；snapshot只用于本轮分页，不把它冒充绑定纪元。缓存开关/历史读取授权与服务端真实owner一起核对。

新增实际页面/Repository测试：同user+mac旧epoch缓存→新epoch目标首屏零旧消息；epochunknown零prime；同epoch切语言连续；跨账号隔离；加载期间rebind旧响应丢弃；403不显示旧内容。保留当前正常翻页容错，但“失败/403保留内容”遇到归属/epoch变化时必须先撤不再授权内容，不能一概保留。

只改App候选/测试，不解绑真实板、不生产改DB、不付费总结、不commit/push/release。待云package＋隔离HTTP通过后统一最新debug真机，当前手机状态保留。主线音乐脚本收尾与本任务分开，别占COM10。
