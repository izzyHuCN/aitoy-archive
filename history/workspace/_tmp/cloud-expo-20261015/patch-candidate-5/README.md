# 候选 5：冷启动后稳态丢音的两个微补丁（待批准部署）

- 生成时间：2026-10-13 11:3x（Asia/Shanghai）
- 产地：C:\AITOY\_tmp\cloud-expo-20261015\patch-candidate-5\
- 适用对象：现场机 8.138.210.26 的 xiaozhi-esp32-server 容器（两个文件都是只读 bind-mount，替换宿主机文件即生效，需重启容器）
- 状态：**离线验证 PASS，尚未上线；等两件事——① 用户批准；② 火山 403 解除后跑完 3 分钟 A/B**（用户 m01124 明令：A/B 完成后把「per-frame 判定结论 + 微补丁 diff」发出来，批了再部署）

## 0. 一句话结论

轮 1b 的稳态丢音（82.0% 有音、191/1062 无音、服务端 84 次 `Timed out waiting for the next audio`）**主因是 Qwen 文件式 ASR 在 asyncio 主事件循环里同步跑 dashscope 调用**（实测单次 1.8–2.5 s，3 台 es 说话即反复钉死事件循环，拖住其余 7 路豆包流式 ASR 的音频收发）；**10-12 灯光批次的 per-frame 能力判定不是主因**（微秒级），但它确实在音频热路径上每帧重算，顺手一并修掉。两个补丁各自独立、可单独回滚。

## 1. 定量裁定（离线夹具，零成本、不联网）

工具：`offline_verify.py`（197 行；sha256 `dad8e6e0e81ffcd47e8fd579cb899cd2a11ddcf416de5549c712d510a84caa40`）
日志：`offline_verify.log`（sha256 `06e564f8bde8b891e95f5cf581da089ad05716afe70deeef75ce97d9e6e5e393`，exit=0）

### T1 —— 事件循环阻塞（对应补丁 B）

做法：把 dashscope 换成会 `sleep 1.5s` 的桩，正常协程每 50 ms 打一次心跳，量「同循环上心跳的最大间隔」。

| 版本 | recognize 耗时 | 同循环心跳最大间隔 |
|---|---|---|
| 线上现状（lockfix `2a19ed7f`） | 1.500 s | **1.500 s** |
| 补丁 B | 1.500 s | **0.063 s** |

⇒ 现场版本每识别一句就把整个 asyncio 事件循环独占 1.5 s（真实环境 1.8–2.5 s）；补丁 B 把它挪到工作线程，主循环只剩约一个心跳周期的抖动。两版识别文本相同。

### T2 —— per-frame 能力判定（对应补丁 A）

做法：100 帧音频、第 61 帧首次有声，统计 `conn.mcp_client.name_mapping` 被访问次数，并逐字节比对注入热词后的请求体。

| 版本 | name_mapping 访问次数 | 构造出的请求数 | corpus sha1 | corpus 字节 |
|---|---|---|---|---|
| 线上现状（`a480943d`） | **100**（每帧一次） | 40 | `ad9ee319aa809f6c` | 25840 |
| 补丁 A | **2**（首次 + 首个有声帧） | 40 | `ad9ee319aa809f6c` | 25840 |

⇒ 请求逐字节等价（corpus 为 en 热词 20 条），只是把每帧一次的字典扫描 + 热词元组重建降到每会话两次。**这一项单独不足以解释 11% 丢音**，属于热路径优化。

## 2. 补丁 A：REDACTED.py —— per-frame 判定改会话级缓存

- 基线（线上 = 本地 repo 同文件，逐字节相同）：`a480943d302e882f0799787670192620eadd8a2d748d18c285544d8ba99dfbd4`
- 产物：`REDACTED.patched.py`（112 行），sha256 `618449186400e835c6e17f9e94b7f1a840b673779e9e28f53704f56a892da0ca`
- 线上路径：容器内 `/opt/xiaozhi-esp32-server/core/providers/asr/REDACTED.py`；宿主机挂载源 `/opt/xiaozhi/patches/REDACTED.py`（宿主机文件与本地 repo 版一致）

