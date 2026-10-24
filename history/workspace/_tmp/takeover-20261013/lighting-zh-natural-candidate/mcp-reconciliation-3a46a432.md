# 中文长句短复测 · 云侧对账（会话 3a46a432-7e1a-4814-8fa7-d298a65ba2ad）

来源：云端 voice 容器日志（只读导出，2026-10-13 23:16:45–23:17:15）；物理灯色与串口时间轴由 Codex/用户提供。
本文件不含密钥与完整人设 prompt；**未重跑该轮**。

| 云侧时刻 | ① STT（ASR final） | ② MCP 参数与回执 | ③ 结果 |
|---|---|---|---|
| 23:16:55 | 「把灯调成蓝色。」 | `self.light_ring.set {'action':'static','color':'blue'}` → `[aitoy lighting] device confirmed {'action':'static','color':'blue'}` | 物理蓝；命令段**无闲聊 TTS** |
| 23:17:01 | 「把灯调成红色。」 | `{'action':'static','color':'red'}` → confirmed red | 物理红；无闲聊 TTS |
| 23:17:08 | 「请帮我把灯圈调成蓝色。」（礼貌前缀 + 灯圈对象） | `{'action':'static','color':'blue'}` → confirmed blue | 物理蓝；无闲聊 TTS |
| 23:17:12 | 「关灯。」 | `{'action':'off'}` → confirmed off | 熄灭 |
| 23:17:14 | 「你最喜欢什么礼物啊？」 | 无 MCP | 23:17:15 正常角色回答 |

**结论**：短复测**通过** —— 两条目标长句（含「请帮我把灯圈…」礼貌形）从 **STT → 路由 → MCP 参数 → device confirmed** 全链命中，
命令段无成功闲聊播报，普通聊天未被劫持；与 Codex 串口时间轴（14124070/14130060/14137180/14141040/14143500 ms）逐条对应。
现役 `aitoy_lighting.py` = `8f6be13e…`（本地源码同值），录音 hook `e9fb72ea…`、采集关闭态均未变。
