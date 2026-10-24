# 大项 2-4 / 2-5 实现前量测（容器内实测，只读）

日期：2026-10-15　装置：生产同版本容器（只读，未改任何生产文件）
探针：`music-batch/tasks/preflight_pause_probe.py`（9649 B，sha256 `cf712abf7cb514164a6c4cf327028ec6698d23a825133c05d174147c92b2728e`）
原始输出：`music-batch/evidence/preflight-out.txt`（2503 B，sha256 `0b314a6bb82a8b0966309a7b2bfbf1e2acf285a50743053b3620768646f1e9b5`）

## 1. 一句话

三项实现前量测已完成：**① 预取是硬需求**（同一 sid 连续入队时 300 帧零空档，一旦排空则每个边界多出 88–388 ms 停顿，随迟到量增长）；**② 停止在云侧是瞬时的**（`stop_sending()` 非阻塞、`reset()` 清队列，停止后 0 帧发出）⇒ 停→真静音的时延由**板端缓冲**决定，不由云端；**③ 分段成本很低**（每 6 s 段 ≈ 44 ms 解码 + ~5 ms 切片；整曲 5 分钟一次转 wav 仅 257 ms）⇒ 结论：**整曲转一次 wav、按字节切片**，不要每段起一次 ffmpeg。

## 2. 装置与隔离

