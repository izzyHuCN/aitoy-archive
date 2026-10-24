# S5 延迟根因与修法（播放中说「换一首」→ 新回合引导字幕迟到 9 s）

性质：**容器侧平台缺陷**（不是 B7 回归）——同一探针下 B7 失败 3 条、B6 失败 18 条。本件只写清根因与候选修法，**不改任何候选、不部署**；修法是否开批由负责人拍板。

## 1. 结论（一句话）

容器把「上一句的 LAST 收尾」与「下一句的 FIRST 下发」串行在同一条播放线程上，而 LAST 收尾里的等待是**无界的**（等整条音频队列排空）；于是新回合的引导字幕批次只能排在后面，实测迟到 9.095 s，超过模块的 8 s 引导确认窗口，模块按设计有界放弃 ⇒ `music withheld: intro subtitle late`，表现成「说了换一首，音乐没换成」。

## 2. 证据链（b8-music-path trace，时间单位秒，同为一次会话）

| 事件 | 起点 | 终点 | 时长 |
| --- | --- | --- | --- |
| 旧曲 LAST 的 `sendAudioMessage(LAST)` | `SEND_MESSAGE_BEGIN 426010.877806` | `SEND_MESSAGE_END 426027.149459` | **16.27 s** |
| 新回合引导字幕 FIRST 批次（PUT=模块交给 provider；GET=播放线程取走）| `AUDIO_QUEUE_PUT 426018.054930` | `AUDIO_QUEUE_GET 426027.149761` | **9.095 s** |

关键对齐：新回合 FIRST 批次的 GET 与旧曲 LAST 的 END 只差 **0.30 ms**（426027.149761 − 426027.149459）⇒ 播放线程不是在「慢慢取」，而是**一直被 LAST 的等待占着**。

同一次会话里其它 LAST 等待（同一机制，长短取决于当时已排队音频）：

| LAST 起 | LAST 止 | 时长 |
| --- | --- | --- |
| 425921.940764 | 425987.110787 | 65.17 s |
| 425989.710586 | 425997.226864 | 7.52 s |
| 425997.230310 | 425997.650719 | 0.42 s |
| 425999.100138 | 426004.825538 | 5.73 s |
| 426005.868182 | 426009.811041 | 3.94 s |
| 426010.877806 | 426027.149459 | 16.27 s（失败那回合）|
| 426027.153361 | 426027.574228 | 0.42 s |

模块侧判据：`AITOY_MUSIC_INTRO_BOUND = 8.0`（引导字幕必须在 8 s 内确认上屏），9.095 s > 8.0 s ⇒ 有界放弃 + 诚实提示（round12 设计，不是 bug）。

## 3. 代码路径（容器内，行号即当前生产镜像）

本节所有行号与 sha 都来自**只读捕获**：`evidence/s5-root-cause/container-source-excerpts.txt`（10710 B，`473297a3ad2836b4a7d475d66a8a68774de95d618fbed7d0ee26084a28bc3819`）—— 内含四个文件的 sha256、`sendAudioHandle.py` 21-83 与 293-318、`audioRateController.py` 28-34/60-90/148-156、`base.py` 414-472 的带行号原文。

