# 音乐总批：六项 objective 覆盖审计（冻结候选 B7 + B9 核心两件）

- 日期：2026-10-16（Asia/Shanghai）。性质：**审计成文**——不改交付件、不入 `SHA256SUMS-B9B7.txt` 交付面、不上传 `/tmp/final-deploy/`。
- 机检证据：`music-batch/evidence/objective-coverage-b7-frozen.txt`（7622 B / sha `f32b5bc090991f16e03b4db58d5115dfb90c6ccb717540a57465b16401330fca`，`CHECKS=27 FAILURES=0 SUITES_OK=True RESULT=PASS`）。

## 0 被审对象（= 部署目标，均未部署）

| 角色 | 文件 | sha256 | 字节 |
| --- | --- | --- | --- |
| 路由（B7-PAUSE = B6 + 尾部持有） | `music-batch/code/aitoy_music_route.B7-PAUSE.py` | `a4d907e3f1aa1de90027295bda83455f1c9a5b525882b1395dc9dcb735d22fef` | 271171 |
| 核心①（`sendAudioHandle.py`） | `xiaozhi-server/patches/sendAudioHandle.B9-CORE.py` | `5bb3f075f5e59ec2cda6a924bea6e4ee1c789681a89e3253aa22796db29e90f3` | 14585 |
| 核心②（`audioRateController.py`） | `xiaozhi-server/patches/audioRateController.B9-CORE.py` | `338cca5ff0fc4599117f78f31029017a65e48392567e187392c79eed3b5c3a68` | 8748 |

生产仍是 R12-FINAL `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` / 192341 B；B9 核心两件已于 2026-10-16 00:34:28 CST 部署（本轮不动）。

## 0b 一句话

六项里 **① 只差一个窗口**（apply 一次）；**②③④⑤⑥ 已在冻结候选里实现**，本轮又用**冻结字节**重跑了一遍离线装置：27 条机检 0 失败 + 五套件 1365 条判据全 PASS（退出码 0）。

## 1 逐项对照

### ① 部署 + 回报（待窗口）

- 需求：B7 + B9 核心两件统一部署一次，部署后复核并回报（可回滚）。
- 交付面：`DEPLOY-B9B7.md`（31218 B / `bb06c385…`）+ `SHA256SUMS-B9B7.txt`（9031 B / `9c080f6f…`，33 载荷 + 4 参照）+ 暂存面 33/33 核对（`evidence/final-deploy/staged-manifest-sweep-0143.txt` 8591 B / `3ea9b638…`）。
- 一条命令：`sudo -n bash /tmp/final-deploy/_host_window_run.sh go`（4808 B / `1e90cfce…`）⇒ 内部 plan → apply → verify → `_host_post_deploy_check.sh --expect-deployed`；
  四标记判据 `FINAL_PLAN_DONE` / `FINAL_DEPLOY_OK` / `FINAL_VERIFY_OK` / `POSTDEPLOY_OK verdict=DEPLOYED_B9B7`；退出码 0/4/5/6/7；apply 失败自动五步回滚（`AUTO_ROLLBACK_OK` 或 `AUTO_ROLLBACK_FAILED step=…`）。
- 状态：**待负责人给空闲窗口时间段**。01:25:27 CST 已在生产主机只读实跑 `dry` rc=0（生产零写入）。

### ② 文案去承诺型措辞（B1 = 文案打磨）

- 需求：对外话术不承诺时点/时长，说真实状态与区间。
- 落点：候选 :273-:310 的 21 条 `*_ZH` 常量（LOADING_ZH :273、LOADING_GENRE_ZH :274、SLOW_ZH :276、NO_RESULT_ZH :278、FAIL_ZH :279、STOPPED_ZH :280、PAUSED_ZH :283、RESUMING_ZH :284、RESUME_GONE_ZH :285、RELEASE_TIMEOUT_ZH :288、SETTLE_TIMEOUT_ZH :291、INTRO_LATE_ZH :294、COMBINE_EMPTY_ZH :295、NO_PLAYABLE_ZH :296、ALL_RECENT_ZH :297、PROBE_BUSY_ZH :299、UNCONFIRMED_ZH :301、RESUME_ZH :307、UNKNOWN_MOOD_ZH :308、UNKNOWN_GENRE_ZH :309、UNKNOWN_BOTH_ZH :310）。
- 机检：`evidence/COPY-TABLE-B1.md` 18 行 → 18 条**旧**文案 0 命中；17/18 条**新**文案逐字命中；唯一例外 `RESUME_ZH`（B1「我这边还不能接着放上一首，想听什么直接说。」）由 B4 有据改写为「现在没有可以接着放的曲子，想听什么直接说。」
  （依据 `CHANGES-B4.md:30`：B4 之后真续播已存在，旧句不再成立）⇒ 审计按**例外表**处理：要求现行文本在盘、B1 文本不在盘。