| 项 | 值 |
| --- | --- |
| 容器 | `xiaozhi-esp32-server`（`ghcr.nju.edu.cn/xinnan-tech/xiaozhi-esp32-server:server_latest`，image id `sha256:93f5d4451fe43d0ed434772a8ff018fcfef64dbd554c5f367538f8da02260621`，3.46 GB） |
| app 根 | `/opt/xiaozhi-esp32-server`（Python 3.10.21；ffmpeg 7.1.5） |
| 生产音乐模块（本轮未写） | `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` = `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（= R12-FINAL，跑前跑后一致） |
| 探针摆入 | `/tmp/preflight/probe.py`，sha 与本地逐字一致（见上） |
| 只写目录 | `/tmp/preflight/`（src300.mp3 / seg6_24k.wav / seg60_24k.wav / s00–s49.wav / t30.wav / t300.wav / out.txt） |

探针**不 import 音乐模块**，只用框架真件：`core.handle.sendAudioHandle.sendAudioMessage` + `core.utils.audioRateController.AudioRateController`（由框架自建）+ `core.utils.util.audio_to_data_stream` + `core.utils.opus_encoder_utils.OpusEncoderUtils(16000,1,60)`；假 conn/FakeWS 只记录每帧的发送时刻与字节数。每一帧一次 `sendAudioMessage(conn, MIDDLE, frame, None, sid)`——与生产里 `_audio_play_priority_thread` 每帧一次调用的形态一致。

## 3. M1 段间空档（同一 sid、段长 6.0 s = 100 帧 × 60 ms、3 段）

| 用例（下一段入队时刻） | 帧数 | 跨度 ms | Δp50 ms | Δmax ms | >80 ms 空档 | 空档明细 ms |
| --- | --- | --- | --- | --- | --- | --- |
| 提前入队（每段 t+5.0 s） | 300 | 17640.5 | 60.1 | 61.2 | **0** | — |
| 略迟 30 ms（< 1 帧） | 300 | 18001.8 | 60.1 | 388.4 | 2 | 388.4 / 88.5 |
| 迟到 300 ms | 300 | 18542.3 | 60.1 | 660.1 | 2 | 660.1 / 358.8 |
| 迟到 1.5 s（无预取时的下载延迟） | 300 | 20942.4 | 60.1 | 1861.3 | 2 | 1861.3 / 1557.1 |

结论（按机制，`core/utils/audioRateController.py`）：

- `add_audio` 只在「队列为空 + 空档 ≥ 1 帧（`interval_ms`）」时才**重基时钟**：`start_timestamp = now − play_position`（`:59-71`）⇒ 播放位置连续、**绝不追赶**，因此**空档原样变成听感空档**。
- `check_queue` 每发一帧 `play_position += 60`（`:136`）；`stop_sending()` 只 `cancel()`、**不清队列**（`:181-190`）⇒ 生产里的 `_purge_playing_audio` 必须 `stop_sending()` + `reset()` 成对调用（B3 `code/aitoy_music_route.B3-CLOSE.py:2887`）。
- 实测两处停顿都在**段边界**上，且长度 ≈ 迟到量 + 约 1 帧（88.5 / 358.8 / 1557.1）或 ≈ 迟到量 + 约 6 帧（388.4 / 660.1 / 1861.3）；后者与「控制器被重建 ⇒ 前 5 帧立即发（`core/handle/sendAudioHandle.py` `PRE_BUFFER_COUNT=5`）后再等一个 300 ms 节奏窗」吻合。**两处停顿的精确归因未做到逐事件级**（探针只记发送时刻），但设计口径不受影响：**边界绝不能排空**。
- ⇒ **分段交付必须提前预取**：6 s 段 + 提前 1 s 入队时零空档；预取只有 44 ms（解码）+ 5 ms（切片）成本，占 6 s 的 0.8%，余量充足。

## 4. M2 stop → 静音（60 s 段 = 1000 帧，播放 2.0 s 时停）

| 指标 | 值 | 含义 |
| --- | --- | --- |
| `frames_sent_before_stop` | 39 | 2.0 s 内实际下发 39 帧（≈ 2.34 s 音频，含前 5 帧立即发） |
| `queue_depth_at_stop` | 961 | 停时控制器队列里还压着 961 帧 |
| `queued_seconds_at_stop` | 57.66 s | ≈ 整段剩余音频（帧 ≈ 数十字节，内存可忽略） |
| `frames_after_stop` | **0** | `stop_sending()` + `reset()` 之后**一帧都不再发** |
| `ms_stop_to_last_frame` | −25.17 ms | 最后一帧在 stop 调用前 25 ms 已发出 |
| `frames_in_last_300ms` | 5 | 停前 300 ms 内只发了 5 帧（60 ms 节奏） |
| `queue_after_reset` | 0 | `reset()` 确实清空队列 |
| `sender_task_done` | true | 发送任务确实结束 |
| `cancel_ms` | 1001.13 | **探针自身** `await asyncio.gather(producer)` 的等待，不是生产路径时延；`stop_sending()`/`reset()` 都是非阻塞调用（`audioRateController.py:181-196`） |

⇒ 云侧停止瞬时、无残留帧；听感上的「停→真静音」只受**板端缓冲**限制（云端 5 帧预缓冲 = 300 ms，板端 jitter buffer 待真机量）。这正是设计文档 offset 公式里 `−300(预缓冲) −200(余量)` 两项的依据之一。

## 5. M3 成本（拼 300 s / 4.8 MB / 128 kbps mp3 源）

| 指标 | 值 |
| --- | --- |
| 源 mp3 300 s | 4,801,140 B（128 kbps；若按 8 MB 上限仍需校验真实码率） |
| 整曲 `-t 300 → 24 kHz 单声道 wav` | **256.9 ms**，rc=0，14,400,078 B（48,000 B/s；6 s = 288,078 B） |
| 单次 `-t 30` | 76.9 ms，rc=0 |
| 50 次 `-ss k*6 -t 6`（每段一次 ffmpeg） | 合计 **3032.4 ms**；单次 p50 60.0 ms、max 66.8 ms；rc 全 0 |
| 框架解码 6 s 段（100 帧） | 43.9 ms |
| 框架解码 60 s 段（1000 帧） | 435.7 ms（≈ 7.3 ms/音频秒，线性） |
| 进程峰值 RSS | 65.8 MB |

⇒ 落地口径（写进设计）：**整曲只转一次 wav（257 ms / 5 分钟曲），之后每 6 s 段直接按字节偏移切片**（wav 头 78 B + 48,000 B/s），单段成本 = 切片 ~ms 级 + 解码 43.9 ms + 编码（含在解码内）≈ **50 ms / 6 s = 0.8%**；比「每段起一次 ffmpeg」快一个量级，也避免 50 次进程创建。带宽：下发按 opus 24 kbps（`OpusEncoderUtils.bitrate=24000`）≈ 3 KB/s ⇒ 5 分钟曲对板子约 0.9 MB、对云端下载 4.8 MB。

## 6. 对 `DESIGN-PAUSE-RESUME-FULLPLAY.md` 的落地改动

1. §3 方案 A 的「分段流式交付」保留 6 s 段与预取 2 段，但**预取纪律升级为硬约束**：下一段必须在当前段排空前入队（实测排空即产生 88–388 ms 可听停顿，随迟到量增长）。
2. §3 的取段实现改为「整曲转 wav 一次 + 字节切片」，把「每段 ffmpeg」的成本预期（60 ms）换成实测的「切片 + 44 ms 解码」。
3. 「停」的时延预期改为「云侧瞬时（0 帧残留），板端缓冲另计」；offset 公式的预缓冲项用实测的 5 帧 = 300 ms 佐证（板端 jitter buffer 待真机量）。
4. 带宽/内存口径按 §5 的数字写实：云端下载 ≈ 4.8 MB/曲（5 分钟 128 kbps）；板端下发 ≈ 0.9 MB/曲（opus 24 kbps）；wav 母本 14.4 MB/5 分钟（磁盘）；控制器队列内存 ≈ 1 段（帧仅数十字节）。

## 7. 仍必须真机才能量的三项

- 板端 jitter buffer 大小（决定 offset 的 `−300 ms` 是否够）与停→真静音的实际时延。
- AEC 后自播残留量级（决定播放期口令能否被识别）。
- 口令→云端的端到端时延（决定「灵敏」的主观评价）。

## 8. 复跑方法（只读）

```
# 本地 → 宿主 → 容器
scp -i C:/Users/26922/.ssh/aitoy-expo-key.pem \
    "C:\\AITOY\\_tmp\\takeover-20261013\\music-batch\\tasks\\preflight_pause_probe.py" \
    ecs-user@8.138.210.26:/tmp/_mv11/preflight/probe.py