| 件 | sha256 |
| --- | --- |
| `/opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py` | `9b9dba36e4f110017596f975503d893d1a134071bf953ce9021020b8d0436c6e` |
| `/opt/xiaozhi-esp32-server/core/utils/audioRateController.py` | `f0869f1f2f670d09522ba86611a155bbe2f5924573e9769dcc9e4de84adb3b40` |
| `/opt/xiaozhi-esp32-server/core/providers/tts/base.py` | `8c9c6d9da3774d2f78d05e5d0e7c5081d750752466f36a593733911430bac00f` |
| `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（R12-FINAL，现役）|

串行点（**这条是根因所在**）：`core/providers/tts/base.py` `_audio_play_priority_thread` `:414`，循环体 `:422` 从 `tts_audio_queue` 取件，`:461-465`：

```python
future = asyncio.run_coroutine_threadsafe(
    sendAudioMessage(self.conn, sentence_type, audio_datas, text, sentence_id),
    self.conn.loop,
)
future.result()          # ← 线程在这里阻塞，直到这一次 sendAudioMessage 整体返回
```

等待点：`core/handle/sendAudioHandle.py`

* `:21 sendAudioMessage(conn, sentenceType, audios, text, sentence_id=None)`；
* `:52-53` 当 `sentenceType == LAST` 且非通话 ⇒ `await send_tts_message(conn, "stop", None)`；
* `:284 send_tts_message`；`:293` `state == "stop"` 分支；`:305 await _wait_for_audio_completion(conn)`；
* `:308 if current_sentence_id != conn.sentence_id: return` —— **已有「被新一句取代就什么都不做」的短路**；
* `:58 _wait_for_audio_completion`；`:71 await rate_controller.queue_empty_event.wait()` —— **无界等待**（后面只补一个预缓冲睡眠 `:73-79`）。

队列事件：`core/utils/audioRateController.py` `:31-32` 初始 set；`:66 add_audio` 与 `:86 add_message` 清位；`:153` 队列排空时 set。

## 4. 为什么这是纯浪费

`queue_empty_event` 表达的是「音频队列排空」，与「本轮是否已经被下一句取代」无关；而一旦被取代，`sendAudioHandle.py:308` 会立刻 `return`（既不 `stop_sending` 也不 `clearSpeakStatus`，也不发 `stop` 消息）。也就是说：**在「被取代」这条路径上，那个无界等待等来的结果会被原样丢弃**，唯一实际后果就是把后续句子的 FIRST 批次挡在 `tts_audio_queue` 里 8 秒以上。

## 5. 候选修法

**A（容器，推荐；语义不变，最小）**：把 `sendAudioHandle.py:71` 的无界等待换成有界轮询 + 取代短路：

```python
sid_at_entry = conn.sentence_id
while not rate_controller.queue_empty_event.is_set():
    await asyncio.sleep(0.05)
    if conn.sentence_id != sid_at_entry:
        # 与本函数 :308 的既有一致：被新一句取代就不再等
        return
```

影响面：只在「等待期间本轮被取代」时改变行为（少等），其余路径逐字不变；`stop` 消息与 `clearSpeakStatus` 本来就被 `:308` 短路掉，所以不会多发一条消息。

**B（模块侧策略，取向变更，需负责人拍板）**：引导字幕确认不上屏时**照常放音乐**（宁可少一句引导，也别整首不放），只如实记账 `intro_unconfirmed`。这与 round12「有界放弃 + 诚实提示」是相反的取舍，属产品口径，不是缺陷修复。

**C（不建议）**：给整个 LAST 等待加硬超时（`asyncio.wait_for(..., timeout=N)`）。它会在设备仍在放音时提前走到 `stop` / `clearSpeakStatus`，动手面比 A 大，且会把「正常尾音」当成超时。

## 6. 验证计划（若开批）

1. 修 A 后复用现成门禁：`probe_music_path.py`（矩阵行 `b8-music-path`）⇒ 期望 **S5 三条转绿**（`next selected a new track` / `the new track owns a new delivery sid` / `the old track stopped leaving for the device`）；
2. 新增断言（把这次量到的现象固化成判据）：新回合 FIRST 批次 **PUT→GET ≤ 1.0 s**（现测 9.095 s）；
3. B6 对照行应同步转绿 —— 若只 B7 转绿、B6 不转，说明修的不是共享路径，需回查；
4. 门禁产物照 `gate8.sh` 模式出 `gate9`（五套件 + 矩阵 + 对照），并入树 `evidence/gate9/`。

## 7. 边界

* 本件不触碰 `gain 0.25`、不改 `6c9f7b51` 冻结过滤、不动 B1..B7 任何候选文件；
* 修 A 属容器侧改动（`core/handle/sendAudioHandle.py`），**不是** `patches/` 下的模块改动 ⇒ 部署口径、回滚口径都要另立（与 B7 的「只换一个文件」不同）。

## 8. 复算命令

（trace 的入树副本：`evidence/gate8/b8-music-path.txt` 15477 行 `c8f96f4d…`；本文全部时延数字都出自它。）

```bash
# 1) 逐批 PUT→GET 时延（trace 行有 'TRACE ' 前缀，解析前先切掉 6 字符）
python /tmp/sam.py /tmp/b8-gate-out/b8-music-path.txt AUDIO_QUEUE_PUT,AUDIO_QUEUE_GET 426015 426030 200 400
# 2) LAST 等待时长
python /tmp/sam.py /tmp/b8-gate-out/b8-music-path.txt SEND_MESSAGE_BEGIN,SEND_MESSAGE_END 426008 426030 200 400

