# 触发链更正（2026-10-13，现役云端只读核实）

## 结论：本部署里工具 schema 根本没被送给 LLM

| 事实 | 文件:行 | 含义 |
|---|---|---|
| 默认 `load_function_plugin = False`、`intent_type = "nointent"` | core/connection.py:182-183 | 初始即"不加载插件" |
| `_initialize_intent()` 仅当 intent_type 为 function_call / intent_llm 才置 True | core/connection.py:1002-1009 | nointent 不加载 |
| `if intent_type == "nointent": return` | core/connection.py:1017-1018 | nointent 连工具初始化都跳过 |
| 私有配置仅当 `model_intent != "Intent_nointent"` 才 auto_import_modules | core/connection.py:879-882 | 插件模块都不导入 |
| `functions = None`；仅 function_call 且有 func_handler 时才取 `func_handler.get_functions()` | core/connection.py:1101-1106 | nointent ⇒ functions 恒为 None |
| 仅 function_call 且 functions 非空才走 `response_with_functions`；否则 `llm.response` 并在 nointent 下套 `guard_lighting_chat_messages()` | core/connection.py:1134-1152 | nointent ⇒ 普通 chat，无工具 |
| `NoToolConfirmationGuard` 仅在 nointent 挂上 | core/connection.py:1163 | 灯圈确认守卫是 nointent 专属 |
| 试验兔子与对照 agent 的 `intent_model_id` 都是 `Intent_nointent` | DB ai_agent（只读） | 两者都拿不到工具 schema |

**更正**：`nointent.detect_intent()` 恒定返回 continue_chat 只说明"本地不做意图匹配"，
不能推出"工具交由 LLM function-call 决定"——该 intent 下 functions 为 None，LLM 没收到任何工具 schema。
此前"注册 ≠ 会调用，但会交给 LLM 选"属错误外推，已在 free-tools-recon/README.md §3 就地更正。

## 现役能工作的两条特殊路径（不能外推）

1. **天气**：prompt 注入 —— core/utils/prompt_manager.py:166 `_get_weather_info()`（带缓存）在 :232 被调用，条件是模板含 weather_info；另有一个 function-call 注册（nointent 下不生效）。
2. **灯圈**：显式路由 —— patches/receiveAudioHandle.py:26 导入 `route_lighting_command`，:73 `startToChat()` 先 `invalidate_lighting_reply(conn)`；配合 connection.py:1163 的守卫。这是"文本进 LLM 之前就被本地规则截获"的现成范式，方案 B 复用它。

## 方案 A：仅试验兔子启用现成 function_call + 新工具白名单

- **DB diff（需批准；本轮绝不动库）**：ai_agent.intent_model_id 由 Intent_nointent 改为 Intent_function_call，只对 ag_rabbit_r26_zh 一行。
- **代码 diff（必需）**：注册表是全局的（plugins_func/register.py:80/89），启用 function_call 后 `func_handler.get_functions()` 会返回全部已注册工具（含 call_device / change_role / hass_*），
  故必须在取函数处加白名单，只放 aitoy_calc / aitoy_datetime / aitoy_countdown（可含 get_lunar）。
- **连带影响**：connection.py:1163 的守卫只在 nointent 生效 ⇒ 灯圈确认行为会变；每轮多注入工具 schema（token/延迟上升；150 字与成本护栏仍在）。
- **回滚**：DB 改回 Intent_nointent + 撤白名单补丁。

## 方案 B：保留 nointent，严格匹配的定向本地路由（建议先做）

- **落点（最小）**：新增 patches/aitoy_local_route.py（中/英/西关键词与正则严格匹配 + 三工具调用）；
  在 patches/receiveAudioHandle.py::startToChat() 进 LLM 之前插一行 `route_local_tool(conn, text)`；返回 None = 不拦截，原样走 LLM。
- **命中后**：本地算出结构化结果，交给现有人设/护栏生成 ≤150 字短答复（或直接组装文案），TTS 通道不变。
- **优点**：不改 intent、不给 LLM 任何工具 schema（token/成本不变）、可精确限流、误判可控、一行开关回滚。
- **风险**：命中率取决于规则（漏判 → LLM 心算；误判 → 把聊天当计算题）；需三语关键词表 + 数值/单位解析。

**建议**：先 B 收集真实问句命中率（离线日志即可），再决定是否上 A。