```diff
--- a/core/providers/asr/REDACTED.py
+++ b/core/providers/asr/REDACTED.py
@@ -71,11 +71,21 @@
                 self._cost_audio_credit_ms = credit - needed
             except CostLimitError:
                 await close_client(conn, 'ASR development usage cap')
                 return
-        client = getattr(conn, "mcp_client", None)
-        capable = client is not None and "self.light_ring.set" in client.name_mapping.values()
-        token = _lighting_context.set(session_hotwords(conn) if capable else None)
+        # 2026-10-13（验收轮 1b 丢音定位）：热词/能力判定从「逐帧」改为「每次会话开头算一次」。
+        # receive_audio 每个音频帧都会被调用（10 路规模下每秒数百次），而热词只在本次会话
+        # 的 construct_request（首个有声帧触发）里用一次；原实现每帧都扫
+        # mcp_client.name_mapping 并重建热词元组。改为：缓存命中则沿用，仅在
+        # ① 首次调用 ② 换了连接对象 ③ 新会话的首个有声帧（not opened and audio_have_voice）
+        # 时重算 —— 与原来在 construct_request 之前一刻重算的语义一致。
+        cache = getattr(self, "_aitoy_lighting_cache", None)
+        if cache is None or cache[0] is not conn or (audio_have_voice and not opened):
+            client = getattr(conn, "mcp_client", None)
+            capable = client is not None and "self.light_ring.set" in client.name_mapping.values()
+            cache = (conn, session_hotwords(conn) if capable else None)
+            self._aitoy_lighting_cache = cache
+        token = _lighting_context.set(cache[1])
         try:
             result = await super().receive_audio(conn, pcm_frame, audio_have_voice)
             if pcm_frame and audio_have_voice and not opened:
                 if getattr(self, 'asr_ws', None) is None:
```

判定条件必须是「新会话的第一个有声帧」(`audio_have_voice and not opened`)；只用 `not opened` 会退化——静音帧里 `asr_ws` 仍为 `None`，会逐帧重算（首版即如此，已修正并由 T2 的「2 次」验证）。

## 3. 补丁 B：qwen3_asr_flash.py —— dashscope 调用移出事件循环

- 基线（线上 = cloud-deploy lockfix 副本）：`2a19ed7f629eba686ee6d804951d0e681efb8935438df29b49d5a68114e379be`
- 产物：`qwen3_asr_flash_guarded.patched.py`（202 行），sha256 `9f76bd0bff7585511f1118f10939764a611dad1f7e158a0da6bb1a5bc9406897`
- 线上路径：容器内 `/opt/xiaozhi-esp32-server/core/providers/asr/qwen3_asr_flash.py`；宿主机挂载源 `/opt/xiaozhi/patches/qwen3_asr_flash_guarded.py`
- 语义不变：`_DS_LOCK` 串行化保留（dashscope 侧并发限制照旧生效）、请求构造与异常分支一字未动