# 3) 容器读数（只读）
sudo -n docker exec xiaozhi-esp32-server sha256sum /opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py
sudo -n docker exec xiaozhi-esp32-server bash -c "nl -ba /opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py | sed -n '58,82p'"
```

## 9. 实施记录（B9，2026-10-16）

§5 的修法 A 已实施，并按负责人本轮要求扩成 **A + 在途批次作废**（原话：把「容器侧 LAST 等待」和「正在发送批次的取消机制」纳入独立候选）：

- 交付件与哈希、与上游的逐处差异：见 `CHANGES-B9.md` §1/§2（`sendAudioHandle.py` `5bb3f075…`、`audioRateController.py` `338cca5f…`，共 +54 −1）；
- 新增 `AudioRateController.cancel_pending(reason)`（= 上游 `reset()` + INFO 日志 + 返回丢弃包数），由等待短路处调用；
- 门禁证据（`evidence/gate9/`）：`b9-music-path`（B7 + 核心影子）`rc=0 / CHECKS=58 FAILURES=0`；无影子对照 `rc=4 / FAILURES=3`（`put_to_get_s=9.098`、`OLD_SID_FRAMES_AFTER_SUPERSEDE=150`、`PATCH_MARKS=0`）；B6 对照的 18 条红加影子后只剩 15 条（三条 S5 转绿）；11 行回归 + cross 行全 `rc=0`；
- §6 的四条期望全部达成：S5 三条转绿 ✔、B6 对照的 S5 同步转绿 ✔（余下 15 条是 B6 自身的 pause/resume 缺口）、gate9 产物入树 ✔、新指标用「`INTRO_FIRST put_to_get_s`」固化 ✔；
- §7 的边界要求已照办：本件动的是 `core/` 两个官方文件 + compose 两条挂载行，部署/回滚口径另立在 `CHANGES-B9.md` §4（脚本 `music-batch/tasks/_host_b9_deploy.sh`，默认 dry-run）。

**部署状态（2026-10-16 00:34:28 CST）**：修法 A + 在途批次作废**已部署到生产**（范围＝只上核心两件 `5bb3f075…` / `338cca5f…`；B7 音乐路由未动，仍是 R12-FINAL `96ddf454…`）。容器 `Up (healthy)`、`RestartCount=0`；宿主 `/opt/xiaozhi/patches/` 与容器同 sha；compose 两条 `:ro` 行落 107/108、头部 `# [16]` 注记落 37–43 行；取证 `music-batch/evidence/b9-deploy/deploy-evidence.txt`。回滚（约 30 s）：`sudo -n cp -a /opt/xiaozhi/docker-compose.cloud.yml.bak.20261016-003422 /opt/xiaozhi/docker-compose.cloud.yml && cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d xiaozhi-esp32-server`（或 `_host_b9_deploy.sh rollback`）。真机试听清单见 `music-batch/OPERATE-B9.md`（唯一剩余项）。

