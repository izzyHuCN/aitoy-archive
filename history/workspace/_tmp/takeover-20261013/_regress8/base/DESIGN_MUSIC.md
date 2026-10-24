# DESIGN_MUSIC.md — 音乐播放链只读调研 + 音乐音频直下发方案

- 任务：只读调研 + 离线候选设计（**不部署、不联网、不注册、不用/不要 client_id、不改服务器**）。
- 交付目录：`C:\AITOY\_tmp\takeover-20261013\music-candidate\`（本轮唯一写入范围）。
- 取证方式：只读 ssh（key/命令白名单见 README_MUSIC.md）与免 sudo 的 `docker exec xiaozhi-esp32-server sh -c "nl -ba <file> | sed -n \"A,Bp\""`。**没有做任何写操作、没有连库、没有调管理台 HTTP、没有 docker logs**。
- 服务器源码根：容器内 `/opt/xiaozhi-esp32-server`（**宿主机没有这份源码**；宿主机只有 `/opt/xiaozhi/{docker-compose.cloud.yml,patches,data,evidence,srcref,staging,backup}`）。现役 patch 挂载源是宿主机 `/opt/xiaozhi/patches/`。

## 结论速览（先看这五条）

1. **音乐音频不需要经过角色 TTS，也不需要歌词。** 下发动作 = 往现役 TTS 文本队列放一条 `ContentType.FILE`：
   `core/providers/tts/base.py:393-399`
   ```
   elif ContentType.FILE == message.content_type:
       self._process_remaining_text_stream(opus_handler=self.handle_opus)
       self._process_audio_file_stream(tts_file, callback=self.handle_opus)
   ```
   现役上游实现就是这么干的：`plugins_func/functions/play_music.py:215-222`。
2. **opus/帧格式全由框架负责**，本模块只交一个 ffmpeg 生成、已截到 30 秒内的 wav：24000Hz（设备 hello 可覆盖）、单声道、16bit、60ms/帧。
3. **一行 hook 就能挂**：`core/handle/receiveAudioHandle.py:148` 之后（本地工具路由）与 `:152`（`handle_user_intent`）之间。默认关（`AITOY_MUSIC`），MAC + agent 白名单 fail-closed。
4. **停止 == 复用 `handleAbortMessage`**（`core/handle/abortHandle.py:9-19`）：`client_abort=True` + `clear_queues()` + 设备收 `{"type":"tts","state":"stop"}` + `clearSpeakStatus()`；旧 `sentence_id` 的包会在 `base.py:379` / `sendAudioHandle.py:23` 被丢弃。
5. **聆听态恢复靠 LAST**：`send_tts_message(conn,"stop")` 里的 `conn.clearSpeakStatus()`（`core/handle/sendAudioHandle.py:314`）只在收到 `SentenceType.LAST` 时执行 ⇒ 音乐交付后必须补一条 `LAST/ACTION`；**FILE 之前绝不能下发 LAST**（`sendAudioHandle.py:52-55` 会立刻把设备按回聆听态、等于掐歌）。

## 0. 生效配置判定（重要：config.yaml 不一定生效）

- `config.yaml:250` `Intent: function_call`、`config.yaml:273-288` 的 function_call 列表（含 `play_music`）、`config.yaml:158-159` `plugins: play_music: music_dir: ./music` —— **这些是镜像自带的默认值，不一定是设备/agent 的生效值。**
- 生效配置是 `data/.config.yaml`（容器内 `/opt/xiaozhi-esp32-server/data/.config.yaml`，513B，2026-10-10 18:05）：抬头写「云端 api-mode 最小配置（DeepSeek 迁移，2026-10-10）」，内容只有 `server`（ip/port/http_port/vision_explain）、`manager-api`（url `http://xiaozhi-esp32-server-web:8002/xiaozhi` + secret）与 `prompt_template: agent-base-prompt.txt`。**里面没有 Intent、没有 plugins、没有 read_config_from_api。**
- 读取链：`config/settings.py:17-21` `custom_config_file = get_project_dir() + "data/." + default_config_file`（缺文件直接 FileNotFoundError）；`app.py:6` `from config.settings import load_config`、`app.py:48` `config = await load_config()`、`app.py:78-80` `read_config_from_api = config.get("read_config_from_api", False)` 只是日志分支；**`config/config_loader.py:65` `config_data["read_config_from_api"] = True`（内部赋值）** ⇒ 配了 `manager-api.url` 就是 api 模式，Intent/工具/音色/提示词都从智控台按 agent 下发到 `conn.config`。
- 容器同时跑着 `xiaozhi-esp32-server`(healthy) / `-web`(healthy) / `-redis` / `-db(mysql8)`。**未做（按约束）**：没连库、没调管理台 HTTP，所以「本机 agent `ag_rabbit_r26_zh` 当前到底是 function_call 还是 nointent、play_music 是否在工具列表里」**仍是待验收项**（见 README_MUSIC.md）。
- **对本方案无影响的理由**：hook 在 `receiveAudioHandle.py:148` 之后、`handle_user_intent`（`:152`）之前，**先于** intent 分支执行，所以音乐路由不依赖 intent 类型；不依赖 `play_music` 插件是否启用（候选模块自己取流）。