```diff
--- a/core/providers/asr/qwen3_asr_flash.py
+++ b/core/providers/asr/qwen3_asr_flash.py
@@ -5,8 +5,10 @@
 新增（本文件）：付费识别前按音频毫秒预留到同一账本（kind=qwen_asr_ms）；熔断打开或超限时
 直接返回 ("", file_path)、不调用 dashscope；没有音频文件时不计量。
 
 生效方式：docker-compose.cloud.yml bind-mount -> core/providers/asr/qwen3_asr_flash.py:ro
+
+2026-10-13 候选 5：把同步阻塞的 DashScope 调用整体移入 asyncio.to_thread（丢音定位修复）。
 """
 import os
 from typing import Optional, Tuple, List
 import asyncio
@@ -103,8 +105,29 @@
         except CostLimitError as error:
             logger.bind(tag=tag).error(f"[aitoy] Qwen ASR 开发用量上限拦截，本次付费识别未发出: {error}")
             return "", file_path
         return await self._aitoy_upstream_speech_to_text(opus_data, session_id, artifacts)
+
+    def _aitoy_blocking_recognize(self, messages, asr_options) -> str:
+        """同步阻塞的 DashScope 调用 + 拉流；只由 _aitoy_upstream_speech_to_text
+        通过 asyncio.to_thread 调用，绝不直接在事件循环里执行（2026-10-13）。"""
+        dashscope.api_key = self.api_key
+        with _DS_LOCK:
+            response = dashscope.MultiModalConversation.call(
+                model=self.model_name,
+                messages=messages,
+                result_format="message",
+                asr_options=asr_options,
+                stream=True
+            )
+            full_text = ""
+            for chunk in response:
+                try:
+                    text = chunk["output"]["choices"][0]["message"]["content"][0]["text"]
+                    full_text = text.strip()
+                except Exception:
+                    pass
+        return full_text
 
     def prefers_temp_file(self) -> bool:
         return True
 
@@ -152,31 +175,18 @@
             # 如果指定了语种，添加到选项中
             if self.language:
                 asr_options["language"] = self.language
             
-            # 设置API密钥
-            dashscope.api_key = self.api_key
-            
-            # 发送流式请求 + 拉流（2026-10-12 起整体串行化，见模块顶部 _DS_LOCK 说明）
-            with _DS_LOCK:
-                response = dashscope.MultiModalConversation.call(
-                    model=self.model_name,
-                    messages=messages,
-                    result_format="message",
-                    asr_options=asr_options,
-                    stream=True
-                )
-
-                # 处理流式响应
-                full_text = ""
-                for chunk in response:
-                    try:
-                        text = chunk["output"]["choices"][0]["message"].content[0]["text"]
-                        # 更新为最新的完整文本
-                        full_text = text.strip()
-                    except:
-                        pass
-
+            # 2026-10-13（验收轮 1b 丢音定位）：整段同步调用移出事件循环。
+            # 依据：core/providers/asr/base.py 的 handle_voice_stop 在主事件循环上
+            # await speech_to_text，而 dashscope 的「上传 + 取证书 + 拉流」全是同步阻塞
+            # （实测单次 ~1.8–2.5s）。3 台 es 板同时说话时，事件循环被反复占用 2s，
+            # 其余 7 路（豆包流式 ASR）的音频收发被拖住，豆包服务端报
+            # "Timed out waiting for the next audio" —— 即验收轮 1b 的 ~11% 稳态丢音。
+            # 语义不变：_DS_LOCK 串行化保留（连同加锁一起挪进工作线程），请求构造不变。
+            full_text = await asyncio.to_thread(
+                self._aitoy_blocking_recognize, messages, asr_options
+            )
             return full_text, file_path
                 
         except Exception as error:
             text = redact(error)
```

## 4. 部署与回滚（批准后执行）

部署（宿主机上，逐文件）：

```bash
# 1) 备份现场
sudo cp -a /opt/xiaozhi/patches/REDACTED.py      /opt/xiaozhi/patches/REDACTED.py.bak-20261013
sudo cp -a /opt/xiaozhi/patches/qwen3_asr_flash_guarded.py   /opt/xiaozhi/patches/qwen3_asr_flash_guarded.py.bak-20261013
# 2) 落新文件（按 SHA256SUMS.txt 校验收到的字节）
sha256sum REDACTED.patched.py     # 期望 618449186400e835...
sha256sum qwen3_asr_flash_guarded.patched.py  # 期望 9f76bd0bff758551...
sudo install -m 644 REDACTED.patched.py    /opt/xiaozhi/patches/REDACTED.py
sudo install -m 644 qwen3_asr_flash_guarded.patched.py /opt/xiaozhi/patches/qwen3_asr_flash_guarded.py
# 3) 重启容器（先单台预热再全开，见现场 SOP）
sudo docker restart xiaozhi-esp32-server
```

回滚：把 `.bak-20261013` 覆盖回去并重启容器即可；两个补丁互不依赖，可只回滚一个。

## 5. 尚未完成的一步：3 分钟 A/B（被火山 403 阻塞）

- Arm A（定向回滚 doubao 单文件）11:12:07 起车即失败：10 台夹具全部 `ws_closed`，容器日志 11:12:13–11:12:18 连续 `建立ASR连接失败: server rejected WebSocket connection: HTTP 403` / `建立TTS会话失败: HTTP 403`，随后触发我方 `TTS retry circuit open` 护栏（fail-closed，未产生付费重试风暴）。
- 截至 11:3x 最近 30 分钟仍有 6 条 HTTP 403 ⇒ **火山侧未恢复，A/B 不能进行**；需先解决账号侧 403（与 10-11 欠费事件同形）。
- A/B 预期成本 ≈0.05 元/轮（Arm A 这次实际 0 回合）。
