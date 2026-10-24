# 本地工具 B 路由候选 v2（离线，默认关闭，未部署）

状态：**候选 v2**（按 Codex 第二轮复审修完 5 条入口问题）；未部署、未重启、未写 DB、零付费调用。
基线对齐现役：录音 hook `e9fb72ea…`（观察点未被覆盖）、灯控 `8f6be13e…`（自然表达版）。

## 1. 本轮修的五条（对复审第 1–5 条）

| # | 复审问题 | v2 修法 | 回归 |
|---|---|---|---|
| 1 | 带问号不命中 | `normalize()` 先剥末尾 `。！!；;，,？?` 与西语开头 `¿¡`；**问句本来就是要执行的**，不再当"疑问语气"拦下；只保留真正的否定/引述/假设保护 | 四问句 × 有/无标点 → 映射完全一致；英 `what is …?` / 西 `¿cuánto es…?` 同样命中 |
| 2 | 删字符后算另一道题 | `_zh_calc` 只剥离有限礼貌前缀 + 替换受支持操作词，然后对**残余整体 fullmatch** `[0-9\.\+\-\*/\(\)\s]+`；未知文字/混合单位/叙事一律 None | `3乘4abc是多少`/`故事里3乘4是多少`/`3米加4米是多少` **全部 None**；`23乘17`、`(12+8)*3` 仍命中 |
| 3 | 无时分 / 斤算错 / 念实现术语 | datetime 加 `scope=time`（`现在几点`/`现在纽约几点`，播报含 **HH:MM**）；工具侧加 `jin`（1 kg = **2 斤**）；播报改口语（不念"本地计算/服务器时钟/时区代码"） | 固定 `now_epoch=1791901800` ⇒ 默认 `22:30`、纽约 `10:30`；`一公斤是多少斤 ⇒ 2 斤`；五条播报**均不含**内部术语 |
| 4 | 白名单可能被假属性绕过 | 没有可用 agent 标识时 **fail-closed**：必须由运维显式声明 `AITOY_LOCAL_ROUTE_AGENT`，未声明即**不命中**；与 MAC 相同的 `role_id` 视为"无标识"（本部署 `connection.py:965` 就是 `role_id=self.device_id`） | 属性白名单 ✓ / 属性非白名单 ✗ / 缺属性且无 env ✗ / `role_id==MAC` 无 env ✗ / env 声明 ✓ / env 非白名单 ✗ |
| 5 | 部署清单缺工具、假模块蒙混、双回答 | 见 §4 五模块清单；`selftest_install_path.py` 用**真实目录布局**导入（不注册任何假工具）；`_send_answer` 记录 `state["sent"]`，**已发 STT/历史/TTS 后再出错返回 True** | 安装路径导入 5/5 PASS；故障注入：发送前异常 → False（回聊天）、`store_tts_text` 失败 → **True 且 `sent=1 hist=2`（无重复回答/重复 user 历史）** |

## 2. 支持表（中文为准；**ASR 标点已含**）

| 用户怎么说（有无 。？! 都一样） | 抽出参数 | 播报 |
|---|---|---|
| 23乘17是多少 / (12+8)*3是多少 | expression=`23*17` | 结果是 391 |
| 一米是多少英寸 / 2公斤等于多少磅 | (1, m→in) / (2, kg→lb) | 1米约 39.37 英寸 |
| 一公斤是多少斤 | (1, kg→jin) | 1公斤约 2 斤 |
| 今天星期几 / 今天周几 | scope=weekday | 今天是 2026年10月13日，星期二 |
| 今天几号 / 今天什么日子 | scope=date | 今天是 2026年10月13日 |
| 现在几点 | scope=time（默认时区） | 现在 22:30 |
| 现在纽约几点 / 现在东京时间 | scope=time + tz | 纽约现在 10:30 |
| 离圣诞节还有几天 / 离2027年12月25日还有多少天 / 离12月25日还有几天 | christmas / 2027-12-25 / 12-25 | 离圣诞节（2026-12-25）还有 73 天 |

**明确不支持（安全不命中，绝不猜）**：多字中文数字（`二十三乘十七是多少`）、含未知文字（`3乘4abc是多少`）、叙事（`故事里3乘4是多少`）、混合量纲运算（`3米加4米是多少`）、否定（`我不想23乘17是多少`）、引述（`他说一米是多少英寸`）、假设（`如果把23乘17是多少`）、闲聊（`你有几个朋友`、`今天天气怎么样`）、灯控口令（`把灯调成蓝色`，由灯控路由先处理）。
英/西模板（`what is …` / `how many …` / `how many days until christmas` / `cuánto es …` / `qué día es hoy` / `cuántos días faltan para navidad`）**已写但本批不做真实验收**。

## 3. 测试（全部离线、零付费）