## 1. Q1：现役 play_music / 音乐相关插件与调用契约

**文件：`plugins_func/functions/play_music.py`（现役 SYSTEM_CTL 工具，本地曲库版本）**
- `:19-36` 工具描述：`play_music_function_desc`（name=`play_music`，参数 `song_name`，`ToolType.SYSTEM_CTL`）。
- `:38-39` 注册与入口：
  ```
  @register_function("play_music", play_music_function_desc, ToolType.SYSTEM_CTL)
  async def play_music(conn: "ConnectionHandler", song_name: str)
  ```
  命中后调 `handle_music_command(conn, "播放音乐 X" / "随机播放音乐")`，返回 `ActionResponse(action=Action.RECORD, result="指令已接收", response="正在为您播放音乐")`；异常分支 `action=Action.RESPONSE, response="播放音乐时出错了"`。
- `:16` `MUSIC_CACHE = {}`；`:98-122` `initialize_music_handler(conn)` 读 `conn.config["plugins"]["play_music"]` 的 `music_dir`/`music_ext`/`refresh_time`（默认 `./music`、`(".mp3",".wav",".p3")`、60s）；`:80-95` `get_music_files` 用 `Path.rglob` 扫盘。
- `:125-151` `async def handle_music_command(conn, text)`：清洗标点 → `_extract_song_name`（`:64-70`，只认「播放音乐」关键字）→ `difflib` 模糊匹配（阈值 >0.4，`:73-78`）→ 命中 `play_local_music(conn, specific_file=best_match)`，否则随机。
- **`:171-234` `async def play_local_music(conn: "ConnectionHandler", specific_file=None)` —— 这就是「音频直下发」的现役范本**：
  ```
  :195  text = _get_random_play_prompt(selected_music)
  :196  conn.tts.store_tts_text(conn.sentence_id, text)          # 字幕文本
  :197  # conn.dialogue.put(Message(role="assistant", content=text))  # 现役被注释掉
  :199-206  if conn.intent_type == "intent_llm":  put FIRST/ACTION
  :207-214  put MIDDLE/TEXT(content_detail=text)                  # 引导语
  :215-222  put MIDDLE/FILE(content_file=music_path)              # <== 音乐音频本体
  :223-230  if conn.intent_type == "intent_llm":  put LAST/ACTION
  ```
  ⇒ **唯一必需的动作是 :215-222 那一条 `(MIDDLE, ContentType.FILE, content_file=本地路径)`**；FIRST/LAST 只在 `intent_llm` 分支补。

**调用链／契约相关**
- `core/providers/intent/intent_llm/intent_llm.py:7` `from plugins_func.functions.play_music import initialize_music_handler`（只在 intent_llm 时初始化曲库缓存）。
- `core/handle/intentHandler.py:215` `elif function_name != "play_music":`（play_music 在意图层被特例跳过）。
- `core/connection.py:1005-1009` 解析 intent 与插件开关：
  ```
  self.intent_type = self.config["Intent"][self.config["selected_module"]["Intent"]]["type"]
  ... function_call / intent_llm 时 self.load_function_plugin = True
  ```
- `core/connection.py:183` 默认 `self.intent_type = "nointent"`（配置缺失时的兜底）。
- 现役本地曲库（容器内）：`/opt/xiaozhi-esp32-server/music/` 三个 mp3 —— `廉波老矣，尚能饭否.mp3`(5,760,768B)、`一念千年_国风版.mp3`(7,682,925B)、`中秋月.mp3`(923,136B)，mtime 9月21 13:17。
- 另一个同名插件 `plugins_func/functions/hass_play_music.py` 是 HomeAssistant 实体播放，**本项目未用**。
- `core/handle/receiveAudioHandle.py:222-223 / :242-243` 里的 `music` 只是绑定提示音（`config/assets/bind_code.wav` / `bind_not_found.wav`），与播放链无关。
- 全仓 grep：`grep -ril "audiotype"` **无命中**（宿主机与容器都试过）⇒ 本项目没有 `AudioType` 这个参数。

## 2. Q2：怎样把音乐音频直接下发到设备（核心结论）

### 2.1 契约对象
`core/providers/tts/dto/dto.py`：
- `:5-9` `class SentenceType(Enum): FIRST / MIDDLE / LAST`
- `:12-16` `class ContentType(Enum): TEXT / FILE / ACTION`（**没有 AudioType**；音频用 FILE）
- `:19-23` `class InterfaceType(Enum): DUAL_STREAM / SINGLE_STREAM / NON_STREAM`
- `:26-43` `class TTSMessageDTO.__init__(self, sentence_id: str, sentence_type, content_type, content_detail=None, content_file=None)`