bash /tmp/_mv11/_host_preflight_run.sh     # docker cp + setsid nohup python3（约 2 分钟）
bash /tmp/_mv11/_host_preflight_poll.sh 60 # 取 out.txt
```

注意：① 探针必须用 `OpusEncoderUtils(16000,1,60)`，传裸 `opuslib_next.Encoder` 会 `AttributeError: 'Encoder' object has no attribute 'encode_pcm_to_opus_stream'`；② `python3 -u` 才有实时输出（否则块缓冲）；③ 用 `case "$c" in *probe.py*)` 枚举 `/proc` 判断存活会匹配到检测脚本自己，需排除自身 pid。

## 9. 产出文件与 SHA256（本量测）

| 文件 | 字节 | sha256 |
| --- | --- | --- |
| `music-batch/tasks/preflight_pause_probe.py`（探针） | 9649 | `cf712abf7cb514164a6c4cf327028ec6698d23a825133c05d174147c92b2728e` |
| `music-batch/evidence/preflight-out.txt`（容器原始输出） | 2503 | `0b314a6bb82a8b0966309a7b2bfbf1e2acf285a50743053b3620768646f1e9b5` |
| `music-batch/evidence/PREFLIGHT-PAUSE-RESUME.md`（本文件） | 见清单 | 见 `music-batch/SHA256SUMS-PREFLIGHT.txt`（本文件不自指） |
| `music-batch/DESIGN-PAUSE-RESUME-FULLPLAY.md`（已按实测回填 §3/§7） | 15343 | `00a1e0a1b89bb8d4e9f8f51c632905c6713f1bae82d6e86e894a20662825b9c9` |

复跑装置（宿主脚本，均已跑通）：`music-batch/tasks/_host_preflight_run.sh`（摆入并后台启动）、`_host_preflight_poll.sh`（取输出）、`_host_preflight_fetch.sh` / `_host_preflight_fetch2.sh`（取得控制器源码与产物）、`_read_opus_enc.sh`（读 `util.py` 与 `opus_encoder_utils.py`）。