`@
selftest_local_tools.py   SUMMARY: 49 checks, 0 FAIL     （原 37 + 复审新增 12）
selftest_local_route.py   SUMMARY: 27 checks, 0 FAIL     （解析/标点/严格/时刻/斤/口语化/白名单 fail-closed/故障注入）
selftest_install_path.py  SUMMARY:  5 checks, 0 FAIL     （真实 patches/ 布局导入，无假工具模块）
`@

## 4. 部署清单（五模块；待 Codex 单独发单）

| 文件 | 来源 | 目标 |
|---|---|---|
| `aitoy_local_route.py` | `patches/aitoy_local_route.py` | `/opt/xiaozhi/patches/aitoy_local_route.py` |
| `aitoy_calc.py` | `tools/aitoy_calc.py` | `/opt/xiaozhi/patches/aitoy_calc.py` |
| `aitoy_datetime.py` | `tools/aitoy_datetime.py` | `/opt/xiaozhi/patches/aitoy_datetime.py` |
| `aitoy_countdown.py` | `tools/aitoy_countdown.py` | `/opt/xiaozhi/patches/aitoy_countdown.py` |
| `receiveAudioHandle.py` | `patches/receiveAudioHandle.py.CANDIDATE`（基于现役 `e9fb72ea…`） | `/opt/xiaozhi/patches/receiveAudioHandle.py` |

compose 只加四行 `:ro` 挂载（工具与路由；`receiveAudioHandle.py` 沿用现有挂载行，原地替换文件）：

`@yaml
      - ./patches/aitoy_local_route.py:/opt/xiaozhi-esp32-server/patches/aitoy_local_route.py:ro
      - ./patches/aitoy_calc.py:/opt/xiaozhi-esp32-server/patches/aitoy_calc.py:ro
      - ./patches/aitoy_datetime.py:/opt/xiaozhi-esp32-server/patches/aitoy_datetime.py:ro
      - ./patches/aitoy_countdown.py:/opt/xiaozhi-esp32-server/patches/aitoy_countdown.py:ro
`@

**sha 保持**：安装 = 逐字节复制（`install -m 644 -o root -g root`），因此 `tools/aitoy_calc.py` 的 sha **就是**部署后容器内 `/opt/xiaozhi-esp32-server/patches/aitoy_calc.py` 的 sha（`selftest_install_path.py` 已用 `shutil.copy2` 走同一路径验证导入）。
**默认关闭**：不设 `AITOY_LOCAL_ROUTE`（=0）即完全不生效；启用需同时设 `AITOY_LOCAL_ROUTE=1` 与 `AITOY_LOCAL_ROUTE_AGENT=ag_rabbit_r26_zh`（见 §5）。
**验证项（部署单里做，不在本批）**：容器内核对 `Message / TTSMessageDTO / SentenceType / ContentType / store_tts_text` 真实签名（用隔离的 fake conn/queue，不让真实 TTS worker 消费合成请求）。

## 5. 接口事实与最小方案（agent 白名单）

- **事实**：本部署 `core/connection.py` **没有** `self.agent_id` 赋值；`connection.py:965` 的 `role_id=self.device_id` 就是**设备 MAC**；
  manager 侧只经 `POST /config/agent-models` 返回"模型/私有配置"，**连接对象上没有可靠的 agent 标识字段**。
- **因此**：v2 采取 fail-closed —— 有真实 agent 字段才用字段；没有就必须由运维**显式声明** `AITOY_LOCAL_ROUTE_AGENT`（未声明 ⇒ 不命中），
  `role_id` 等于 MAC 的一律视为无标识（不会把 MAC 当成 agent，也不会因为它是 MAC 而拒绝兔子）。
- **最小方案（供 Codex 判断，本批未实施）**：(a) 若 manager 返回体含 agent 标识，可在 `connection.py` 加一行把它挂到 `self` 上（1 行改动，但需要先确认返回键名，且本批不改 connection）；
  (b) 或者接受"单设备 MAC + 运维显式声明 agent"作为首试范围（当前实现），后续要做 per-agent 再补 (a)。
- **首试范围不变**：`63:d4` / `rabbit_r26_zh`；en/es 留后续；**不改全 177 配置**。

## 6. 未做（不标通过）

1. 真实用户问句命中率（部署后单轮复测四句）；2. 英/西语真实验收；3. 容器内发送路径与 App 落库可见性（`dialogue.put` 只证明内存历史，**不等于 App 可见**；试用后按 MAC/session 查 `chat_history` user/assistant 与 audio_id/记忆影响再写结论）；
4. 新闻 RSS / Jamendo（不新增）；5. 成本口径：命中不进 LLM（省一次 token 调用）但仍有一次 TTS 合成，150 字上限与护栏不变，未命中与原路径完全一致。


## Codex最后复审补正

中文单位数值改为显式一至十映射（两=2），避免三以后偏移；已发STT但被新回合替代时视为旧回合已处理，防双回答。独立新增11个数字映射与1个回合替代用例通过；原49+27+安装5项复跑全部通过。route最终sha以重新生成的SHA256SUMS为准。
