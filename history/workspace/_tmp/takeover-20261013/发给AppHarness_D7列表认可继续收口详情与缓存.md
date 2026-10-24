# D7列表候选认可，继续Q2详情与缓存闭环

Codex读取DeviceScope/DeviceRepository与实际页面，analyze独立退出0。正式不回落、debug显式404/501过渡、真实设备与商品join、未知商品保留、401/403分开方向认可。本轮仅Q1列表候选，不标Q2设备数据隔离或跨语言历史已完成。

发现仍需收口的实码：
1. MyProductsPage传设备MAC/实际agent进入ProductDetail，但ProductDetail._loadChat仍fetchAgentChatHistory(agentId)，没有MAC；fetchMemory即使传mac，当前ApiClient仍主要读agent detail的summaryMemory。mine存在后点详情仍可读取共享内容。默认生产口径必须阻断旧Q2；云未开设备级接口时展示未开通，零旧B3/B4/B5数据请求。仅显式debug单账号兼容模式可用旧路径，与列表口径保持一致。
2. ProductDetail._agentId = widget.agentId ?? _model?.agentIdFor('zh')：设备明确agentId=null仍回落商品zh，与“别拿型号中文agent顶替”的页面注释不符。区分“设备明确暂无agent”与“旧商品入口没传agent”；优先DeviceDetailTarget等明确来源对象，暂无AI不得查询型号中文agent。设备历史维度与是否当前agent可用分开（有旧历史但当前无agent不能因此漏/串）。
3. ChatCache当前agentId@mac，没有用户namespace，也使换语言割裂缓存。正式设备缓存按认证用户稳定标识＋设备MAC，消息保留原agent/语言。切账号/解绑/目标设备时不能显示其它owner旧缓存；旧缓存数据没有可证归属，不自动迁入新用户空间。默认Q2不可用时也不能以共享旧缓存绕过禁用。

现在准备DeviceDataRepository与设备级API/状态模型、详情页接入候选，不需要等待云才写mock；路径/字段最终等主线现役核对确认，再真实联调。不要仅改说明或继续把Q2称纯云端问题，App默认读取路径也必须同步关闭旧回落。

必要真实widget/repository测试：mine成功→点详情→设备级接口或未开通，零旧agent请求；known model + agentnull不查询zh；unknown product仍能按MAC走设备数据；两用户同MAC缓存隔离；同设备zh/en/es历史连续；设备接口404/501/5xx不回退共享；401/403区分；解绑/切设备不显示旧结果；迟到异步响应不能覆盖新目标。

列表分页也要区分“Repository返回hasMore”与“首页真的能加载第二页”：目前MyProductsPage只调用默认page1。准备加载更多与去重/错误重试（如目前先不做，准确标未完成），不因为超过50台就漏设备。不要用扩90/177遍历替代正式分页。

依旧不提交/push/release、不切63:d4绑定、不改云DB、不猜机器狗AI码、不运动、不清手机数据；手机当前未出现在ADB/Windows相关设备列表，继续无板候选，用户接入后走现有debug。