### 2.2 队列 = `conn.tts.tts_text_queue`（唯一入口）
`core/providers/tts/base.py:371-412` `def tts_text_priority_thread(self)`：
```
:375-377  if self.conn.client_abort: continue                       # 打断后旧包直接丢
:379-380  if message.sentence_id != self.conn.sentence_id: continue  # 旧回合的包直接丢
:381-387  FIRST  -> 重置 current_sentence_id / tts_stop_request / is_first_sentence / tts_audio_first_sentence
:393-399  ContentType.FILE -> _process_remaining_text_stream(handle_opus) 然后 _process_audio_file_stream(tts_file, handle_opus)
:400-404  LAST  -> self.tts_audio_queue.put((message.sentence_type, [], message.content_detail, message.sentence_id))
```
- `base.py:119-121` `def handle_opus(self, opus_data: bytes)` → `self.tts_audio_queue.put((SentenceType.MIDDLE, opus_data, None, getattr(self,"current_sentence_id",None)))`。
- `base.py:414-465` `_audio_play_priority_thread`：`:433-436` `if self.conn.client_abort:` 跳过整批；`:461-465` `asyncio.run_coroutine_threadsafe(sendAudioMessage(self.conn, sentence_type, audio_datas, text, sentence_id), self.conn.loop)`（TTS 线程 → 事件循环的唯一边界）。
- `core/handle/sendAudioHandle.py`：`:21-24` `sendAudioMessage` 开头的 `sentence_id != conn.sentence_id: return`；`:30-43` FIRST 经流控器发 `sentence_start`；`:45` `await sendAudio(conn, audios)`；`:52-55` 非通话且 LAST → `send_tts_message(conn,"stop",None)`。

### 2.3 音频参数与帧格式（**已确证**）
| 项 | 取值 | 证据 |
|---|---|---|
| 传输格式 | opus（裸包，MQTT 网关才加 16 字节头） | `connection.py:113-114` `self.audio_format="opus"`；`sendAudioHandle.py:277` `await conn.websocket.send(opus_packet)`；`:84-116` MQTT 头 |
| 采样率 | 默认 24000，设备 hello 可覆盖 | `connection.py:113-114` `self.sample_rate = 24000`；`:247-248` `self.sample_rate = self.welcome_msg["audio_params"]["sample_rate"]` |
| 声道 | 1（单声道） | `base.py:307-313` `OpusEncoderUtils(sample_rate=conn.sample_rate, channels=1, frame_size_ms=60)` |
| PCM 位宽 | 16bit（pydub `.set_sample_width(2)`） | `core/utils/util.py:229-246` |
| 帧长 | 60ms | `sendAudioHandle.py:16` `AUDIO_FRAME_DURATION = 60`；`util.py:363-364` `frame_duration=60; frame_size=int(sample_rate*60/1000)` |
| 编码器 | `opuslib_next.Encoder(rate, 1, APPLICATION_AUDIO)`，bitrate 24000 / complexity 10 / SIGNAL_VOICE | `util.py:359`；`core/utils/opus_encoder_utils.py:13-50`、`:57-100`、`:102-116` |
| 预缓冲 | 前 5 包直发，其余走流控队列 | `sendAudioHandle.py:18` `PRE_BUFFER_COUNT = 5`、`:257` |

### 2.4 待交付文件 → 音频流的转换（框架内）
`base.py:525-539` `def _process_audio_file_stream(self, tts_file, callback)`：
```
:534-535  if tts_file.endswith(".p3"): p3.decode_opus_from_file_stream(tts_file, callback=callback)
:536-537  elif self.conn.audio_format == "pcm": self.audio_to_pcm_data_stream(tts_file, callback=callback)
:538-539  else: self.audio_to_opus_data_stream(tts_file, callback=callback)   # 本机走这里
:541-547  if (self.delete_audio_file and os.path.exists(tts_file) and tts_file.startswith(self.output_file)): os.remove(tts_file)
```
- `self.output_file = config.get("output_dir", "tmp/")`（`base.py:40`），`connection.py:754` `DefaultTTS(self.config, delete_audio_file=True)` ⇒ **交付用的 wav 只要放在 `tts.output_file` 之下（字符串前缀匹配）就会被框架自动删除**。候选模块因此把 wav 放在 `tts.output_file + "/aitoy_music/"`（`music_dir(conn)`）。
- **该函数是「整文件读完再逐帧编码」，中途没有 abort 检查点**（唯一的中断点是 `_audio_play_priority_thread:433-436` 丢弃已编码的包）⇒ **音乐必须在交付前先截断（候选：`ffmpeg -t 30`），否则被 aborted 后仍会把整首解码/编码完（CPU 白烧 + 队列里堆满被丢的包）**。

