# DEP-KNOWN-DEPS — 已知依赖与持久化缺口（音乐 B6 批，2026-10-15 夜）

本文件回答待办单 `发给主Harness_重新接手核对与门禁入口_20261015.md:38` 的要求：
「Claude 16:49 的机器狗 TTS 成功依赖容器可写层 `edge-tts==7.3.1`；现容器 StartedAt=`2026-10-15T10:05:49.484591004Z`，版本实读为 7.2.6。
记录部署影响与持久化缺口，不沿用旧成功结论。不要为音乐门禁擅自升级共享库或再改狗绑定；后续部署包必须明确已知依赖保护/未解决项。」

结论先说：**16:49 的成功是探针级结论，从未落地**。本轮音乐批未升级任何共享库、未改狗绑定；狗声当前仍走共享 edge-tts 7.2.6，即仍处于上游握手不通的状态。

## 1 实查事实（2026-10-15 夜，只读；容器 + 宿主两侧）

| 项 | 实读值 | 方式 |
| --- | --- | --- |
| 容器 StartedAt | `2026-10-15T10:05:49.484591004Z` | `docker inspect --format '{{.State.StartedAt}}'` |
| 共享 edge-tts 版本 | **7.2.6** | 容器内 `python3 -m pip show edge-tts` |
| 安装位置 | `/usr/local/lib/python3.10/site-packages/edge_tts` | 同上 |
| 依赖 | `aiohttp, certifi, tabulate, typing-extensions`；`Required-by:` 空 | 同上 |
| pip | 26.2.1 | 同上 |
| 容器 `core/providers/tts/` 狗件 | **只有 `dog_r1_edge.py`（638 B，10月14 23:24）**；无 `dog_r1_edge731.py`、无 `dog_edge_vendor731/` | 容器内列目录 |
| 私有 7.3.1 候选（容器） | `import core.providers.tts.dog_edge_vendor731` → `ModuleNotFoundError: No module named 'core.providers.tts.dog_edge_vendor731'` | 容器内 python3 -c |
| 宿主 `/opt/xiaozhi/patches/` 狗件 | 同样只有 `dog_r1_edge.py`（638 B，10月14 23:24） | 宿主列目录 |

⇒ **7.3.1 候选从未持久落地**。先前「容器可写层丢失」的说法应订正为：**候选未部署，且其落地方式本来就是 `docker cp`（容器 recreate 即丢）**。

`dog_r1_edge.py` 正文 = 薄子类（非 7.3.1 兼容层）：docstring 「Little Star's R1 raw voice; separate provider, no shared toy pitch recipe」；
`from core.providers.tts.edge import TTSProvider as EdgeProvider`；`class TTSProvider(EdgeProvider)`，`__init__` 设 `self.recipes = []`、`self.loudness = -18.0`。

## 2 挂载与持久化事实

`docker inspect --format '{{json .Mounts}}'`：`/opt/xiaozhi/patches/*` **全部为 ro bind mount**，含
`edge_tts_postprocess.py → core/providers/tts/edge.py`、`dog_r1_edge.py → core/providers/tts/dog_r1_edge.py`、
`aitoy_tts_fx.py`、`connection.py`、`openai_llm_guarded.py`、`listenMessageHandler.py`、`receiveAudioHandle.py`、
`qwen3_asr_flash_guarded.py`、`REDACTED.py`、`REDACTED.py`、`voice_fx.json`、
`aitoy_wake_words.json`、`agent-base-prompt.txt` 等；**唯一 rw 挂载 = `/opt/xiaozhi/models/vosk-model-small-es-0.42`**。

方法坑：`docker inspect --format '{{.GraphDriver.Name}}'` 报 `map has no entry for key "GraphDriver"` —— 该键在 inspect 顶层，不在该模板上下文里；查存储驱动要换取法（`docker inspect` 原始 JSON 顶层 `.GraphDriver`）。

## 3 上游问题与候选方案（`dog-edge-compat-candidate/HANDOFF.md`，45 行）

- 现象：旧独立 provider `dog_r1_edge` 走共享 edge-tts 7.2.6 时，上游 WebSocket 握手 **HTTP 403**。
- 7.3.1 相对 7.2.6：`Sec-MS-GEC-Version` 1→2 + DRM 算法实质更新 + locale Date 解析修复。
- 候选做法（未实施）：不改共享库、不 pip 升级；把官方 7.3.1 wheel 原样提取成私有包 `dog_edge_vendor731`
  （包名 `core.providers.tts.dog_edge_vendor731`，相对导入），新 provider 文件 `dog_r1_edge731.py`（新唯一 type `dog_r1_edge731`）；
  不换 `sys.modules`、不 monkeypatch。
- 冻结 SHA：wheel 7.2.6 = `5e46b41bbc44f71eff6b7121a88194586835adaedbd07bfe02600673235162b0`；
  wheel 7.3.1 = `2a3c79d6235a7a736d681233823ce5492e829b43eb47beae49aa181237a8f9a4`；
  `dog_r1_edge731.py` 内容 SHA = `46c414022869acbf7f19ac8df9eb80047c15c35c49a9c65812c0f545f43c9e14`。
- HANDOFF §5 明说：为未来 recreate 持久化，要在 compose **只追加**这两个专属只读挂载，**不在本轮执行 recreate**。

## 4 持久化缺口与代价（若要真正启用 7.3.1）

- 方式 A（临时，容器可写层）：`sudo -n docker exec xiaozhi-esp32-server python3 -m pip install --no-cache-dir edge-tts==7.3.1`
  ⇒ 只写容器可写层，**recreate 即丢**；还会替换共享 `edge_tts` 包，影响所有使用它的 provider（玩具与狗共用），
  属于「为狗改共享库」，与本轮纪律冲突，**不建议**。
- 方式 B（持久，推荐路线）：把 `dog_edge_vendor731/` 与 `dog_r1_edge731.py` 放到宿主独立路径，
  compose **只追加**两个 ro 挂载（vendor 目录挂到 `core/providers/tts/dog_edge_vendor731/`、文件挂到 `core/providers/tts/dog_r1_edge731.py`），再 recreate。
  代价：**recreate 会重建整个容器**，任何其他写在可写层的东西（如历史 `docker cp` 进去的文件）都会丢；
  挂载项由当前容器实查得出，追加前需再核一遍 compose 与现网容器的一致性，**本轮不执行**。
- 后续部署包必须显式带：①所选持久化路线与其代价；②recreate 前的可写层清点（有哪些文件只存在于可写层）；③落地后的真机复验（狗说一句话）；
  ④**不得沿用 16:49 的旧成功结论**。

## 5 与本轮音乐批的关系（保护口径）

- 音乐口令层 B6 只改 `patches/aitoy_music_route.py`（同为 ro bind mount 模式），**不触碰** edge-tts、`dog_r1_edge.py`、`dog_edge_vendor731` 或任何 TTS provider。
- 门禁前后两处生产锚点均为 `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（192341 B，mtime `2026-10-15 18:05:47`）：
  容器内 `/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` 与宿主 `/opt/xiaozhi/patches/aitoy_music_route.py` 同 SHA。
- 全程零 `pip install`、零 provider 改动、零狗绑定改动；容器门禁全部在 `/tmp/b6-gate` 独立装置内跑假上游，不产生真实 Jamendo/TTS/ASR/LLM 诊断轮。
