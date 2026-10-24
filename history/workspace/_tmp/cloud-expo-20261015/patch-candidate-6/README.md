# 候选 6 · 豆包 ASR「停止旗标」竞态修复（**待批准，未部署**）

日期：2026-10-13 · 目录：`C:\AITOY\_tmp\cloud-expo-20261015\patch-candidate-6\`
基线（= 线上文件）：`patch-candidate-5/REDACTED.patched.py`，sha256 `618449186400e835c6e17f9e94b7f1a840b673779e9e28f53704f56a892da0ca`

## 0. 一句话结论

上游 `listenMessageHandler.py:154` 用 `asyncio.create_task` **分离派发** `_send_stop_request()`；
当本回合会话已被回复链路（LLM+TTS）拖到「先拆完」时，这个迟到任务仍会把
`doubao_stream.py:269` 的 `_is_stopping` 立成 True，而唯一会清它的两处（`:256` 循环 finally、`:265` stop_ws_connection）
都不会再执行 ⇒ **下一回合**新建会话后 `doubao_stream.py:149` 的丢帧门恒为假，整回合音频被静默丢弃
（用户只听到沉默，服务端零报错）。候选 6 在**我们自有并只读挂载**的
`patches/REDACTED.py` 里加两处防护，离线验证 S0–S5 全部通过。

## 1. 现场取证（2026-10-13 13:24，万圣抽查 zh 抽测）

| 回合 | 时长 | 朝豆包上行字节 | 服务端识别结果 |
|---|---|---|---|
| T2 talk（正常） | 13:24:21–27 | **160,488 B** | `识别到文本` ✓ |
| T3 口令（失败） | 13:24:45–51 | **9,347 B**（仅连接+TLS+10 帧缓存回放） | 无 `识别到文本`、无 ERROR |
| T4 口令 ×3 遍 | 13:24:57–13:24:63 | 19,712 / 19,789 / 20,010 B | 每遍各自建连、各自 `识别到文本 开灯。` |

4 回合探针（wake→talk(pack)→cmd→cmd）：**T3 FAIL（stts=''、no_light_call）、T4 PASS（stt='开灯。'，light_calls ×2）**
⇒ 失败可复现且**会自愈**（死掉那回合自己的拆解把旗标清掉）。

## 2. 根因链（代码级）

1. `core/handle/textHandler/listenMessageHandler.py:154`（STREAM 分支）
   `asyncio.create_task(conn.asr._send_stop_request())` —— 分离任务，执行时机不受控；
   非 STREAM 分支（:155-162）直接 `await handle_voice_stop`，**故 Qwen/es 路径不涉及**。
2. `core/providers/asr/doubao_stream.py:267-269` `_send_stop_request` **第一句**即
   `self._is_stopping = True`（先立旗标，再尝试发结束帧）。
3. 丢帧门 `doubao_stream.py:149`：`if self.asr_ws and self.is_processing and not self._is_stopping:`
4. 旗标只有两处会清：`:256`（转发循环 finally）、`:265`（`stop_ws_connection`）——都要求会话还在拆。
5. 回复链路让 stop 迟到：`base.py:164`（`handle_voice_stop` 内）`self.stop_ws_connection()` 已把 asr_ws 置 None、
   is_processing 置 False、旗标复位；此后运行的停止任务把旗标重新立 True，**再无人清**。
6. 下一回合连接分支 `doubao_stream.py:74-76` **不复位**该旗标 ⇒ 整回合所有活动帧被 149 行挡掉，
   只有连接时回放的 10 帧缓存（`:122-136`）到得了豆包 ⇒ 与 T3 的 9.3 KB 完全吻合。

**产品影响**：角色刚说完话（有 TTS 回放）后，孩子紧接着说的下一句可能被整段丢弃，服务端无任何报错。
这正是万圣抽查「口令回合无识别文本」的原因。

## 3. 改动（见 `0001-doubao-stop-flag-race.diff`，unified n=4，+22 −0）

我们自有并只读挂载的文件：`/opt/xiaozhi/patches/REDACTED.py` → 容器内
`core/providers/asr/REDACTED.py`（docker-compose.cloud.yml:51）。

- **① 覆写 `_send_stop_request`**：`if self.asr_ws is None: self._is_stopping = False; return`，
  否则 `await super()._send_stop_request()`（会话存活时行为与线上完全一致）。
- **② `receive_audio` 兜底**：调用 `super()` 前，若 `audio_have_voice and not opened and not self.is_processing`
  （= 上游连接分支的触发条件，此刻任何 `_is_stopping=True` 只可能是陈旧值）则清一次旗标。

文件：135 行（v2 112 行），sha256 `457fe83695bd972df3bc2567341ad707b1f990a7065f0355828c525fc3c5f63c`。
`git apply --check -p1` 通过，实跑 `git apply` 后与 `.patched.py` **逐字节相等**。

## 4. 离线验证（`offline_verify2.py` → `offline_verify2.log`，exit 0，ALL PASS）

直接 import **真实上游文件**（`upstream_doubao_stream.py`，431 行，sha256
`ba5bfb455ecf961800ca8b66035bd8fd0f3e1b6e29e23b6732b53456e0d25dd0`）作为基类；
只有基类 `ASRProviderBase.receive_audio`（把帧塞进 `conn.asr_audio`）与 `websockets.connect` 为桩，
`parse_response` 脚本化替换（不涉及本次判定逻辑）。

| 用例 | 线上 v2 | 候选 6 v3 | 判定 |
|---|---|---|---|
| S0 上游 6 处关键行静态断言 | — | — | PASS |
| S1 陈旧旗标下一个会话 | 上行 11 帧 / **活动帧 0** | 上行 36 帧 / **活动帧 25** | PASS |
| S2 迟到 `_send_stop_request`（会话已结束） | 旗标被立成 **True** | 保持 **False** | PASS |
| S3 会话存活时 `_send_stop_request`（回归） | True + 1 帧 × 28 B | True + 1 帧 × 28 B | PASS |
| S4 现场两回合（回合1→拆会话→迟到 stop→回合2） | 回合2 **活动帧 0**（哑） | 回合2 **活动帧 25**（恢复） | PASS |
| S5 正常会话 + 请求体 | 36 帧 / 25 活动帧 | 36 帧 / 25 活动帧；初始化请求（reqid 归一化）等价、`construct_request` sha256 相同 | PASS |

## 5. 部署与回滚（**批准后**执行）

```bash
# 备份 → 落位 → 重启（宿主 8.138.210.26）
sudo cp /opt/xiaozhi/patches/REDACTED.py \
        /opt/xiaozhi/patches/REDACTED.py.bak-<ts>
