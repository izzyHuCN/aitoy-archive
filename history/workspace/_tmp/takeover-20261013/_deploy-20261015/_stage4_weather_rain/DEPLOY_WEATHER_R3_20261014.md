# 天气修复③ 部署报告（2026-10-14 11:32 UTC+8）

授权：用户 m01414 明示批准单文件部署（Codex 已独立重跑 105/105、18/18 并通过 40 条 SHA 核对）。
范围：仅安装 /opt/xiaozhi/patches/aitoy_city_weather.py。hook / docker-compose.cloud.yml / 新闻模块 / 灯控 / audio_capture / ASR / 录音关闭态 / caps 账本 / 设备绑定 全部不改。

## 1. 部署前只读门（11:31:30）
- established :8000 = 0；近 3 分钟唤醒/识别 = 0（无活动会话，不打断用户）
- 宿主 + 容器天气模块 sha = 13fae9c1197d8544de4243fa7f7c6f0201a28c00b6855cba5ba4eb6bbef9eb28
- news 74a58446… / hook ffc624e0… / compose 233ca922…；4 容器 healthy；AITOY env 13 条；录音相关 env 0；healthz 8000/8002 = 200

## 2. 备份（唯一备份目录，可整目录回滚）
/opt/xiaozhi/backup/weather-rain-20261014-113204/
- aitoy_city_weather.py.before = 13fae9c1…（46723 B）
- receiveAudioHandle.py.before = ffc624e0…（未改动，随包留证）
- docker-compose.cloud.yml.before = 233ca922…（未改动，随包留证）
- voice-pre-recreate.log.gz sha256 = 2b5f485a769d0e2c42db17e5912899e91b436d60cc93fd7f83e18ba237e6b847
- SHA256SUMS.txt（内部一致）

## 3. 安装结果（EXIT=0）
- 安装后 /opt/xiaozhi/patches/aitoy_city_weather.py = d29a05b5e6ff650bc67eacfea000604f7b63e69e6126a07f60cebf8a5777c535（48694 B，CR 0，root:root 644）
- 与候选包 city-weather-candidate/patches/aitoy_city_weather.py 字节一致；宿主与容器内 sha 一致
- 未改动（部署后复核）：hook ffc624e0…、compose 233ca922…、news 74a58446…、lighting 8f6be13e…、audio_capture 4d41994a…
- docker compose config -q = CONFIG_OK；只 force-recreate --no-deps voice → healthy；web 17h / db / redis 3d 未重建
- 部署后：AITOY env 13 条、录音相关 env 0、healthz 200/200、日志 Traceback 0

## 4. 容器内探针（部署后、真模块 + 真 core 发送链 + 假取数）
- 命令：scp probe → `sudo -n bash /tmp/_w4_probe.sh` → `docker exec -i xiaozhi-esp32-server python -u - < probe`；不写容器文件、不联网、不调 LLM/TTS
- 探针 sha256 = 1b0bd741b1be7a1a3766299ed27720a4f768a8b684b9305b3ebd6cfbe0613521（19050 B，448 行）；远端副本 sha 一致；运行前 :8000 established = 0
- 结果：PROBE EXIT=0，**PASS 58 / FAIL 0**
  - [A] 模块 sha==d29a05b5…、enabled()、TARGET_MAC=d0:cf:13:31:63:d4、agent 白名单
  - [B] 11 句纯 parse：单日（明天/明日/后天/后日/今日/今天会不会）→ period 正确且 days=None、defaulted=False；「会下雨吗」→ days=3、defaulted=True；「广州未来三天会下雨吗」→ days=3
  - [B2] 反例不接：下雨天听什么歌 / 如果下雨我就不去了 / 放首歌吧 / 不要查天气 / 别播天气 → None
  - [C] 格式化精确串：单日雨问 `广州市明天（10月15日）阵雨，气温 23~31℃（来源：和风天气）`（不含「未来三天」）；单日晴天雨问 `…多云，没有雨，气温 23~32℃…`；今日雨问 `…晴，没有雨…`；后日 `广州市后天（10月16日）多云，气温 24~33℃…`
  - [D] 全链：D1 明天雨问 → fetch 恰 1 次 location=广州 lang=zh_CN、1 条 STT 原话、TTS FIRST/MIDDLE/LAST、spoken 精确、ctx period=tomorrow、共享世代未动、日志 sent=True discarded=null 恰 1 条；D2 晴天 → 「没有雨」；D3 后天 / D4 今日别名全链；D5 无城市「会下雨吗」→ location=None，`江门市未来三天（10月14日–10月16日）晴、多云、多云，没有雨`
  - [E] 错 MAC / 非白名单 agent / AITOY_CITY_WEATHER=0 关闭态 / 下雨天听歌 → 全 False、fetch=0、无 STT/TTS/对话/上下文（零副作用）
  - [F] 台账观察（不计分）：广州昨天→unknown_city「广州昨天」；广州前天→「广州前天」；那你知道那里的天气怎么样吗→「那你知道那里」；阳江今天→「阳江」；他说广州下雨了吗→命中（days=3 过度匹配，预存未改）
- 证据：本目录 probe-container-round3-20261014.txt（sha256 eba81699aeb9a62f2475a84de24986020f67d7bc846fa46b713719cc37236ea6）

## 5. 探针自身两个坑（已修，留档）
1. 首版探针文件被「read 限 400 行后整文件重写」截断（16074 B / sha 49966b16…），文件尾没有 `__main__` 守卫 → 容器内静默 EXIT=0、无断言输出。教训：重写文件必须用 fs 全文读取，或先写 body 再拼装；探针跑前先 `py_compile` + 检查文件尾。
2. 首版断言把「今天+雨问（当日无雨）」的期望串写成不带「没有雨」→ 57 PASS / 1 FAIL；改为 `晴，没有雨` 期望串后重跑 58 PASS / 0 FAIL。模块行为正确，是探针期望写错。

## 6. 回滚
- 硬回滚：`cp /opt/xiaozhi/backup/weather-rain-20261014-113204/aitoy_city_weather.py.before /opt/xiaozhi/patches/aitoy_city_weather.py` + `docker compose ... up -d --force-recreate --no-deps voice`（只重建 voice）。
- 软关闭：AITOY_CITY_WEATHER=0（模块 enabled() 每次调用读环境）→ 模块整体不接管，主链原样继续。

## 7. 已知未完成（保留台账，本轮不混改、不标全通过）
1. 「广州昨天/前天天气」→ 走 unknown_city 误报「不支持」，应识别为「不支持过去日期」。
2. 无城市追问（如「那你知道那里的天气怎么样吗」）不会沿用上一轮城市。
3. 支持城市仅四城。
4. 新闻模块「我想听新闻 / 请帮我播报」句式未支持（新闻原失败句修复已部署，本次不重复部署）。
5. 「他说广州下雨了吗」类陈述句仍会被当成三天雨问（预存过度匹配）。
6. 裸雨问默认三天窗口是当前明确口径，不等于小时级实时降雨观测。
7. 音乐模块三缺陷仍未放行、未改动。

## 8. 下一步
- 待用户/Codex 开串口后，用户各说一次：① 新闻原失败句；② 「广州明天会下雨吗？」。云侧只读核对日志与 TTS 文本，不重建、不改文件。
