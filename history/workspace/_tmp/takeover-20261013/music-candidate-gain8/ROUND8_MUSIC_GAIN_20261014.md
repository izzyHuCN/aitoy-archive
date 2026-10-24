# ROUND8：云端音乐/BGM 音量收口（单文件热修，仅降音乐）

日期：2026-10-14（部署窗口：空闲门通过后立即执行）
授权：用户明确「只降云端音乐/BGM 音量，其余任何音量都不用改」，并授权本单按原空闲门部署。
状态：候选、离线证据、部署脚本、复核脚本均已就绪；部署见 §7。

## 1. 改动是什么（只做一件事）

在音乐模块自己的 ffmpeg 转码路径上，给**从 Jamendo 取回的音乐 PCM** 加一个线性增益：

- 文件：/opt/xiaozhi/patches/aitoy_music_route.py（**唯一**被改的文件）
- 方法：trim_to_wav(..., gain=None) 内 filters = ["-af", "volume=%.6f" % clamp(gain)]，且
  **仅当 gain is not None and gain < 1.0** 才插入该滤镜；*filters 放在 -t <秒> 之后、-ac 之前。
- 默认值 0.25（约 −12.04 dB），环境开关 AITOY_MUSIC_GAIN；范围夹到 [0, 1]，**结构上不可能放大**；
  空值 / 非法 / NaN / ±inf 一律回落 0.25；未设置开关时就是 0.25（本轮容器内不设该变量）。
- 只影响音乐 FILE 通道；引导语、失败句、停止确认句仍走原对话音量与原文案，参数一字未动。

**口径**：这是「音乐文件增益 25%」，不是「设备音量 25%」，也不承诺主观响度恰好降 25%。

## 2. 交付物与哈希

| 项 | 值 |
| --- | --- |
| PREV（部署前现役，已冻结） | 6eeed7bc5190b0f06dd55d7f5c7af750d205c8f281220b8ba896f00444e75807（104869 B，2150 行） |
| 候选（本次安装） | 8f1642d9a7081fddc78523d41cc7c5f29ee9813a879335fd7bd25617e82b856a（109630 B，2220 行） |
| diff | round8_gain_only.diff 8998 B / 7 hunks / +76 −5 / 6c644d17eb8dcf0588a9a29522ce817e0f84541b86afc7c1f909744c5223c950 |
| 测试桩兼容 diff | selftest_stub_gain.diff（只改测试里假 slow_trim 的签名与透传） |

## 3. 独立证明（不依赖生成器）

_apply_round8_diff.py 自己解析 diff，正向打到 PREV、反向打到候选，两次都必须逐字节重构出对方：

    forward  : PREV + diff == 候选  (109630 bytes)
    backward : 候选 - diff == PREV  (104869 bytes)
    新增行自证：仅增益/计时相关；set_volume/audio_speaker 只出现在注释里
    APPLY OK forward/backward byte-identical

## 4. 影响面与测量（真实 ffmpeg，非模拟）

新增套件 tests/selftest_music_gain.py：**GAIN PASS 105/105**。要点：

- 幅值：同一段 40 s 素材经真 trim_to_wav，gain=0.25 相对 gain=None 的峰值/RMS 比 ≈ 0.25（±0.02）；
  gain=1.0 与原样等幅等长；gain=0.0 为静音；输出无削顶。
- 格式：三者均 24000 Hz / 单声道 / 16 bit，时长 29.5–30.1 s（30 秒夹限不变）。
- 文本与队列：与 PREV 同一句请求对比，TEXT 引导文案**逐字一致**、DTO 种类序列一致、音乐 FILE **恰好一份**；
  失败路径（0 候选）两边文案逐字一致、不落账、不发 FILE。
- 台账：键集合**仅**新增 {gain, download_bytes, timings_ms, timings_note}；license_ccurl、sampling 等原字段保留。
- 静态：AST 级检查确认代码里没有 set_volume / audio_speaker 调用，增益只有一个调用点 gain = music_gain()。

## 5. 顺带并入的小改动：启动延迟分相位毫秒（只读诊断）