sudo install -m 644 -o root -g root /tmp/REDACTED.patched.py \
        /opt/xiaozhi/patches/REDACTED.py
sudo docker exec xiaozhi-esp32-server sha256sum /opt/xiaozhi-esp32-server/core/providers/asr/REDACTED.py
sudo docker restart xiaozhi-esp32-server
```

回滚：把 `.bak-<ts>` 覆盖回去并 `docker restart`（单文件，无 DB 变更、无 compose 变更）。

## 6. 建议的验收（批准后）

1. 单台预热 zh-01（Doubao 路径）2 回合；
2. `diag_4turns.py` 4 回合探针（wake→talk(pack)→cmd→cmd）：修复后 **T3 也必须 PASS**；
3. 万圣抽查三语复跑（命令回合不再需要「跑两遍」兜底）；
4. 有需要再上 10 路 30 分钟轮次（非必须：本改动只碰停止旗标，不碰音频/计费路径）。

## 7. 影响面与风险

- 只影响 **豆包 STREAM** 路径（zh/en 设备的 ASR）；es 走 Qwen 非 STREAM 分支，不受影响也不被改动。
- 不碰计费/护栏（`ledger.reserve`、`block_circuit`、`close_client`）、不碰请求构造、不碰热词缓存（候选 5 的改动原样保留）。
- 最坏情形分析：若 `asr_ws` 非 None 的瞬间收到停止请求，行为与线上完全一致（委托 super）；
  若 `asr_ws` 为 None，线上行为是「把旗标留成 True 且什么都不发」，本改动是「保持旗标为 False 且什么都不发」——
  即只消除副作用，不改变发送行为。