- 承诺词黑名单 13 个（`等会儿/待会儿/过一会儿/稍后/一会儿/马上/再给你/重新给你/先给你/再找找/稍等/等等再/回头`）：候选内 **0 命中**。
- 状态：**已完成**（纯离线可判）。

### ③ 8 槽位真 key 只读校准 + 词表扩展（B2）

- `GENRE_TAGS` :557（14 键）/ `MOOD_TAGS` :609（12 键）；`"verified": True` 计数 **14/14 + 12/12**；`GENRE_KEYS` :656 / `MOOD_KEYS` :657。
- 八个原未校准槽位：民谣 `folk` / 圣诞 `christmas` / 专注 `instrumental` / 助眠 `ambient` / 派对 `dance` / 伤感 `sad` / 浪漫 `romantic` / 国风 `guzheng` —— 全部 verified。
- 词表扩展：带 `aliases` 的条目 26 个、别名条目 **121** 条（`_MOOD_ALIAS` :682 / `_GENRE_ALIAS` :683；`_pick_alias` :691 只在规范键未命中时兜底；`_alias_index()` :668 对「同一别名指向两个键」直接报错）。
- 兜底标签已改 `(pop,)`（带空格的 `"pop, easy listening"` 在候选里 0 命中）；空页补偿 `empty_retry()` :1303-:1309（默认 2、硬上限 3、env=0 关闭回 R12-FINAL）。
- 状态：**已完成**（只读校准真 key，不改上游、不缓存直链）。

### ④ close 之后不再新起下载（B3）

- `def _conn_closed(conn) -> bool:` :2149 —— 只读连接自己的 `stop_event`（`core/connection.py:124`；close 与超时关闭置位，正常回合结束**不**置位），取不到/异常一律 `return False`（不误熔断）。
- 并进发布路径判据：`and not _conn_closed(conn)` :2185；下载前再加一道显式判活 `if _conn_closed(conn):` :4690 ⇒ **一次 HTTP 都不发**（模块头 :17-:21 原文：「连接已关则一次 HTTP 都不发（只记一条日志 + download_skipped_for），绝不把下载排在 close 之后新起」）。
- 状态：**已完成**；真机判据 = 试听第 4 项（断开后不再出现新的下载/发布日志）。

### ⑤ 暂停 / 续播（B4-MEDIA + B5/B6 口令层 + B7 尾部持有）

- 批次链：B4 候选第二版 `56c155db0c82bd6b430feee6f4dd3444b660be2d8e8ff132554995b5a058f74f` / 248098（= 部署时回滚点）→ B5 `4c66bb94…` / 262185（播放中口令体系）→ B6 `fe9b6585ad63678a6f2502336c5ae26118d9d6e48cb9638399b4565940865fd7` / 267273（口令层重写：裸停=暂停、显式停=彻底停止、zh/en/es）→ **B7 `a4d907e3…` / 271171**（尾部持有：修掉门禁暴露的「播放中说暂停退化成彻底停止」）。
- 落点：`async def _await_playback_tail(` :4229 / 调用 :4358；`PAUSE_PATTERNS` :507、`RESUME_PATTERNS` :920、kind 映射 :3498/:3501；`PAUSE_ACK_BOUND=2.0` :4022、`DEFAULT_RESUME_TTL=600.0` :4018、`HARD_RESUME_TTL_MAX=3600.0` :4019、`PURGE_MARGIN_MS=500` :4020、`PACE_POLL_SECONDS=0.25` :4021、`ENV_TAIL_FIRST_FRAME_BOUND` :4028-:4030（默认 5.0 / 硬 30.0）、`TAIL_SLACK_MS=1500` :4031；`_is_pause_request` :863、`_handle_pause` :4456、`_handle_resume` :4570。
- 话术：`PAUSED_ZH` :283 / `RESUMING_ZH` :284 / `RESUME_GONE_ZH` :285 / `RESUME_ZH` :307。
- 状态：**离线全绿**（close 28 + commands 436 + offline 148 条覆盖暂停/续播与口令路径）；**真机验证在试听第 5 项**（含「暂停后断线再连」边界矩阵）。