### 2.5 最小可行动作（候选模块采用）
```
TTSMessageDTO(sentence_id=sid, sentence_type=SentenceType.FIRST,  content_type=ContentType.ACTION)   # 开一轮
TTSMessageDTO(sentence_id=sid, sentence_type=SentenceType.MIDDLE, content_type=ContentType.TEXT,  content_detail="好呀，给你放一首轻快的音乐。")
TTSMessageDTO(sentence_id=sid, sentence_type=SentenceType.MIDDLE, content_type=ContentType.FILE,  content_file=<wav 路径>)   # 音乐本体，绕过角色 TTS
TTSMessageDTO(sentence_id=sid, sentence_type=SentenceType.LAST,   content_type=ContentType.ACTION)   # 收尾：设备 tts stop + clearSpeakStatus
```
另需 `conn.tts.store_tts_text(sid, "曲名 - 作者")`（`play_music.py:196` 同款）与 `conn.dialogue.put(Message(role="user", ...))` 落对话（现役 `:197` 把 assistant 侧注释掉了；候选模块只写 user 侧，避免污染角色人格）。

## 3. Q3：音量 / abort / 聆听态恢复 / 触摸-BGM-聊天三方仲裁点

### 3.1 音量（**服务端没有音乐音量通道**）
- `core/` 下不存在任何「设备音量」下发路径；`volume` 只作为各 TTS provider 的**合成参数**出现：
  - `core/providers/tts/edge.py:60` 与 `:73-74` `self.edge_volume = f"{self.volume:+}%"`、`:168` `volume=self.edge_volume`；
  - `core/providers/tts/doubao.py:18` `volume_ratio`、`tencent.py:14`、`aliyun.py:90`；
- ⇒ **音乐响度只能由音频源本身（或设备端音量键）决定**；绝不能借 TTS 的 `volume` 参数（那条路会把音乐送进角色 TTS 合成链，正是要绕开的东西）。
- 候选模块在 ffmpeg 阶段只做 `-t/-ac/-ar/-nostdin`，**不套任何角色 TTS 的 pitch / voice_fx / 滤镜**，保持源音频波形。若将来要归一化响度，应在同一 ffmpeg 阶段做（而不是 TTS 侧），且必须真机试听验收。

### 3.2 abort（打断语义的两把锁：`client_abort` + `sentence_id`）
- `core/handle/abortHandle.py:9-20` `async def handleAbortMessage(conn)`：
  ```
  :12  conn.close_after_chat = False
  :13  conn.client_abort = True
  :14  conn.clear_queues()
  :16-18  await send_tts_message(conn, "stop", None)   # 设备端收到 {"type":"tts","state":"stop"}
  :19  conn.clearSpeakStatus()
  ```
- `client_abort` 的强制检查点（音乐相关的）：`core/providers/tts/base.py:375`（文本队列入口丢弃）、`base.py:433`（音频批次丢弃）、`core/handle/sendAudioHandle.py:223`（后台发送任务抛 CancelledError）、`:247`（流控发送循环 return）、`core/handle/receiveAudioHandle.py:162`（新一轮开始时清零）。
- `sentence_id`：`core/connection.py:170` 初始 `None`、**`:1066` 每轮对话生成新 id**（旧 id 的包在 `base.py:379-380` 与 `sendAudioHandle.py:21-24` 被丢弃）、`connection.py:1686-1697` `clear_queues()`。**换一首 = 轮换 `sentence_id`**（候选模块照抄 `aitoy_local_route.py:424-426` 的写法，并用 `uuid.uuid4().hex`）。

### 3.3 聆听态恢复（谁把设备按回聆听）
- `core/handle/receiveAudioHandle.py:61` `async def handleAudioMessage(conn, audioFrame)`；`:76` 与 `:139` `if conn.client_is_speaking and conn.client_listen_mode != "manual":`；`:139-140` → `await handleAbortMessage(conn)` ⇒ **用户再次说话是打断正在播放内容的唯一仲裁点**（音乐无需自己监听，走同一把锁）。
- `:84 await resume_vad_detection()`、`:94 startToChat(conn, ...)`、`:162 conn.client_abort = False`、`:164 conn.executor.submit(conn.chat, conn, actual_text)`。
- `conn.client_listen_mode` 默认 `"auto"`（`connection.py:119`），由设备上报：`core/handle/textHandler/listenMessageHandler.py:139` `conn.client_listen_mode = msg_json["mode"]`。
- **恢复聆听的唯一动作是 `conn.clearSpeakStatus()`**（`connection.py:1563-1565` 定义；`abortHandle.py:19` 与 **`sendAudioHandle.py:314`** 调用）⇒ 音乐播完必须让流程走到 `SentenceType.LAST`（`sendAudioHandle.py:52-55` → `send_tts_message(conn,"stop",None)` → `:314 clearSpeakStatus()`）。

