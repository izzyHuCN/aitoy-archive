# es 并发定位（30 分钟盒）结论 —— 2026-10-12 22:2x

- 方法：临时装 ASR 入参探针（`sitecustomize.asr-probe.py`，sha256 `df245647d7828900…`；包裹 `ASRProviderBase.speech_to_text_wrapper`，记录每次调用的 `sid / frames / bytes / md5` 与返回文本 → 容器 `/tmp/asr-probe.log`），跑 3 台 es（Qwen 路径）并发，完事还原干净版 `sitecustomize.py`（`6b7d2cca354f7ec0…`）。
- 结果 A（75s）：3 台 **全绿**（es-08 4/4、es-09 5/5、es-10 5/5）；4 个会话入参 md5 互不相同（`0ca034ed`/`0f755037`/`80c86ca4`/`48987c82`），字节数 92,160–136,320，全部返回各自角色的正确西语。
- 结果 B（180s）：**34/34 回合有音（100%）**（11/10/13），探针 53 次 IN / 53 次 OUT，按 sid 归组无任何乱码或跨角色文本；个别 OUT 为空或半句＝同一会话的流式中间帧（正常）。
- **结论：并发串扰不再复现**（不采用「es 三台不同时对话」现场纪律，保留为观察项）。此前“3 台只 1 台正常”出现在 SSL 钩子未修 + Qwen 额度被卡的窗口。
- 还原核对：`sitecustomize.py` = `6b7d2cca354f7ec0…` ✓、容器内无探针日志残留 ✓、启动日志出现「urllib3 SSLContext 类替换已跳过」✓、healthz/OTA=200 ✓。
- 探针成本：约 0.02 元以内（es 三台 4 分钟 × 约 60 次 Qwen ASR）。