### ⑥ 整曲 30 s 上限变更 + 上限策略（B4-MEDIA）

- 代码侧：`DEFAULT_MAX_SECONDS=300` :210、`HARD_MAX_SECONDS=600` :211、夹取 :4833-:4838、ffmpeg `-t` :1889、下载字节上限 16 MiB :216、分段/预取/续播 TTL 旋钮 :4013-:4050。
- 策略侧（objective 原话要求「出上限策略」）：本批新增 `music-batch/CAP-POLICY-B4.md` —— 含生效口径表、旋钮矩阵、成本实测、**两条诚实缺口**（扁平 12.0 s 下载超时未随曲长缩放；超 600 s 截断无独立台账字段）、三档回退。
- 状态：**代码已完成 + 策略已成文**；真机判据 = 试听第 6 项（长曲放完/截断点、台账 `actual_seconds`）。

## 2 冻结面交叉核对（本轮）

- 清单行 MATCH：`code/aitoy_music_route.B7-PAUSE.py`、`tests/b7` 五件、B9 两件（证据 §A）。
- 五套件跑前跑后**载荷 sha 逐字节未变**：offline `587b0e4a…`/42070、tags `0f9864be…`/15397、close `86803960…`/10523、media `a1d2b159…`/41274、commands `9da26ae1…`/27968。
- 五套件本轮实跑（真实退出码）：`EXIT=0`；tags `B7_TAG_CHECKS=541 FAILURES=0`、close `B7_CLOSE_CHECKS=28 FAILURES=0`、media `B7_MEDIA_CHECKS=212 FAILURES=0`、commands `B7_CMD_CHECKS=436 FAILURES=0`、offline RC=0（148 条，末 4 行是 `[aitoy music] …` 运行日志）；合计 **1365 条判据全 PASS**，与 01:13 CST 容器内预演一致。
- 暂存面 33/33（宿主 41 文件）；部署后复核脚本对**容器里跑着的**同一五套件再跑一遍（`_host_post_deploy_check.sh` 8446 B / `19783538…`，`LIVE_B7_*` 五个判据行）。

## 3 本轮机检抓到的诚实缺口（已写进 `CAP-POLICY-B4.md` §4）

1. 下载超时扁平 12.0 s，未随曲长缩放（`:214`；`AITOY_MUSIC_DOWNLOAD_TIMEOUT` :192 声明未读；设计 §3.4 的 `max(12, 曲长/4)` 未实现）⇒ 300 s 曲需 ≥3.2 Mbit/s 持续吞吐。
2. 超 600 s 截断缺独立台账字段（`truncated` 在候选里 0 命中；只能从 `actual_seconds`/`end_reason` 间接看）。
3. 板端 jitter buffer 未量（`actual_seconds` 是云端已交付时长，不是板端确认播放时长）。

## 4 唯一剩下的两步

1. **窗口内一次 apply**（三件）：`sudo -n bash /tmp/final-deploy/_host_window_run.sh go` —— 判据 = 四标记 + 退出码 0；apply ≈ 40–70 s（容器重建 + healthy 等待）。
2. **真机试听**（20–30 分钟）：`OPERATE-B6` 九条 + B9-1..B9-4 + B7-1..B7-3；用 `/tmp/final-deploy/_host_listen_evidence.sh mark <标签>` / `report` 取证，填 `music-batch/RECORD-LISTEN-B9B7.md`；按各族判据 + `CAP-POLICY-B4.md` §5 字段收口。

## 5 边界声明

- 本文件 + `CAP-POLICY-B4.md` 是**审计/策略成文**，不是交付件：不改任何代码/脚本/compose、不入交付清单、不上传暂存面。
- 审计只读冻结候选与本地证据；生产一次写入都没有（仍是 R12-FINAL `96ddf454…` / 192341 B，B9 核心两件 = 2026-10-16 00:34:28 CST 已上）。
- 边界照旧：`gain 0.25` 与其它功能不动、`6c9f7b51` 独立冻结、证据只到 WS 发送与日志层。