# 控制语音中文化批次（2026-10-12）

目标（用户 2026-10-11 路线图）："控制语音做成中文版"。本批次完成离线全部改动与验证，
线上生效 = 本地容器重建（随手完成）+ 板子烧 r5；**用户实测前不标通过**。

## 改动清单（5 个文件）

1. `xiaozhi-server/patches/aitoy_lighting.py`
   - `LIGHT_GROUPS` 拆分为 en/zh 双表（en=67 / zh=52 词形，合计 119 = 拆分前总数，零丢失）；
   - `parse_lighting_command(text, in_context, language=None)`：None=不限（探针/单测）；
     en/es→英文表、zh/cn→中文表；语言不匹配一律 None（回落普通聊天，防跨语言劫持）；
   - `guard_lighting_chat_messages()` 约束文案按语言（zh 用"开灯、蓝灯、关灯"示例）；
   - `hotwords_for(language)` + `session_hotwords(conn)`（热词单一真源，连接容错）；
   - `route_lighting_command()` 传 `_language(conn)`。
2. `xiaozhi-server/patches/REDACTED.py`：`_lighting_context` 由 bool 改为
   "本会话热词元组或 None"，`construct_request` 按语言下发 corpus 热词。
3. `xiaozhi-server/patches/aitoy_reply_limit.py`：`REPLY_CHARACTER_LIMIT` 500 → **150**（用户拍板）。
4. `esp-spot/.../main/audio/wake_words/custom_wake_word.cc`：
   - `InstallLightingCommands()` 支持 cn：中文 14 条灯光 + 6 条效果（与云端 zh 表逐条对齐，
     三段式回退保护原样保留）；en 原表不变；其他语言不装本地表；
   - `FeedProcessed` 门槛放开到 en/cn；日志 `revision=5`。
5. `tools/check-lighting-phrases.py`：解析 LIGHT_GROUPS 双表；新增语言隔离断言
   （en 表禁 CJK、zh 表禁拉丁、双语动作集一致）；本地口令按语言对照云端同语言表。

## 验证结果（全绿）

- 离线测试：test_lighting 23 项 / test_reply_limit 2 / test_asr_lighting_context 2 /
  test_cost_guard 5 / test_cost_guard_provider 4 —— 全 OK；
- 门禁 `check-lighting-phrases.py`：OK（local phrases 21→41：英文 20 + 中文 20 + pads 1）；
- CN 试验固件（含中文词表）：`lamp-cn-r5-zhwords.bin` 2,338,576 B，
  SHA256 `0b8c037880cc361c035cc3e48858e0c3b2c5b5631dab3c41708a144863e4779c`，
  二进制内含"开灯/关灯/交替闪烁/分区双色/灯圈自动模式"+ `revision=5`（全 PASS）。

## 板侧中文口令测试单（烧 r5 后待用户实测）

本地离线（断网可用，21 条中的中文 20 条）：
开灯 / 打开灯圈 / 关灯 / 红灯 / 绿灯 / 蓝灯 / 黄灯 / 紫灯 / 白灯 /
亮一点 / 暗一点 / 呼吸灯 / 颜色轮换 / 灯圈自动模式 /
交替闪烁 / 流水灯 / 心跳灯 / 爆闪 / 彩虹呼吸 / 分区双色

语言隔离反例（应**不**控灯、走普通聊天）：
- 中文板上说 "lights on"（英文应被中文表拒绝）；
- （对照）英文用途时中文口令同理被拒。

## 待办 / 状态

- [x] 本地容器重建（2026-10-12，容器内实跑验证：reply_limit=150、zh/en 隔离四断言全对）
- [x] 板子烧 r5（COM10 / 63:d4）+ 启动日志核对（revision=5、"Shared AFE commands: 14 lighting + pads + effects"；`圣诞小矮人`/mn7_cn/idle 均正常）
- [x] **r5 用户实测暴露两个问题**：① 云端对话哑 = 电脑内网 IP 由 192.168.0.111 变为 10.105.193.17（原网络整体消失，板子固件写死 111）；② 语音指令哑 = 板侧中文表误用汉字，ESP-SR MultiNet 中文命令词必须用拼音（资源包 index.json 格式铁证）
- [x] **r6 拼音修正版**：中文表改拼音（行尾汉字注释，门禁依赖此格式与云端 zh 表对照）；`lamp-cn-r6-pinyin.bin` 2,338,640 B，SHA256 `5e1a15e96afb6f70547742503308c313643c1dda9aadf6ec45681f24f56d7397`；二进制验证：20 条拼音全在、汉字残留零、门禁全绿
- [ ] 待用户确认网络（回 192.168.0.x 或改用 10.105.193.x）→ 决定 r6 的 `AITOY_TRIAL_WS_URL` 值（如需，改 build-cn-trial2.bat 后增量重编 ~3 分钟）
- [ ] 烧 r6（写前 verify r5 → 写 → verify → 启动日志）→ 用户实测中文口令（本地离线 + 云端）+ 语言隔离反例（"lights on" 不控灯）
- [ ] 实测通过后：写 NOTES/STATUS；云端同步批次（随迁移后更新）；**建议路由器给电脑做 DHCP 固定绑定防 IP 再变**

## 2026-10-12 现场录制分析（live-issue-capture.log，175 行）

- 用户 r6 首次实测：板子刚复位后头一两分钟"卡"（首次建链冷路径 + 电脑刚切回 WiFi 收敛 + 启动期 OTA 重试占 TCP）；重试后正常。
- 录制窗口（恢复后）全绿：云端十多个回合往返 1.2–4 秒、状态机干净；**正常基线已存档**。
- **云端中文灯光路由实测工作**（会话内口令"关灯/红灯/蓝灯/交替闪烁/爆闪/彩虹呼吸"被静默执行，符合"成功不播报"设计）。
- ASR 误听样本（优化项）："亮一点"→"亮一"（漏字、热词表未含该词）；"红灯"→"闯红灯"（被当聊天）。→ 云端 zh 热词表扩充候选。
- **待补验证**：待机（不进会话）直接说"开灯/红灯/关灯"（本地离线词表 r6 拼音版）+"lights on" 反例。
- 待确认：用户充值是否到账 / harness 是否在跑真实验收（TTS 并发 10 为账号级，云端 10 路会挤压本地）。

## 2026-10-12 收尾验收（用户："完美"）

本地离线 20 条（待机直说）、云端会话 2-3 条、"lights on" 反例（待机不响应）——三组全部通过。
**"控制语音中文化"批次正式收尾**：光圈工作结束，下一个阶段 = 云端对话优化（清单见对话记录）；本批次云端同步随后续云端批次执行；推广 149 套未做。