### 3.4 触摸 / BGM / 聊天 的三方仲裁点（都在 `receiveAudioHandle.py`）
```
:138-140  if conn.client_is_speaking and conn.client_listen_mode != "manual": await handleAbortMessage(conn)   # 打断仲裁
:142-145  灯控（注释：Explicit light commands use advertised device MCP even in nointent mode.）
:147-149  本地工具（注释：定向本地工具（计算/日期/倒计时））
:148      if await _aitoy_local_route(conn, actual_text): return      # <== 音乐候选插在这一行之后
:151-152  await handle_user_intent(conn, actual_text)                  # 角色 LLM / 工具链
:154-156  if conn.chat...: return
:159   await send_stt_message(conn, actual_text)
:162   conn.client_abort = False
:164   conn.executor.submit(conn.chat, conn, actual_text)
```
- 建议优先级：**打断（:139）> 灯控（:142）> 本地工具（:147）> 音乐（新增）> 角色 LLM（:151）**。音乐与本地工具同级、都在角色 LLM 之前，互不冲突（句式不相交：工具是计算/日期/倒计时，音乐是放/换/停 + 曲风）。
- 灯控与聊天之间还有两道 guard：`core/connection.py:1147-1148` `guard_lighting_chat_messages(...)`、`:1163 NoToolConfirmationGuard(...)`、`:1209-1210 feed(...)`、`:1232-1240` 收尾落库；实现在 `/opt/xiaozhi/patches/aitoy_lighting.py:231-251 / 254-284 / 287-297 / 349-408`（`:408 result = await call_mcp_tool(conn, client, tool, command, timeout=5)`）。**音乐候选不改动这几个补丁。**
- **触摸不在服务端**：`/opt/xiaozhi/patches/edge_tts_postprocess.py:11` 注释明确「触摸语音 = 设备端本地语音包」，工程在 `doll-voice\make-pack-tts.ps1` ⇒ 触摸与音乐的服务端冲突面为零，但设备端本地提示音可能与音乐叠音（待真机验收）。
- **服务端没有 BGM 实现**（`grep -ri bgm` 无命中）：因此「触摸 / BGM / 聊天」里只有「聊天（含音乐）」这一支在服务端有代码，不存在服务端 BGM 互斥逻辑。

## 4. Q4：子进程与流的清理（停止 / 打断 / 异常都不许漏）

需要清理的三类资源与做法：

| 资源 | 生命周期 | 候选模块做法 | 证据/理由 |
|---|---|---|---|
| ffmpeg 子进程 | `_spawn_ffmpeg` 起、转码完退出 | 注册进 `state["procs"]`；`kill_proc` 逐个 `proc.kill()` + `await proc.wait()`；`kill_all_procs(state)` 全清；`shutdown_cleanup()` 兜底 | 不 `await wait()` 会留僵尸并让 `wait_for` 超时后继续跑；`trim_to_wav` 有超时分支 |
| 临时音频文件 | 下载的原始 mp3 + 转码 wav | 原始 mp3 放 `music_dir/*.src.mp3`，**`finally` 里必删**；wav 放在 `tts.output_file/aitoy_music/`，**交付成功就交给框架删**（`base.py:541-547` 前缀匹配），**未交付的（打断/换歌）由 `_supersede`/`_safe_unlink` 删**；`sweep(conn, max_age)` 定期清陈旧文件 | 绝不 unlink 已交付文件：TTS 线程可能正在读它，删了会 `FileNotFoundError`/静音 |
| 队列里已排的包 | `tts_text_queue` / `tts_audio_queue` | 不自己清；靠 `abortHandle.clear_queues()` + `sentence_id` 轮换让旧包被丢 | `base.py:375`/`:433`、`sendAudioHandle.py:21-24`/`:223`/`:247` |

串音（上一个回合的音频混进新回答）的四道防线：
1. 每回合独立 `sid = uuid4().hex`，旧 sid 的包在 `base.py:379-380` 与 `sendAudioHandle.py:21-24` 双处丢弃；
2. `state["gen"]` 回合代号：后台任务在自己这一代的 `gen` 与调用方不一致时**不再写入任何文本**（失败提示也会被拦掉）；
3. `_current(conn, state, gen, sid)` = `sid == conn.sentence_id and not conn.client_abort and gen == state["gen"]`（照抄 `aitoy_local_route.py:373-374` 再加强）；
4. `LAST` 只在 FILE 交付之后或失败/停止时下发 ⇒ 不会出现「设备已回到聆听态而音频还在路上」。

异常路径清单（每条都必须 kill + unlink + 落账）：取库失败/超时（6s）、下载失败/超时（12s）、下载超限（>6MB）、ffmpeg 失败/超时、交付前被 abort、播放中被打断、播放中被「停止播放」、插件 shutdown。

**关于「流式 HTTP 拉流」**：本方案**刻意不用流式播放**，而是「下载到本地文件 → 截断 → 一次性交 FILE」。原因：`_process_audio_file_stream`（`base.py:525-539`）与 `_audio_play_priority_thread`（`:414-465`）都只接受**有限长度的文件/批次**，没有「可取消的流句柄」概念；一旦流拉起来，停/打断时就必须自己保证 aiohttp 读循环、ffmpeg 写管、opus 编码器三处同时停，任何一处漏了就会串音或泄漏句柄。若未来确要流式，**最低要求**是：HTTP 响应用 `async with` + `resp.content.iter_chunked()`、每个读写步都查 `client_abort`/sid、并在 `finally` 里 `resp.close()` + `proc.kill()` + `await proc.wait()` + 关闭写管道。

