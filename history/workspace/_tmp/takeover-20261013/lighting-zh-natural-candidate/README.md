# 中文云灯控 · 自然表达小补丁候选（未部署）

状态：**候选**；未改现役、未重启、未部署、未调用付费 API、未合并 B 本地工具路由。

## 1. 缺口与目标

现役会话 `d49900ab-9…`（实测）里整句「把灯调成蓝色」**未被路由**（无 MCP 调用，模型要求改说「蓝灯」）；
而短形「蓝灯 / 红灯 / 关灯」正常。本地复现确认：`parse_lighting_command("把灯调成蓝色", language="zh-CN")` 现役返回 **None**。
本候选只补**中文「明确灯对象 + 明确调色动作」的严格全句匹配**，不放宽成宽泛子串匹配，也不让 LLM 猜动作。

## 2. 改动（两处，+.py 候选共 +约 40 行）

| 位置 | 改动 |
|---|---|
| `parse_lighting_command` 前缀剥离 | `^(?:请|帮我|请帮我)` → `^(?:请帮我|请|帮我)+`（**最长优先**，支持"请帮我把灯调成蓝色"；此前"请帮我…"只被剥掉"请"） |
| 新增 `_match_zh_colour_sentence()`（模块级）+ 在 `_parse_language` 的 **zh 分支**调用 | 全句锚定 `(?:把|将)?(灯圈|灯光|灯带|小灯|灯)(的)?(颜色)?(调成|调为|调至|换成|换为|变成|变作|设为|设成|改成|改为|切换成|切换为|调|变)(红|绿|蓝|黄|紫|白)(色|灯)?`；命中返回 `{"action":"static","color":<en>}` |

**约束落实**：仅 zh 分支生效（en/es 行为不变）；全句锚定（复合句不处理）；显式**否定/引述/假设/疑问**标记
（不 别 甭 没 勿 无需 不用 不要 不想 · 说 问 · 如果 假如 要是 · 会怎样 怎么样 · 吗 ？ ?）一律拒绝；
对象必须是灯（"把音乐换成蓝色"不匹配）；**不动**热词条数、效果/亮度/速度逻辑、板端词表与 19 个动作、增益/阈值。

## 3. 离线验证（15 项 15 PASS）

`@
A_new_forms_x6colors_24cases        PASS   4 种句式 × 6 色 = 24 条全部 static 命中
A2_current_version_all_None         PASS   同样 24 条在**现役**版本全部 None（证明是补缺口）
B_politeness_prefixes               PASS   请/帮我/请帮我 + 新句式
C_zh_short_commands_unchanged       PASS   21 条中文短口令新旧完全一致
C2_zh_context_colour / C3_zh_brightness_regression  PASS   （in_context「蓝色」、亮度 50 / 30%）
D_en_short_commands_unchanged       PASS   16 条英文短口令新旧一致
D2_en_brightness_regression         PASS   light brightness 60
E_language_isolation                PASS   错语言 6 例（zh↔en↔es）全部 None 且与现役一致
F_reject_negation_quote_hypothesis  PASS   否定/引述/假设/闲聊/非灯对象/复合句 11 例全拒
G_ordinary_chat_not_hijacked        PASS   礼物问候/天气/继续讲/讲故事/你好/叫名 全不劫持
H_hotwords_unchanged / H2_groups_unchanged  PASS  热词 zh 20 + en 20 与词表逐字不变
I_zh_table_no_latin / I2_en_table_no_cjk    PASS  语言隔离
SUMMARY: 15 checks, 0 FAIL
`@

**既有门禁重跑**（在本地仓库副本上：基线 → 候选临时替换 → 还原并核对 sha）：
- `tools/check-lighting-phrases.py`：基线 **rc=0 OK**；候选 **rc=0 OK**（"board / local / cloud (en+zh, language-isolated) lighting phrase tables agree"）。
- `tools/check-release-150.py`：基线 **rc=1**（`mummy-es: pack file count 17 != 21`）——**本机基线即失败**，与本次改动无关（本批未碰 reply-limit / 资源包）；候选下同样 rc=1，**无回归**。
- 本地仓库 `xiaozhi-server/patches/aitoy_lighting.py` 临时替换前后 sha 均为 `9f1d194f976f292db62bf0df69edac287c8dd78f6d11503c6c42fa3af67f0708`（与**现役云端**一致），已还原。

## 4. 现场部署 / 回滚（待 Codex 单独发单；本批不做）

`@bash
# 部署（仅云端 Python，无固件重编、无 24 档构建）
sudo cp -a /opt/xiaozhi/patches/aitoy_lighting.py /opt/xiaozhi/backup/aitoy_lighting.py.bak-$(date +%Y%m%d-%H%M%S)
sudo install -m 644 -o root -g root aitoy_lighting.py.CANDIDATE /opt/xiaozhi/patches/aitoy_lighting.py
cd /opt/xiaozhi && sudo docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server
# 验证：宿主==容器 sha；短口令与闲聊回归探针（不发真实语音）
# 回滚：还原备份文件（sha 9f1d194f…）→ 同样仅重建 voice
`@

## 5. 验证层次

| 层 | 状态 |
|---|---|
| ① 离线正确（24 新例 + 全量回归 + 门禁） | ✅ 本批完成 |
| ② 云端路由命中（真实问句） | ❌ 未做（需部署后一句定向复测） |
| ③ 三语答复 / ④ 板端物理现象 | ❌ 本批未做（不需重跑整套付费压测） |

英文/西语仅只读备料；**不切 agent、不烧板**。

## 6. 最终哈希（LF 行尾；sha256sum -c SHA256SUMS.txt 可校验）

| 文件 | 字节 | SHA256 |
|---|---|---|
| aitoy_lighting.py.CURRENT | 22202 | 9f1d194f976f292db62bf0df69edac287c8dd78f6d11503c6c42fa3af67f0708 |
| aitoy_lighting.py.CANDIDATE | 24030 | 8f6be13eec4d5179ca8aec32ce7d4da1ce74ee8d02d71f83ff3799b5e8c678ef |
| diff-aitoy_lighting.patch | 3230 | e72712167e9f5cb89ce0e9b7f90486fd317103e16a82db312359cb86d2b50ebc |
| selftest_lighting_zh.py | 7174 | 3b5908c65e7f3830d960f145db7d1b3264f9e69b5d2aadbbb2ebd21dc75f71cc |
| build_candidate.py | 3724 | 58a395892770bc505462b037737964704dd9fc405fc4dd744782e6e86c36d20b |

> 说明：候选文件强制 **LF** 行尾（与现役 Linux 侧一致）。在 Windows 上写文件必须显式用 LF
（Python: open(path, mode=chr(119), encoding=chr(117)+chr(116)+chr(102)+chr(45)+chr(56), newline=chr(10))），否则 CRLF 会让字节级 sha
与本文档不一致 —— 本候选第一版即踩过该坑，已修正并复验 file sha == 字符串 sha。
