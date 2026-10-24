# B路由复审：核心修正通过，语音入口需小修后试用

Codex已复跑49工具测试、18集成测试全部PASS、14项完整SHA全MATCH。完整年份与inf漏洞已修，不用重复改它们。中文长句灯控MCP对账也接受并收口。现役仍不动；先修下列已复现入口问题，再回候选与闭态部署完整清单。

## 1. 四个正常问句带问号全部不命中

独立实际调用parse_request：
“23乘17是多少？”“一米是多少英寸？”“今天星期几？”“离圣诞节还有几天？”全部None。原因_ZH_UNCERTAIN含？/?、parse_request没有去末尾问号。英文、西语相同风险，ASR普遍会补问号，不能靠测试只用无标点句子。

计算/日期查询本来就是问句，不能套用灯控“疑问语气不执行”的策略。规范化允许末尾问号和标准西语开头¿，保留真正否定、引述、假设保护。四问句在有无。/？/?标点时映射相同；英文what is/how many与西语cuánto…带?/¿?的回归也做，不新增宽泛语义猜测。

## 2. 严格匹配不要删除未知字符后算另一道题

_zh_calc使用re.sub删除所有非数字/运算字符，实际“3乘4abc是多少”→3*4，“故事里3乘4是多少”也被执行；“3米加4米是多少”丢单位回答7。这不符合“不确定回原聊天”。

只替换受支持的操作词/数字形式/有限礼貌前缀，然后对整个残余表达式fullmatch；未知文字/单位运算/混合量纲未支持就None，不能删除。补上述三例非命中，同时保持既有23乘17等命中。中文数字二十三/十七若本批不支持，明确支持范围并安全回退，别宣称三语自然问句全覆盖。

## 3. 时刻、斤单位与语音答案

- “现在纽约几点”parse命中datetime，但format_answer只说date/weekday，没有小时分钟。req需区分time/date/weekday；time按指定时区返回时分，默认“现在几点”也应有精确模板或明确暂不支持。固定now_epoch测试时刻，不能只测日期字段有值。
- “一公斤是多少斤”payload把目标jin改kg却没有转回，实际格式化“1 kg”，不是2斤。保留目标单位信息并转换回正确数值/口语单位；或首版移除斤支持让它安全不命中，不声称已支持斤。
- 语音答案不要播“本地计算，没用模型猜”“服务器时钟”“Asia/Shanghai”这种内部细节。自然短答：“结果是391”“一米约39.37英寸”“北京时间今天是…星期…”。source/tz等结构化信息留日志/App元数据；倒计时含实际目标日期，必要时说明日历天数即可。正确性/来源可追溯不等于TTS要念实现术语。

## 4. 白名单必须依据真实连接，不用假属性冒充

_agent用agent_id/role_id/config agent_id，但目前本地/导出的connection源码无self.agent_id赋值，且测试FakeConn人工加了agent_id；缺失None当前直接放行（if agent is not None and …）。若role_id实际是设备MAC，反会拒绝兔子。请现场只读核实真实conn的可靠agent标识来源（返回字段名与安全值，不输出prompt/key）。缺字段不能声称per-agent白名单已验证。

优先用现役已有可靠agent字段，缺失/不在白名单时fail-closed。若manager只返回模型不返回agent标识，先说明这个接口事实与最小解决方案，不扩大到其它MAC、不默默把agent None当白名单通过。首试范围仍63:d4/rabbit_zh，en/es留后续；不改全177配置。补missing/unknown/MAC伪role_id及真实结构fixture测试。

## 5. 部署及真实保存路径清单补齐

_load_tools import patches.aitoy_calc/countdown/datetime，README部署只列router/hook两文件，漏三工具模块。列清实际五文件安装/只读挂载与模块间import，先在离线临时package复现**真实安装路径**导入，不靠sys.modules假工具蒙混。元文件 tools目录到patches目录安装如何保持sha要明确。

容器后续验证实际Message/TTSMessageDTO/SentenceType/ContentType/store_tts_text签名（可以用隔离的fake conn/queue，不让真实TTS worker消费合成请求），避免真实调用才发现字段不兼容。dialogue.put目前只证明内存历史更新，不等于App落库已可见；实际中文试用后按MAC/session查chat_history user/assistant记录与audio_id/记忆影响，届时再写App可见。

部分发送后异常不能返回False让主链再次生成回答/重复user历史。解析或工具调用尚未产生副作用时可回退，已发STT/历史/TTS后需保持已处理并记录失败；补故障注入测试防双回答。

## 交付

仅修候选，修后回传最小diff、支持表（含ASR标点）、新增上述有意义的回归、完整SHA与五模块部署清单。不要新增新闻/词典/音乐、不要付费测试、不要部署/重启/写DB。关闭态与仅单板中文试用范围保持，Codex审过就给部署启用单；不再扩大功能范围。本轮原有49/18通过结果保留，不将未接入归为已通过用户端。
