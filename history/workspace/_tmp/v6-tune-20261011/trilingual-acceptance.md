# 三语验收记录（63:d4 / gnome_r10）

## en 阶段（2026-10-12 晚，用户"完美通过"）

- 固件：lamp-en-r6.bin（SHA 62d89258…）@0x20000 + gnome_r10-en 资源包（PACK_FLASHED）；启动日志：`christmas gnome` / mn7_en / revision=5 / idle。
- 云端绑定：ag_gnome_r10_en（harness 改，回读确认；回滚行在案）。
- 本次同步：**灯光路由批次上云**（aitoy_lighting.py 新增 + receiveAudioHandle/REDACTED/connection.py 合入；sha256 全对；9ak/9al 可回滚）。
- 实测（全部通过）：
  - 唤醒 "Christmas Gnome" 一次命中；云端英文人设聊天天流利；
  - **云端会话口令** Red light / Blue light / Lights off / Lights on 全部**静默执行**（板侧日志 >> 后无闲聊 TTS；session 62db4efe…）；
  - 普通聊天不受路由影响；待机本地口令 lights on/off 执行（看灯变化确认）；
  - 中文反例"开灯"无响应（语言隔离）；"very long story" 长回复按句收尾。
- 链路：MiFi（MIFI-37FA）下连接 240-450ms、回合 ~1.1s、无卡段。

## es 阶段（2026-10-13 凌晨通过 ✓）

- 云端绑定 ag_gnome_r10_es（harness 改，回读确认）；es 资源包烧录 ✓（固件不换，复用 en 固件/英文唤醒词与口令）。
- 实测通过（用户"所有都通过"）：唤醒→西语应答（Gnomo de Navidad）；Red light / Green light / Lights off 三条**云端静默执行**；西语闲聊正常；**触摸语音西语**（用户确认，es 包离线链）；本地口令同 en。
- 注意事项（归档）：
  1. Qwen ASR **结构性偏慢**（文件式路径，+0.5~1s；正确性优先保留——Doubao 的西语识别劣化"Minnies/Gucci"，不可换）；
  2. **"喊太大声 → 峰值削顶 → 识别归零"**再次实锤（场记为现场纪律第 7 条）；
  3. 期间一次"没反应"= Qwen 额度满被护栏拒（harness 抬至 40M 后恢复；0 点 expo 档覆盖）。
- es 并发（3 台同时只 1 台正常）→ 0 点后探针盒复核（轮 1 收尾后串行）。
- 云端灯光路由批次已上（见下），**es 的"云端口令"即由该批次承载** ✓。

## 后续预告

- es 通过 = 三语全清 → 用户下令"**大批量上云**"（全角色 + 发光款灯圈；harness 执行）→ 上云后再全面排查（用户要求两轮万无一失）。