真机验收时的泄漏检查（只读命令，建议在验收时执行）：`docker exec xiaozhi-esp32-server ps -ef | grep -c "[f]fmpeg"`（应为 0）、`docker exec xiaozhi-esp32-server ls /proc/1/fd | wc -l`（播放前后对比，不应单调增长）、`docker exec xiaozhi-esp32-server ls -la /opt/xiaozhi-esp32-server/tmp/aitoy_music/`（不应堆积）。

## 5. Q5：现役补丁的发送/限流模式能复用哪些、不能用哪些

参照件：`/opt/xiaozhi/patches/aitoy_local_route.py`（439 行，md5 `698e90bb5b647c865456ed152733082e`）与 `/opt/xiaozhi/patches/aitoy_reply_limit.py`（3108B，md5 `4ca097e4478c41f49a9121a58028f4b1`）。

### 5.1 可直接复用（候选模块已照抄）
| 模式 | 出处 | 候选模块对应 |
|---|---|---|
| 软开关 + 常量集中 | `aitoy_local_route.py:24-29`（`ENV_SWITCH`、`ENV_AGENT`、`TARGET_MAC="d0:cf:13:31:63:d4"`、`AGENT_WHITELIST=("ag_rabbit_r26_zh","ag_rabbit_r26_en","ag_rabbit_r26_es")`） | `ENV_SWITCH="AITOY_MUSIC"` 等，`.env` 语义一致 |
| 设备 MAC 取法与判定 | `:57-62 _mac` / `:53-54 enabled()` | 同名同序 |
| agent 白名单 fail-closed | `:65-93`（无标识时必须 env 显式声明，且声明值仍要在白名单内） | `_agent_allowed` 同语义，另加 `AITOY_MUSIC_AGENT` |
| 语言判定 | `:96-105 _language`（`config.selected_module.TTS` → `config.TTS.<name>.language`） | 同（英/西**留位不命中**） |
| 文本归一化 | `:109-118 normalize` | 同（去空白/标点） |
| 回合有效性判定 | `:373-374 _is_current(conn, sentence_id)` | `_current(conn, state, gen, sid)`（多一条 gen 比对） |
| 发送骨架 | `:377-401 _send_answer`（`send_stt_message` → `state["sent"]=True` → 校验 → `dialogue.put` → `install_reply_limit(new_reply=True)` → FIRST/ACTION + MIDDLE/TEXT + LAST/ACTION → `store_tts_text`） | `_open_reply` + `_say` 拆成两段，中间插 FILE |
| 每回合 state 与返回语义 | `:404-439`（`state={"sent":False}`；异常分支 `return bool(state["sent"])`） | `call={"sent": False}`，异常时 `return bool(call["sent"])` |
| 打断后恢复现场 | `:424-426`（`conn.client_abort = False` + 轮换 `sentence_id`） | 停止/换歌时同 |
| 限流包装 | `install_reply_limit(tts, sentence_id, new_reply=True)` | 打引导语前调用一次 |

### 5.2 不能复用 / 必须绕开
| 禁忌 | 原因 |
|---|---|
| **音乐走 `to_tts_stream` / 角色 TTS 合成** | 会进入 `patches/edge_tts_postprocess.py` 的 ffmpeg 滤镜链（`aecho` / `rubberband` / `loudnorm` 等**角色音色处理**）与 MarkdownCleaner 清洗；等于「对乐曲套角色 TTS 的 pitch/voice_fx」，明确禁止；且按字符计费 |
| 把歌名/歌词当 TEXT 让 TTS 念 | 那是「朗读歌名」，不是放音乐；而且 `MAX_ANSWER_CHARS=150`、`REPLY_CHARACTER_LIMIT=150` 会把长文本截断 |
| 复用日夜限流额度 | 音乐的播报只有极短引导语，会占 `AITOY_TTS_DAILY_CHAR_CAP`；曲库音频本身**不计字符**（不是 TTS 合成） |
| 直接 unlink 已交付的 FILE | 见 §4：交给框架 `base.py:541-547` 删 |
| 改 `receiveAudioHandle.py` 的灯控/触摸/意图分支 | 本轮不部署；音乐只在 `:148` 之后插一行，其余补丁不动 |

### 5.3 与 `aitoy_reply_limit.py` 的精确交互（重要）
- `REPLY_CHARACTER_LIMIT = 150`；`ReplyLimitedQueue.put` **只截 `content_type.value == "TEXT"` 的条目，非 TEXT（FILE/ACTION）原样透传**。
- ⇒ 音乐 FILE **不受 150 字限制**（音频本来就不是文本）；但**同一 `sentence_id` 下的引导语 TEXT 会吃这个额度**，所以引导语必须短（候选 `INTRO_ZH` 只有一句）。
- 该文件没有本机副本（服务器上才有真身），`selftest_music.py` 里是**本地复刻 stub**，上线前必须用真身复跑 H 组断言（见 README_MUSIC.md 未验收项）。

## 6. 候选模块设计（`patches/aitoy_music_route.py`，默认关闭，未部署）

