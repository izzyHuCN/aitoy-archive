# 归档：候选 6（豆包 ASR 停止旗标竞态）部署 — 2026-10-13 14:31 (+08)

## 目的
修掉「万圣抽查口令回合零 ASR 文本」的根因：上游 `listenMessageHandler.py:154`（STREAM 分支）以
`asyncio.create_task(conn.asr._send_stop_request())` 分离派发；`core/providers/asr/doubao_stream.py:267-269`
的 `_send_stop_request` **第一句**即 `self._is_stopping = True`。当本回合会话已被
`base.py:164 stop_ws_connection()` 收掉（asr_ws 置 None、旗标复位）后，这个迟到任务仍把旗标重新立起，
而唯一会清它的两处（`doubao_stream.py:256` 转发循环 finally、`:265` stop_ws_connection）都不会再执行
⇒ **下一回合**新建会话后 `doubao_stream.py:149` 的门
`if self.asr_ws and self.is_processing and not self._is_stopping:` 恒假，整回合音频被静默丢弃
（实测该回合朝豆包上行仅 9,347 B，正常回合 160,488 B；服务端零报错）。

## 改动（仅自有只读挂载件 patches/REDACTED.py，+22 −0）
1. 覆写 `async def _send_stop_request(self)`：`if self.asr_ws is None: self._is_stopping = False; return`，否则 `await super()._send_stop_request()`；
2. `receive_audio` 调 super 前：`if audio_have_voice and not opened and not self.is_processing: self._is_stopping = False`（新会话即将建立时清陈旧旗标）。

## 哈希
- before（候选 5 版，本次回滚目标）`before/REDACTED.py`：`618449186400e835c6e17f9e94b7f1a840b673779e9e28f53704f56a892da0ca`（5,802 B）
- after（候选 6 v3）`after/REDACTED.py`：`457fe83695bd972df3bc2567341ad707b1f990a7065f0355828c525fc3c5f63c`（7,613 B）
- 线上备份副本：`/opt/xiaozhi/patches/REDACTED.py.bak-20261013-1435`（= before）

## 部署命令（已执行）
```bash
sudo install -o root -g root -m 644 REDACTED.patched.py /opt/xiaozhi/patches/REDACTED.py
sudo docker restart xiaozhi-esp32-server      # 14:31:45 (+08)，20 s 后 healthy
```
容器内验证：宿主/容器同哈希 `457fe836…`；容器内 `python3 -c` 断言
`ASRProvider._send_stop_request.__module__ == 'core.providers.asr.REDACTED'`、
`inspect.getsource(...)` 含 `_is_stopping = False` ⇒ 覆写生效（非上游基类实现）。

## 回滚
```bash
sudo install -o root -g root -m 644 /opt/xiaozhi/patches/REDACTED.py.bak-20261013-1435 /opt/xiaozhi/patches/REDACTED.py
sudo docker restart xiaozhi-esp32-server
```

## 离线验证（部署前）
`patch-candidate-6/offline_verify2.{py,log}`（sha256 `91522c27…` / `0b01de7b…`）：直接 import 真实上游
431 行 `doubao_stream.py` 作基类，S0–S5 ALL PASS —— S1 陈旧旗标下一会话 v2 活动帧 0 ↔ v3 25；
S2 会话结束态 `_send_stop_request` v2 旗标 True ↔ v3 False；S4 现场两回合 v2 第二回合哑 ↔ v3 恢复；
S5 正常会话 `construct_request` sha256 不变。
