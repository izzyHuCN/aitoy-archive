# 首批免费工具：纠正触发解释 + 离线候选制作

录音候选两处收尾优先，本单在其交付之后执行；不部署、不重启、不写DB、不改177角色或护栏。用户要求接口免费，按其声明的非商业展示用途筛选。

## 1. 先更正“注册/可见/会调用”口径

Codex查本地patches/connection.py：_initialize_intent的type==nointent直接return；load_function_plugin仅type为function_call或intent_llm才置true；chat仅intent_type==function_call且functions非空才走llm.response_with_functions，否则走llm.response。_get_private_config中加载plugins也以model_intent!='Intent_nointent'为条件。

因此侦察报告的“nointent返回continue_chat ⇒ 是否调用插件交由LLM function-call”推导不成立；**全局注册表不等于全部agent均向LLM暴露工具schema**。请用**现役云端**对应代码/类型配置和实际LLM入参（只schema/函数名，密钥与prompt不输出）核实并更正README/台账。天气prompt注入与灯圈startToChat显式路由是特殊路径，不能外推新工具默认会调用。

回传两种最小方案供Codex选择：A仅试验兔子agent启用现成function_call并只给新增白名单工具（先列DB/config diff，绝不改库）；B保留nointent，用严格匹配的定向本地查询路由（类似已有灯圈路由），不劫持普通对话。不要盲目全局启用call_device/change_role/hass等旧工具。

## 2. 制作纯本地工具候选（不接现役）

单独目录 `_tmp/takeover-20261013/local-tools-candidate/`，纯标准库实现三个函数：

- calc：确定性四则运算、受限白名单函数与长度/重量/温度/时间单位换算。AST解释器，不用eval/exec；明确长度/节点/数值/指数上限，除零/非有限/超大幂给结构化错误，不能因短字符串导致指数计算耗尽CPU。绝不执行网络/文件/任意属性函数。文案与语言独立，返回{ok,value,unit,error,source:"local_calc"}。
- datetime_now：timezone白名单或zoneinfo合法校验，默认Asia/Shanghai；返回ISO含时区、日期、星期、timezone、source=server_clock。正常使用当前时钟；测试允许注入固定时间，不改系统时钟。
- countdown：明确target_iso及timezone，算日历日期差，不把UTC秒数/86400当跨时区日历天数。固定christmas等公历别名；未知生日先返回缺少日期，不猜测；闰日、今天、过去日期有明确策略。不承诺中国放假调休日。

离线有意义的验证：运算结果/浮点或Decimal边界、无非法代码执行、耗时边界、温度仿射单位转换、跨午夜/闰日/DST日期差、三语调用样例对应同一结构化结果。至少覆盖23*17=391、1m→in、0°C→32°F；固定2026-10-13上海日期到2026-12-25=73日。不要调用付费LLM/ASR/TTS做测试。

## 3. 免费外部工具后续备料，不接现役

- 英语词典实际0.84秒可作为下一项；设计短超时、缓存词条、来源与未查到分支，不把英文释义直接当中文/西语译文。
- OpenTrivia 4.19秒，应按官方限流批量小量预取缓存，不能每句话现场请求。保留许可与来源。翻译留后续批次，当前不调用付费模型。
- Frankfurter 7.59秒不进入首批现场同步查询，可设计日级缓存。
- GDELT只确认429，撤回未经证实的“共享出口IP被限”结论；不连续重试、不擅自更换出口/代理。现役新闻插件是否有能免费用的公开源可另只读确认一次，不把插件存在当源可用。
- Wikimedia当前不可达，暂搁置，不修改网络或引入收费搜索。
- Jamendo缺client_id：给出官方免费开发注册入口和所需公开字段即可，不注册/购买。现役play_music已经通过opus通道下发本地文件，**缺音乐MCP不等于一定要改板端**；先核对能否复用服务端流式下发，明确打断/音量/播放结束的契约，流媒体候选后续再做。

## 交付

回传触发链更正证据、三个工具源码/离线结果、A/B最小接入diff设计、当前可用源表。默认关闭、离线candidate，绝不改现役。验收层次保持：离线正确→真实问句能选中→三语简短答复→板端出声；最后三层本批未做，不标通过。