- **开关**：`AITOY_MUSIC=1` 才生效（照抄 local route 的软开关语义，默认关 ⇒ 挂上去也不影响线上）。
- **fail-closed 授权**：目标 MAC `d0:cf:13:31:63:d4` + agent 白名单（`ag_rabbit_r26_zh` / `_en` / `_es`）；设备无 agent 标识时必须由 `AITOY_MUSIC_AGENT` 显式声明，且声明值仍须在白名单内；语言非 `zh` 不命中（英/西留位）。
- **client_id**：只从 `AITOY_JAMENDO_CLIENT_ID` 读；缺失 → **不命中 + 写一条日志 + 不发任何请求**，绝不使用公共/测试 id（实测：无 key 时 Jamendo 返回 `status=failed, code=5`，不会给公共曲库）。
- **句式解析**：`放轻快音乐 / 放安静音乐 / 放点专注的音乐 / 来一首助眠的 / 换一首 / 下一首 / 停止播放 / 停一下 / 不要放了` → `{kind: play|next|stop, mood}`；否定守卫只拦「不要停…/别停…」；英/西返回 `None`（留位）。
- **曲风 → Jamendo tag 映射**：17 个 mood（轻快/安静/专注/助眠/钢琴/爵士/古典/民谣/电子/摇滚/流行/国风/圣诞/咖啡/运动/悲伤/儿歌），每项带 `verified: False` 标注，tag 名基于 Jamendo 公开文档常识，**必须用真 client_id 实测校准**（`build_query(mood, client_id)` 里 `tags=` / `limit=10` / `include=licenses+musicinfo`，见 §D 组断言）。
- **下载标记（保守开关）**：`AITOY_MUSIC_STRICT_DOWNLOAD`（默认关）——打开后 `filter_tracks` 只保留 `audiodownload_allowed is True` 的曲目，缺字段也视为不准；默认关的理由：本模块取 `audio` 流地址而非 `audiodownload` 下载地址，且条款语义未核（§7）。
- **许可名单（保守开关）**：`AITOY_MUSIC_LICENSE_ALLOW`（默认空 = 不过滤）——填 CC 许可 id（`by` / `by-sa` / `zero` …）后只播名单内曲目；比对的是许可 id 本身而非子串（否则 `by` 会连 `by-nc-nd` 一起放行，见 `evidence/jamendo-api-verify-20261014.txt` 的 4 首有 3 首是 NC-ND）。
- **时长与流量**：`HARD_MAX_SECONDS=30`（`AITOY_MUSIC_MAX_SECONDS` 只能调小）；单次取库 `limit=10`（不翻页、不批量下载曲库）；缓存 900s + 最小调用间隔 5s；下载上限 6MB、超时 12s；取库超时 6s。
- **可中断 + 清理**：见 §4 的四道防线与三类资源。
- **失败只说一句**：`state["failed_for"]` 记忆本回合已用哪个 `sentence_id` 说过失败/无结果，同 sid 再进失败分支直接返回，不重复回答；返回 `bool(call["sent"])` 与主链 `:148` 的语义一致。
- **字幕/对话**：`store_tts_text(sid, "曲名 - 作者")` 供设备显示；`dialogue.put(Message(role="user", ...))` 记录用户请求（不写 assistant 旁白，避免污染角色人格）。
- **台账**：每首落一行 JSONL（`AITOY_MUSIC_LEDGER`，默认 `data/aitoy_music_ledger.jsonl`），字段见 README_MUSIC.md；含 `license_ccurl`、`audiodownload_allowed`、`delivered`。

## 7. 未验收项与风险（上线前必须闭环）

