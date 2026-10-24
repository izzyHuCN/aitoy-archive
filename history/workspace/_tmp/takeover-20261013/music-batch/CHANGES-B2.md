# B2 交付说明（总单 §2 第 3 项：风格/特点全量校准）

日期：2026-10-15（Asia/Shanghai）。来源：`发给主Harness_音乐总批_收口与第二批_20261015.md` §2-3。
状态：**候选已产出、离线全绿、未部署**（部署与真机试听按总单 §4：全部修复项完成后的唯一一次试听）。

## 1. 一句话

把点歌的词表从「8 个未校准槽位 + 一个必然查空的兜底标签」校准成 **14 曲风 / 12 情绪全 verified** +
**自然说法别名表** + **空页补偿探测**；候选 `28563832…` 与生产 `96ddf454…`（R12-FINAL）隔离，三套离线装置全绿。

## 2. 候选与生产隔离

| 角色 | 文件 | SHA256 | 字节 |
| --- | --- | --- | --- |
| 本批候选 | `code/aitoy_music_route.B2-CALIB.py` | `2856383202833ba3c151bde979c49fa4251e72c2cfaf56af397b3433169f1694` | 204774 |
| 上一批基线 | `code/aitoy_music_route.B1-COPY.py` | `e574825b897e8f204c631ea345dfe85b29432fc38370ec1a67509c84a3b2ac79` | 196133 |
| 生产（线上仍为） | `/opt/xiaozhi/patches/aitoy_music_route.py` | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df` | 192341 |

候选是 **LF**（与生产 R12-FINAL 一致；B1 是 Windows 生成的 CRLF，`b1-to-b2.diff` 已按 LF 归一化后比对）。
本项不改 env、不改 compose、不改挂载、不改 gain。

## 3. 改了什么（生成器 14 步替换；R12-FINAL→B2 共 35 个 diff 变更区）

| # | 变更 | 依据（真 key 只读实测） |
| --- | --- | --- |
| 1 | 兜底标签 `(pop, easy listening)` -> `(pop,)` | 带空格的 `easy listening` 不是合法 Jamendo 标签：round4b/4c/4d 累计 10 次请求（limit=20/50）全空 ⇒ 旧兜底必然查空 |
| 2 | 国风 `[chinese, traditional]` -> `[guzheng]` | 多标签是 AND 语义，实测必空；guzheng 池约 24、许可后可播 18，比 chinese(可播 17)/traditional(7) 更稳 |
| 3 | 英文 `chill` -> `chillout` | 同名 chill 标签整页 50 条**无一**带 chill（上游整体回退）；chillout 实测 and_ok=100/and_bad=0 |
| 4 | 8 个未校准槽位全部 `verified=True` + 依据串 | 民谣 folk 12、圣诞 christmas 4、专注 instrumental 8、助眠 ambient 6、派对 dance 18、伤感 sad 14、浪漫 romantic 4、国风 guzheng 18（均为许可门后可播数） |
| 5 | 新增 6 个曲风槽位：嘻哈 hiphop 15、乡村 country 15、流行 pop 17、蓝调 blues 4、雷鬼 reggae 4、儿歌 children 3 | 说唱/rap 统一走 hiphop（rap 同页 and_bad=105）；kids and_bad=48（一半非儿歌）⇒ 用 children |
| 6 | 词表扩展 + 自然说法别名表（最长优先；同别名指两键即报错）+ `parse_request` 别名兜底两段 + `_is_resume_request` 别名守卫 | 「睡前/纯音乐/古筝/说唱/童谣/嗨起来」这类口语说法原先完全不命中 |
| 7 | 空页补偿探测：一次全空后最多 +2 次（env `AITOY_MUSIC_EMPTY_RETRY=0` 关闭；总量硬夹 `HARD_MAX_PROBE=5` 与 `probe_total_budget()=18s`） | 单次空页率 33%–42% ⇒ 3 次预算的假「没找到」率约 7% |
| 8 | 归因可观测：`meta[kinds]` + 台账 `kinds/empty_retry_allow/empty_retry_granted/empty_retry_offsets` | 生产台账原本看不到空页/归因（9 条记录全无 kinds） |
| 9 | **不动的**：`probe_total_budget()` 公式、`offset_sequence` 的 `if _ is budget - 1: nxt = 0` 与 `return seq[:budget]`、30s 上限、`JAMENDO_MIN_INTERVAL`、`MAX_TITLE_CHARS`、发送节奏、8 秒字幕门、gain、B1 的 18 个文案常量 | 冻结契约；独立核对逐条断言（含 18 个 `_ZH` 与 B1 逐字一致） |

## 4. 为什么（把实测结论落进代码，而不是猜）

- 上游对**同一请求**会随机返回空页（`status=success code=0 warnings=空 REDACTED`），空页率 33%–42%，
  与请求间隔无关（round4e：间隔 5.0s 与 0.15s 两臂同型）⇒ 单次 0 **不能**当成「没有这个标签」。
- 多标签是 **AND** 语义：`include=musicinfo` 逐条核对 `jazz,piano`、`happy,dance` 等组合页内 both=20/20、partial=0、none=0。
- 许可门是**精确 id** 匹配（现役 `AITOY_MUSIC_LICENSE_ALLOW=by,by-sa`）⇒ `by-nc-*` 结果一律丢，校准数都按「许可后可播」计。
- 逐槽位明细（旧值 / 新值 / 实测序列 / 本轮决定）见 `evidence/CALIB-TABLE-B2.md`（29 行）。

## 5. 离线证据（真实退出码）

| 装置 | 结果 | 证据文件 |
| --- | --- | --- |
| `tests/test_b2_offline.py`（R12-FINAL 基础离线套件，CAND 指 B2） | `CHECKS=148 FAILURES=0 RESULT=PASS`，RC=0 | `evidence/b2-offline-suite.txt` |
| `tests/test_b2_tags.py`（新增校准套件，541 项） | `B2_TAG_CHECKS=541 FAILURES=0 TAGS_RESULT=PASS`，RC=0 | `evidence/b2-tags-suite.txt` |
| `evidence/b2_verify.py`（**独立核对**：不复用上面两套断言，自己读源 + 自己加载模块） | `B2_VERIFY_CHECKS=362 FAILURES=0 B2_VERIFY_RESULT=PASS`，RC=0 | `evidence/b2-verify.txt` |

（补记 2026-10-15）`tests/test_b2_tags.py` 有一处**测试自身的确定性缺陷**已修，断言一字未放宽：三个子用例共用同一查询键
（mood/genre 均 None），首个子用例的 5 个空页会把该键的采样上界收窄到 0~1，而立卷时首个 offset 取的是**未播种**的 `random.Random()`
⇒「关掉补偿仍只发 3 次」这条断言约 1/6 概率假失败（B3 生成后连跑 6 次复现第 6 次失败；B2/B3 各连跑 2 次全过，先排除了被测代码回归）。
修法只改测试工具：`_run_probe` 固定 `AITOY_MUSIC_RANDOM_SEED="20261015"`，并在 run 前 `M._PROBE_META.clear()`（冷启动、不继承上界收窄）。
因此 **B2 模块 SHA 未变**（仍 `2856383202833ba3c151bde979c49fa4251e72c2cfaf56af397b3433169f1694`），只有测试文件变为
`1256592f4ef1e5828fae1279c70710b7974eace9ca5befc60dd1cb6e681f4835`（15154 B，旧 `d830a094…`）；修后 B2 派生套件 **4 连跑 0 失败**、B3 派生套件 **8 连跑 0 失败**。

独立核对覆盖：三件 SHA、LF/结尾换行、`py_compile`、12 个冻结串在位、7 个新代码串在位、无 `verified=False`、
变更区 35 个（8..40 内）、14+12 槽位（标签单 token/verified/依据/别名齐备）、别名表大小与「键长倒序」、
别名→已知键、parse 正例 10 条 + 反例 5 条、空页旋钮（默认 2 / env 0 / env 9 被夹 3）、`HARD_MAX_PROBE=5`、
`probe_total_budget()=18.0`、30s 上限、以及 **B1 的 18 个文案常量与 B2 逐字一致**（本项不动文案）。

## 6. diff 与 SHA

- `evidence/r12final-to-b2.diff` = `2a23461f491b8863962a4191997d0653a8c16d8a10164b809ffa5f2f03526306`（28600 B）——部署评审用
- `evidence/b1-to-b2.diff` = `21a9036a59e7a00ebbbb041ff35efe2802ff8a994c6233b55251d792a69d78a4`（23556 B）
- `SHA256SUMS-B2.txt`：候选、prev、两个 diff、校准表、两套测试、三个 block 共 10 件

## 7. 回滚口径

- 本项**未部署**，无需回滚。
- 若日后部署后要回滚：单文件替换回上一版（部署前先把线上模块备份到 `/opt/xiaozhi/backup/`），
  只 recreate voice 容器，核对宿主/容器内 SHA；compose、env、挂载一律不动（B2 也不改这些）。

## 8. 已知限制（如实，不硬凑）

- 古典 `classical`（可播 4，且落在流行段之外、需要 offset 扫描）与金属 `metal`（可播 1）**暂不收槽位**：
  单次可播量太小，收进来会让「点古典」大概率空手；表里已记数，下一批要收随时可加。
- 二胡 `erhu`：有效标签但本部署许可白名单下可播 0 ⇒ 保持如实拒绝；B2 让它进 unknown 归因（不再被静默吞掉）。
- **不做跨维度降级**（「安静的国风」空就如实说没有，绝不偷偷放不安静的曲子）——避免对用户意图静默降级。
- 槽位里的 `verified` 只是证据串（运行时只读 `tags`），所以本项严格说是「**查询标签**的校准」。

## 9. 本单剩余

小项 1（close 后新起下载）→ 大项 4/5（暂停续播 + 完整播放，先出方案 + 需求变更点成文）→ §5 口令体系
（含板侧 AFE/AEC 清单、三语建议、播放期收音结论）⇒ 全部完成后再做**唯一一次**真机试听（总单 §3）。