timings_ms = {probe, download, transcode, ready} 记录「探测/页查询 → 下载 → 转码 → 可交付」四相位；
timings_note 明确写明 **30 秒是音频时长硬上限，不是启动超时保证**，且 ready 不含 TTS 线程编码 opus 与板端播放。
这些字段只为下一首真实点播时给用户「约 20 秒」的对账用，本轮不改随机策略、不改限流、不新增 API 诊断轮。

## 6. 回归（八步全绿，transcripts 见 evidence/）

| 步骤 | 结果 |
| --- | --- |
| 01 独立 diff 校验器 | APPLY OK（正反双向逐字节） |
| 02 selftest_music.py | SELFTEST PASS 263/263 |
| 03 test_music_round4.py | ROUND4 PASS 72/72 |
| 04 review_concurrent_claim_repro_codex.py | stt_order=['NEW'] old_overwrote_new_sid=False |
| 05 selftest_music_gain.py | GAIN PASS 105/105 |
| 06 selftest_music_intent.py | INTENT PASS 148/148 |
| 07 integration_starttochat_music.py | INTEGRATION_MUSIC PASS 85/85 |
| 08 check_logger_placeholders.py | LOGGER_CHECK PASS 6/6 |

测试桩说明：selftest_music.py 里 P62 用的假 slow_trim 只接受旧签名，候选多了一个 gain 关键字后会
TypeError，导致 P62b/d/e/f 报 FAIL——那时测的是**假函数签名不匹配**，不是回合失效语义。修法是给假函数
补 gain=None 并原样透传给真 trim_to_wav，断言语义一字未改；该改动单独留 selftest_stub_gain.diff 存档。

## 7. 部署与复核（脚本已就绪，按原空闲门）

1. _deploy_music_gain8.sh：前置硬门 —— 候选 sha/大小、现役模块必须等于 PREV、hook/compose/.env 冻结哈希、
   容器内 AITOY_MUSIC_GAIN 必须未设置、ESTABLISHED_800X=0、近 2 分钟零业务日志、voice healthy。
2. 唯一备份目录 chmod 700（模块/hook/compose/.env + 部署前 5000 行日志 + BACKUP-SHA256.txt），并校验备份模块 == PREV。
3. cat 原地覆盖模块（保 inode，patches 是单文件 bind mount），写后 sha 必须等于候选。
4. docker compose config -q → 仅 up -d --force-recreate --no-deps xiaozhi-esp32-server；等 healthy。
5. 宿主 vs 容器 sha 对账（两处都必须等于候选）；随后在容器内跑 _parse_check_gain8.py：
   增益矩阵 13 例（默认/0/0.25/1/1.0/2.0 夹紧/−0.5 夹紧/非法/空/nan/inf/极小值）+ trim_to_wav 签名
   含 gain 且默认 None + 少量意图正负例 + hook 绑定。
6. _verify_gain8.sh 只读复核：四容器健康、healthz、邻居模块 sha 未变、数据面账本与音频文件数未变（不清账本）。

## 8. 边界与未验证项

- **主观响度**：0.25 是首板试听起点，需要用户实际听一次；若仍偏大/偏小，只改 AITOY_MUSIC_GAIN 的值即可（不必改代码）。
- 本轮**不改**设备音量、对话 TTS 音量、唤醒问候、触摸提示音、本地提示音、灯控、固件，也不改其它 FILE 通道。
- 「约 20 秒启动延迟」与「引导语被念两遍」都不在本改动范围内：前者等下一首真实点播用 timings_ms 对账，
  后者仍是只读追踪任务（需要同一 session/sid 的合成与下发证据）。
- 第二首/换曲/停止的真机体验仍等 Codex 新口令，本轮不追加真实 API 诊断轮。

## 9. 复现

    cd C:/AITOY/_tmp/takeover-20261013/music-candidate-gain8
    python _apply_round8_diff.py          # 双向逐字节校验
    python _run_all_round8.py             # 八步全量复跑（transcripts 落 evidence/）
    python _mk_sha256sums.py && python _check_sums.py
