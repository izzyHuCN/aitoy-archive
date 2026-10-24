# 音乐唤醒误劫持修复（round7）部署报告

- 日期：2026-10-14（部署时间 14:18:08 +08）
- 触发：用户紧急叫停音乐试听 —— 只叫唤醒词「圣诞兔子」被当作圣诞点播并真的放歌（m02790）
- 现役模块：\`/opt/xiaozhi/patches/aitoy_music_route.py\` = 104869 B / sha256 \`6eeed7bc5190b0f06dd55d7f5c7af750d205c8f281220b8ba896f00444e75807\`
- 结论：**已修复并上线**（单文件原地替换、仅重建 voice、hook/compose 未动）；针对性回归 + 旧套件全绿；容器内真 parse 矩阵 bad=0；只读复核全绿。真机「叫名→问候」复测由用户执行。

## 1 现象与根因

板端日志（zh-music-first-live.log）：8293650ms 本地 command1 \`sheng dan tu zi\` prob0.124427 放行 → WS 连接 session a0496f93-f8ce-4b3d-9be3-d73d2933cefa → 8293880ms 唤醒词 detected → 8293920ms 上屏输入「圣诞兔子」→ **8294450ms 音乐引导语** → 8309460ms input enable=false → 8336260ms 恢复 listening。

根因（代码级，非 ASR 错听、非 Jamendo 故障）：旧 \`parse_request()\` 的判句是

\`\`\`
music_intent = ("音乐" in raw or "歌" in raw or "曲子" in raw) or bool(mood) or bool(genre)
if music_intent and (any(verb in raw for verb in PLAY_VERBS) or "音乐" in raw or bool(mood) or bool(genre)):
    return {"kind": "play", ...}
\`\`\`

即 **只要句子里出现情绪/曲风标签就成立**（\`bool(mood)\` / \`bool(genre)\` 各自即可），不需要任何点播动作或音乐名词。唤醒词「圣诞兔子」含「圣诞」⇒ \`genre="圣诞"\` ⇒ 被判成点播，逐字复现为 \`{"kind":"play","genre":"圣诞"}\`，且它在路由顺序里位于 \`handle_user_intent\` **之前**，于是把唤醒问候整个吃掉。同一缺陷也让「我喜欢爵士」「我有点愤怒」这类普通陈述被当作点播执行。

## 2 修法（round7，4 个 hunk / +112 −55 行为净额的一部分）

契约收紧为 **「明确的点播句式」+「明确的点播对象」同时成立** 才 play，方向故意偏保守：漏报（不命中 → 交回正常聊天）是安全的，误抢是 bug。

- 新增守卫常量：\`MUSIC_NOUNS\`（音乐/歌曲/歌/曲子/曲）、\`MUSIC_NOUN_MASKS\`（音乐会/音乐节/音乐课/音乐学院/音乐厅，先屏蔽再判名词）、\`PLAY_IMPERATIVE_RE\`（祈使/请求，可带 ≤3 层礼貌前缀「请/麻烦/能否/可以/能/帮我/给我/你/您/我」）、\`PLAY_DESIRE_VERB_RE\`（我想听/我要放…）、\`PLAY_DESIRE_RE\`（我想/我要 + 音乐名词）、\`SPECULATIVE_MARKERS\`（如果/假如/要是/…会怎样/会不会）、\`QUOTED_SPEECH_RE\`（他说/妈妈说/老师说…）、\`MUSIC_TALK_MARKERS\`（知道/叫什么/名字/歌词/谁唱/介绍/什么意思/好不好听）、\`NEXT_MUSIC_ONLY\` + \`NEXT_CUE_RE\`、\`TAIL_PARTICLES\`（吧呗啊呀哪哦呢嘛，最多剥两层）。
- 新判句函数：\`_is_play_request(raw, mood, genre)\`（先要求 mood/genre/音乐名词之一，再一票否决假设、转述、音乐讨论，最后三种句式之一命中才 True）、\`_is_next_request(raw)\`（不再裸子串：整句/结尾命中、音乐专用说法、或「换曲提示词 + 音乐名词」）、\`_is_stop_request(raw)\`（先剥尾部语气词，其余语义与 round4/5 一致）。
- \`PLAY_VERBS\` 常量保留（旧测试与排障引用），但**不再用于裸子串判句**；\`parse_request\` 主流程改为先 stop、再 next、再否定词，然后 \`if not _is_play_request(...): return None\`。
- 明确否定仍是合法 stop：「不要放了」→ stop；「不要停止播放音乐」「别停」→ None（不误停）。

## 3 测试证据（本地顺序执行，零网络）

| 套件 | 结果 |
| --- | --- |
| \`selftest_music_intent.py\`（唤醒/聊天/标签/假设/转述/否定 契约） | **INTENT PASS 148/148** |
| \`integration_starttochat_music.py\`（真实 startToChat 入口顺序 + 唤醒负例 + 正例全链路） | **INTEGRATION_MUSIC PASS 85/85** |
| \`selftest_music.py\`（旧套件，round5 冻结） | **SELFTEST PASS 263/263** |
| \`test_music_round4.py\`（并发热路径） | **ROUND4 PASS 72/72** |
| \`review_concurrent_claim_repro_codex.py\` | REPRO_OK（\`stt_order=['NEW'] old_overwrote_new_sid=False\`） |
| \`check_logger_placeholders.py\`（AST 静态体检） | **LOGGER_CHECK PASS 6/6**（32 个 logger 调用、无 %s/%r/%d、\`{}\` 个数==位置参数、异常文本均 \`redact()\`） |

集成测试的关键断言：唤醒负例（圣诞兔子 / 圣诞兔子。/ 圣诞兔子！/ 圣诞兔子讲一个故事 / 圣诞兔子唱首歌）五条 × 五项 —— music=False、零 state/HTTP/下载/台账/目录、零音乐 DTO、主链继续（intent=1 stt=1 chat=1）、路由顺序 lighting→local_route→news→city_weather→music→intent；12 条聊天负例同断言；正例「放一首圣诞音乐」产出完整 DTO 顺序 FIRST/ACTION→MIDDLE/TEXT→MIDDLE/FILE→LAST/ACTION、wav 24000Hz 单声道 ≤30s、台账 1 行 genre=圣诞 delivered=True、raw mp3 已删。**反向对照：部署前基线在同一句「圣诞兔子」上仍 music=True 并产出完整音乐 DTO + 台账** —— 劫持在测试中实锤，修复在同一测试下消失。

## 4 部署与只读复核

- 前置闸门：候选 sha/大小匹配、现役模块==2754affa…、hook==45652540…、compose==776bb676…、.env==12bfa0fc…、硬空闲门（\`ss\` 800x 已建立 0、近 2 分钟无业务日志、load 0.02、health=healthy）。
- 备份（唯一）：\`/opt/xiaozhi/backup/music-intent7-20261014-141806/\` —— \`aitoy_music_route.py.before-intent7\`（2754affa… / 95274 B）、\`receiveAudioHandle.py.before\`、\`docker-compose.cloud.yml.before\`、\`env.before\`（12bfa0fc… / 587 B）、\`logs-voice-before-recreate.txt\`（28636 B）、\`BACKUP-SHA256.txt\`；目录 700、文件 600。
- 写入方式：**原地 \`cat >\` 覆盖**，inode 130935 前后不变 ⇒ 单文件 bind mount 仍指向该文件（不重建挂载、不动 compose）；mode 644 root:root。
- 重建：只 \`up -d --force-recreate --no-deps xiaozhi-esp32-server\`；voice StartedAt 2026-10-14T06:18:08Z、RestartCount=0、healthy；db/redis Up 3 days、web Up 20 hours（未重建）。
- 复核：宿主 sha == 容器 sha == 6eeed7bc…；hook 45652540… 未变；compose 776bb676… 未变；开关 AITOY_MUSIC=1、AGENT=ag_rabbit_r26_zh、LICENSE_ALLOW=by,by-sa、DIR/LEDGER 原值、JAMENDO_KEY_LEN=8（仅报长度）；healthz 8000=200 / 8002=200 / 8002/ota/=200 / 8003=404；TRACEBACK_LINES=0、ERROR_LINES=0、MUSIC_LOG_LINES=0。
- 邻居模块 sha 全部未变：news 74a58446…、weather d29a05b5…、lighting 8f6be13e…、local_route 8bb75f43…、reply_limit 101ad4ce…。
- 数据面**保留不清**：\`data/aitoy_music/621b2821694b40ef96d29530792b9566.wav\`（1440330 B，13:58 那次劫持交付的音频）+ 台账 1 行（We Wish You a Merry Christmas / by-sa / offset 35）—— 作为事故证据与署名账目留档。
- 部署后容器内真 parse 矩阵（零网络）：**PARSE_CHECK PASS bad=0**，HOOK_BINDING_OK True（真绑定，非 fallback 分支）；20 条负例全 None、12 条正例全 play、5 条 next、5 条 stop、3 条 None；仅 1 条边界见 §6。

## 5 回滚

1. 还原现役模块：把 \`music-intent7-20261014-141806/aitoy_music_route.py.before-intent7\`（2754affa…）原地写回 \`/opt/xiaozhi/patches/aitoy_music_route.py\`（保持 inode），再只重建 voice，复核宿主==容器 sha = 2754affa…。
2. 若要连开关一起软关：改 \`/opt/xiaozhi/.env\` 的 \`AITOY_MUSIC=0\` 后只重建 voice（**改开关必须重建才生效**）；不动数据库/ASR/成本护栏/录音开关/绑定。
3. 回滚后保留本次事故与试听证据、以及音乐署名账本，**不清账本**；新增模块留档，撤挂载后才移除。

## 6 已知边界与未验证项

- 保守边界：唤醒词与点播同句「圣诞兔子，播放音乐」→ 不命中（交回聊天）。漏报优先于误抢，是否放行需要用户决定（可做成「剥掉前置角色词后再判句式」的后续小改）。
- 播放期间说「停止播放」的收音/打断**仍未实测**（板端 cloud=0/local=0/input=false 已实证）⇒ 单列待验证，属已知固件能力缺口，不能据离线模块断言必然听见。
- 「再叫没反应」的云侧形态：会话已开、ASR 已连（05:58:47），随后 05:59:26 \`ASR服务返回错误: Timed out waiting for the next audio packet\` ⇒ **云端没收到音频包**；需要板侧串口日志（input 状态/收音）才能分层定责，云侧无更多可查。
- 空页范围（round6）与日志脱敏已并入本候选；round6 的**独立 range 专项测试（空页弱观察/撤销/许可过滤/日志脱敏）尚未写**，待补。
- 首轮真机试听（≤2 首、每首 ≤3 次 API 页查询）已按 m02790 暂停，等唤醒复测通过后再议。

## 7 下一步

1. 用户侧：Codex 开串口后先只叫一次名字看是否正常问候（本轮不点歌）；确认问候恢复后，再单独说一句显式点播（如「放一首圣诞音乐」或「我想听点轻快的音乐」）。
2. 我侧待办：补 round6 range/脱敏独立测试并交付；试听通过后按既定顺序短审天气第五轮 / 新闻第五轮候选（保留不部署）。
3. 语音打断与「叫名窗口」继续单列，不与本轮修复混谈。