1. **`play_music` 的生效配置未核**（智控台 api 模式下 agent 的 Intent 类型、工具是否挂载）— 本方案不依赖它，但会决定「同一句『放音乐』会不会被现役插件同时抢答」。
2. **Jamendo 接口：部分已由 Lead 真机验证**（证据 `evidence/jamendo-api-verify-20261014.txt`，2026-10-14，未经过云端服务器、凭据未落盘）：① 无凭据对照组 `code=5` vs 有凭据 `code=0`；② 返回体字段名实际可取到（`license_ccurl` / `audiodownload_allowed` / `shareurl` / `duration`）；③ `fuzzytags` 单词可用；~~多词是 AND（`instrumental+happy` 返回 0）~~ → **2026-10-14 更正：`fuzzytags` 多词是 OR**（第二轮 `fuzzytags=funk+jazz` 返回的两条都不含 jazz），而 `tags=` 多词才是 AND（`tags=funk,jazz` 两条都含两标签），见 `evidence/jamendo-calibration-round2-20261014.txt`；④ `audioformat=mp31` 实测可用，**本模块已改为 `mp31`**（模块 sha f1388c3f…）；⑤ 音频流返回 `206 audio/mpeg` 且支持 Range，但 `from=` 是**带时效的令牌，不能当永久直链缓存**（本模块现取现放，符合）。
3. **17 个 mood → tag 映射仍全部 `verified: False`**。第二轮校准已实测查询语义：本模块用的 `tags=`（逗号分隔）多词 = **AND**，`fuzzytags=`（`+` 分隔）多词 = **OR**；本轮另有 5 组真实返回（funk/jazz、happy、angry=0 条、aggressive=2 条）可作映射依据，见 `evidence/jamendo-calibration-round2-20261014.txt`。**安静(chill/ambient) 仍未校准**。
4. **本机 `ffmpeg` 在容器内已确认存在**（7.1.5，`/usr/bin/ffmpeg`），但**一次真转码都没跑过**（离线自测里是 stub 进程）。
5. **`aitoy_reply_limit.py` 真身未参与自测**（本机无副本，用的是本地复刻 stub）。
6. **真机端到端未测**：设备是否 30 秒整开始淡出/停、wav 是否被框架删除、聆听态是否恢复、与设备本地提示音/触摸语音是否叠音、音量是否合适。
7. **字幕与实际音频的时序**：`store_tts_text` 的曲名会先于音频到达（TEXT 先于 FILE），设备上表现为「先说后放」，未经真机确认。
8. **域名白名单缺失**：`filter_tracks` 只校验 `audio` 是否 `https://`，**没有**域名允许清单（Jamendo CDN 域名未验证）；`AITOY_MUSIC_STRICT_DOWNLOAD` 的默认值是否该反转为 `1` 也待条款核对后决定。
9. **多设备并发**：同一 agent 多设备时台账与 `state` 按连接隔离，但 Jamendo 限流是进程级的（缓存 + 5s 间隔对全进程生效）。
10. **合规（最重要的一条）**：Lead 核到的 4 首里有 3 首是 **CC BY-NC-ND**，其中 ND 与「转码成 wav/Opus 后送到设备」存在解释风险（`evidence/jamendo-api-verify-20261014.txt` §2）；`audiodownload_allowed=true` **不等于**许可允许再分发。因此上线前必须先定许可策略（建议 `AITOY_MUSIC_LICENSE_ALLOW=by,by-sa,zero`，只播宽松许可曲目；或在条款澄清前不开音乐）。其余：https `audio` 流地址 + 记录许可/作者原值；不得缓存成离线曲库、不得二次分发。

## 附录 A：主链 file:line 索引（全部来自容器内 `/opt/xiaozhi-esp32-server/`）

| 位置 | 作用 |
|---|---|
| `core/handle/receiveAudioHandle.py:138-140` | 用户再说话 → `handleAbortMessage`（打断仲裁） |
| `core/handle/receiveAudioHandle.py:142-149` | 灯控 → 本地工具；`:148` 是候选音乐的插入锚点 |
| `core/handle/receiveAudioHandle.py:151-164` | 意图/STT/清 abort/提交角色聊天 |
| `core/handle/abortHandle.py:9-19` | 停止/打断：abort + clear_queues + 设备 stop + clearSpeakStatus |
| `core/handle/sendAudioHandle.py:16,18,21-24,30-43,45,52-55` | 帧长/预缓冲/sid 校验/FIRST 上报/发流/LAST 收尾 |
| `core/handle/sendAudioHandle.py:150-208,211-230,233-281,284-317` | 流控、后台发送、`_do_send_audio`（`:277` 发 opus）、`send_tts_message`（`:314 clearSpeakStatus`） |
| `core/providers/tts/dto/dto.py:5-43` | `SentenceType` / `ContentType` / `InterfaceType` / `TTSMessageDTO` |
| `core/providers/tts/base.py:371-412` | 文本队列消费：abort/sid 过滤、FIRST 重置、**FILE 分支（:393-399）**、LAST 入音频队列 |
| `core/providers/tts/base.py:119-121,414-465` | `handle_opus` → 音频队列；音频线程 + `sendAudioMessage` |
| `core/providers/tts/base.py:525-547` | FILE → opus 流；`delete_audio_file` 前缀删除 |
| `core/providers/tts/base.py:40,307-313` | `output_file`；`OpusEncoderUtils(..., channels=1, frame_size_ms=60)` |
| `core/utils/util.py:229-246,346-390` | pydub → 24k/单声道/16bit；PCM→opus（60ms 帧） |
| `core/utils/opus_encoder_utils.py:13-50,57-116` | 编码器参数与逐帧编码 |
| `core/connection.py:113-114,119,170,183,247-248,754,1005-1009,1066,1147-1148,1163,1563-1565,1686-1697` | audio_format/sample_rate、listen_mode、sentence_id、intent、hello 采样率、TTS 实例、clearSpeakStatus、clear_queues |
| `plugins_func/functions/play_music.py:19-39,98-151,171-234` | 现役 play_music 工具与 **play_local_music 直下发范本（:215-222）** |
| `/opt/xiaozhi/patches/aitoy_local_route.py:24-29,53-105,373-439` | 软开关/MAC/agent fail-closed/语言/`_send_answer`/`state["sent"]` |
| `/opt/xiaozhi/patches/aitoy_reply_limit.py` | 150 字限流；非 TEXT 透传 |
| `/opt/xiaozhi/patches/edge_tts_postprocess.py:11` | 触摸语音在设备端（服务端不处理触摸） |
