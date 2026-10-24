# RANDOM_SELECTION_DESIGN.md — 在线随机点播：抽样、探测、映射与失败语义

> 本文件是 `patches/aitoy_music_route.py`（本轮口径：**在线随机点播**）的行为规格。
> 只改本地候选包；**未部署、未联网**（本文每条事实都来自 `evidence/` 里的两次真机只读验证，
> 以及全离线自测 `selftest_music.py`）。行号以本包当前模块为准（`patches/aitoy_music_route.py`，**1813 行 / 85165 B / sha256 9c72f5df…**；2026-10-14 **第四轮**闭环三项缺陷 —— 抽样范围与 fullcount 退化、主链共享输入世代与 STT await 窗口、取消转码 kill+wait，详见 `ROUND4_MUSIC_FIXES_20261014.md`）。文中其余行号若与源码不符，以模块源码为准。

---

## 1. 这次改的是什么（旧行为 → 新行为）

| 维度 | 旧行为（PREV 口径） | 新行为（本包） |
|---|---|---|
| 取歌 | 一次 `tags=` 查询，取**返回的第一首**（`tracks[0]`） | **每次点播都做在线查询**；在**过滤后**候选里用**可注入种子的随机数**选一首 |
| 抽样位置 | 只有 `offset=0`（永远第一页） | 有界 offset 探测：`[0, ceiling]` 内随机一页 → 折半 → `offset=0`（最多 `AITOY_MUSIC_MAX_PROBE`=3 次 HTTP） |
| 音频直链 | 可能被页面缓存复用 | **绝不缓存**；每次播放现取（`from=` 带时效令牌） |
| 元数据 | 900 s 缓存整页（含 audio） | 只缓存**剥离 audio** 的元数据页，TTL 600–900 s（`AITOY_MUSIC_CACHE_TTL`） |
| 缓存命中 | 当成候选（可能谎报「没有可播的曲子」） | 只当分页线索；取候选一律 `force_fresh=True` 真发 GET |
| 换一首 | 无「避开最近」概念 | 重新在线选择，并避开最近 N 首（`AITOY_MUSIC_RECENT_AVOID`=5） |
| 未知名 | 可能落兜底标签 | 解析不出已知类别 → **短说明 + 0 次 HTTP** |

---

## 2. 随机抽样算法（`probe_play` :943–1079）

一句话：**在「已知非空的 offset 区间」[0, sampling_range.ceiling] 内随机取一页，用有界折半回退兜住空页，在过滤后的候选里用可注入种子的 RNG 选一首。**

1. `key = _query_key(tags, client_id)`（调用 :973 / 定义 :538）——抽样状态按**查询键**隔离，不同 mood/曲风互不污染。
2. `offsets = offset_sequence(key, rng, budget)`（:974 / 定义 :780）——有界探测序列（见 §4）。
3. 逐个 offset 取页：`fetch_page(..., force_fresh=True)`（:993 / 定义 :828）——**现取**，不吃缓存、不复用 audio 直链。
4. 过滤（`filter_tracks` :591 / 页内候选）：
   - **许可允许表**：`AITOY_MUSIC_LICENSE_ALLOW`（默认空 = 不过滤）；比对许可 id 本身而非子串；
   - **可播放字段**：`audio` 存在且为 `https://`（http 与缺字段直接丢）；
   - 可选严格门：`AITOY_MUSIC_STRICT_DOWNLOAD=1` 时要求 `audiodownload_allowed=true`。
5. 拿到非空候选池就停（:1030–1031）。
6. **先剔除最近放过的，再随机**：`eligible = [t for t in pool if str(t.get("id")) not in exclude_set]`（:1066），
   然后 `_pick_by_seed(eligible, rng)`（:1073 / 定义 :936）。
   *为什么先剔除后随机*：旧写法「逐个重抽直到不撞最近」在池子小时会反复撞上，最后谎报 `no_playable`。
7. `sampling` 元数据如实记录本次抽样（:1033–1045）：
   `offsets / get_requests / distinct_offsets / raw_total / sample_min / sample_max / observed_ceiling / ceiling_at_probe`，
   第四轮再补 `range_basis / verified_total_floor / total_exact`，第五轮再补 `total_basis / total_exact_at / total_void_reason`（「这个范围凭什么」+「这个总数是几时的推断、何时作废」，见 §2.1）。

**随机数可注入**（仅测试用）：`AITOY_MUSIC_RANDOM_SEED`（`rng_factory()` :282）；`probe_play(seed=random.Random(0))` 也可直接注入。
自测里「同种子复现、换种子可移动」两条断言（P9/P10）就是靠它。

### 2.1 真实抽样范围（**不得**对外声称「全库随机」）

- **实际抽样范围 = `offset ∈ [0, sampling_range.ceiling]`**，不是「全库均匀随机」。
- **拿不到库总数**：Jamendo 返回头里**没有总数**，只有 `results_count`（**本次返回条数**，不是匹配总数）；
  `order` 里**没有 random** 取值（`evidence/jamendo-calibration-round2-20261014.txt`）。
- **第四轮取证（只覆盖一次具体请求；措辞已按复审要求收窄）**：授权探针 GET#1 带 `fullcount=true&limit=1&offset=0&tags=happy`，HTTP 200 但**那次请求没有返回 `results_fullcount`，且该次 `results` 为空**；GET#2（不带 fullcount、`limit=2&offset=46`）正常返回 2 条。证据：`evidence/jamendo-fullcount-round4-20261014.txt` / `.json`。
  ⇒ 只能说「**该次 fullcount 请求未返回计数、且该次结果为空**」；**不能**据此推断「该凭据不支持 fullcount」或「fullcount 必然清空结果」（两次 GET 的 offset/limit 不同，变量未隔离）。生产路径因此**不再发送 fullcount**，库总数一律按「不可得」处理并如实标注；两次免费 GET 的授权已用满，不再重复花。
- 唯一分页线索是响应头的 `headers.next`（模块把它解析成下一页 offset，`fetch_page` :828 内）。
- `DEFAULT_OFFSET_CEILING` = 40（:143，**冷启动起点，不是库总数**）、`MAX_OFFSET_CEILING` = 2000（:144；`GROWTH_FACTOR` = 2 :146）——
  上界由观察驱动：**满页到界才 ×2**，硬夹到 env `AITOY_MUSIC_MAX_OFFSET_CEILING` ∈ [40, 2000]（`max_offset_ceiling()` :277）。
- 记账口径：`sampling_range(key)`（:750）返回 `(0, ceiling, observed_max_offset)`，
  `ceiling` 会被**已知为空的最小 offset**（`lowest_empty_offset`）收窄，`observed_max_offset` 是**已知非空的最大 offset**；
  若拿到**非 0 offset 的短页**，只把它当作**当次查询的末尾推断**：`total_exact = offset + raw_count`、`ceiling = total_exact - 1`（见 §4）——**不是永久钉死的曲库总数**，并记下推断时刻 `total_exact_at`；一旦后续**满页越过它**（`floor > total_exact`）或**空页与它矛盾**（判空时 `total_exact > offset`），立即作废 `total_exact/total_basis/total_exact_at` 并把原因写进 `total_void_reason`（`full_page_past_short_page_total` / `empty_page_contradicts_short_page_total`）——防曲库变化后上界被永远锁小。
- **范围依据可核对**：`_range_basis(key)`（:768）返回 `short_page_total | verified_floor | empty_narrowed | default_cold_start`；
  `_probe_state`（:648）另记 `verified_total_floor`（= `max(offset + raw_count)`，「至少这么多条」）；台账每首曲目都带 `range_basis / verified_total_floor / total_exact / total_basis / total_exact_at`（ISO-8601 UTC，**当次推断时刻**）、`total_void_reason / offset_ceiling_cap`。
- **对外口径**：`sampling.note` 永远含「不是全库均匀随机」，并在 fullcount 不可用时写明退化原因；任何文档或播报都不得称「全库随机」。

---

## 3. 页参数与 limit

- `AITOY_MUSIC_PAGE_LIMIT`：默认 **20**（`page_limit()` :252；`_env_int` :233），硬上限 **200**（`HARD_PAGE_LIMIT` :131；Jamendo 文档：`limit` 最大 200）。
- 请求参数（`build_query` :546）：`client_id / format=json / limit / offset / tags / include="licenses musicinfo" / audioformat=mp31 / order=popularity_total`。
- `audioformat=mp31` 是**实测通过**的取值（`audio/mpeg` + `ID3` 开头，`evidence/jamendo-api-verify-20261014.txt`）；旧口径的 `mp32` 未验证。

---

## 4. offset 探测序列（`offset_sequence` :780；最多 `max_probe()` 次 HTTP，:257）

以 `budget = AITOY_MUSIC_MAX_PROBE`（默认 **3**，硬上限 5）为准：

| 次序 | offset | 说明 |
|---|---|---|
| ① | `rng.randint(0, ceiling)` | 在已知非空区间内**随机**取一页（不是首页） |
| ② | `current // 2`（不超过 `lowest_empty_offset`） | 空页则**折半**再试 |
| ③ | `0` | 仍空则**兜底取首页**（`_ is budget - 1` 时强制 0，:800） |

- **每首歌最多 3 次 HTTP**（`AITOY_MUSIC_MAX_PROBE` 可配，`max_probe()` :257；硬上限 `HARD_MAX_PROBE` = 5，:133）。
- 探测中若被**进程级最小调用间隔**（`AITOY_MUSIC_MIN_INTERVAL`，默认 5 s）挡住，
  该次**不花 HTTP 预算**（`fetch_page` :828 返回 `throttled=True`，限流分支 :994–1006）：有等待预算时短等重试同一 offset，
  否则如实跳过、继续下一个 offset。
- **预算是硬闸**：`if used >= budget: break`（:984）——`used` 只统计**真发出去的 HTTP**。
- 观察记账：`_record_observation(key, offset, has_results, raw_count=None, limit=None)`（:668）——
  - **空页**：`ceiling_offset` 收到 `min(ceiling, offset)`（若与新证据矛盾则如实作废 `total_exact`）；
  - **非 0 offset 短页**（`raw_count < limit`）：这是唯一能钉死总数的证据 → `total_exact = offset + raw_count`、`ceiling = clamp(total_exact - 1)`、`probe_hits` 归零；
  - **满页**：抬高 `observed_max_offset`、上界至少覆盖「offset + 一页」，且**只有 `offset + raw_count >= ceiling_now`（真的探到界）才 ×2**（`GROWTH_FACTOR`=2，硬上限 `max_offset_ceiling()`）；
  - 旧规则（连续 `WIDEN_AFTER`=3 次命中上界附近 → ×2）保留为第二条腿，`total_exact` 已定时不再触发。
- 自测的确定性序列示例：种子 0、上界 24（测试用 `force_first_offset(24)` 把上界钉到 24）⇒ `[24, 12, 0]`（P17/P22/P25）；种子 0、冷启动默认上界 40 ⇒ 首个探测 offset = 24（R4-1 抽样扩张用例）。

---

## 5. 缓存策略（`_page_from_cache` :810 / `_store_page` :820 / `_meta_only` :622）

| 对象 | 是否缓存 | TTL / 说明 |
|---|---|---|
| **audio 直链** | **绝不缓存** | `from=` 是带时效令牌；每次播放现取（`force_fresh=True`） |
| 页面元数据（id/曲名/作者/shareurl/许可/是否允许下载） | 缓存 | `AITOY_MUSIC_CACHE_TTL`，**默认 600 s**，可调区间 **600–900 s**（`cache_ttl()` :272，夹取用 `_env_int` :233） |
| 缓存页 `stale` 标记 | — | 缓存命中的返回体带 `stale=True`（`_page_from_cache` :862），现取返回体 `stale=False`（:913）；调用方**只能当分页线索**，不能当候选 |
| 抽样状态（`_PROBE_META`） | 进程内 | 按查询键，不落盘；`reset_probe_meta()` 只清抽样元数据 |
| `headers.next` | 随页面元数据 | 唯一分页线索，用于下一次 offset |

**为什么「每次现取」**：把 audio 留在内存缓存复用会违反硬约束（绝不缓存直链）；代价是重复点播/换一首不再省 GET，
换来的是「缓存伪装成 0 候选 ⇒ 谎报没有可播的曲子」这一整类缺陷被消灭
（自测 P11–P16 / P63 / P64 专门守这条：缓存里躺着剥了 audio 的页时，仍必须现取并正常交付）。

---

## 6. 换一首（next）去重（`_handle_next` :1546 / `recent_track_ids` :987）

- 台账 `data/aitoy_music_ledger.jsonl`（`AITOY_MUSIC_LEDGER`）已播记录 → `recent_track_ids(limit)`
  → 默认最近 **5** 首（`AITOY_MUSIC_RECENT_AVOID`，硬上限 20）。
- 流程：**重新在线选择**（新的一次随机 offset 探测）→ 在候选池里剔除最近曲目 → 在剩余合法候选里随机选一首。
- **避不开就如实说**：候选非空但全在最近名单里 ⇒ `reason=all_recent`，播 `ALL_RECENT_ZH`；
  **绝不**重复放同一首、绝不放无关类型、绝不放本地备曲。

---

## 7. 失败语义（全部「如实说明」，不静默降级）

| reason | 触发 | 播报 |
|---|---|---|
| `ok` | 探到候选并选出 | 引导语 + 曲名 + 音频 |
| `no_result` | 探测用尽仍 0 条原文 | `NO_RESULT_ZH`（「这首一时找不到，等会儿再试吧。」） |
| `no_playable` | 有原文但全被许可/可播放门过滤 | `NO_PLAYABLE_ZH`（「找到的曲子这会儿都放不了…」） |
| `all_recent` | 候选全在最近名单里 | `ALL_RECENT_ZH`（「最近都放过这些了…」） |
| 组合查询 0 结果 | `tags=` 多标签 AND 无命中 | `COMBINE_EMPTY_ZH`（「这类风格的曲子我这儿暂时没有…」） |
| 未知类别 | 解析不出已知曲风/情绪 | `UNKNOWN_MOOD_ZH` / `UNKNOWN_GENRE_ZH` / `UNKNOWN_BOTH_ZH`，**发 0 次 HTTP** |
| 网络/下载/转码失败 | 异常 | `FAIL_ZH`，**只发一句** |

- **不降级**：0 结果不换标签重查、不放别的类型、不放本地备曲（自测 G6/G7、P36–P38、G8–G12 守这条）。
- 台账一行一首，`delivered=false` 也留痕（被打断/换歌）。

---

## 8. 曲风 / 情绪映射表（**每项带 verified 与依据**）

标记含义：`✅ 本轮实证` = 有 2026-10-14 真机只读证据（round1 鉴权/流探测、round2 标签语义、round3 安静类；
分别见 `evidence/jamendo-api-verify-20261014.txt`、`jamendo-calibration-round2-20261014.txt`、`jamendo-calibration-round3-20261014.txt`）；`⚠️ 未校准` = 无直接证据；
`🔶 近似映射` = 非官方分类，只是最接近的**实测非空**标签。

### 8.1 曲风（genre，`GENRE_TAGS`）

| 触发词 | Jamendo tag | verified | 依据 |
|---|---|---|---|
| 放克 / funk | `funk` | ✅ | round2 A 组 `tags=funk,jazz` 两条均带 funk（73209 / 710584） |
| 爵士 / jazz | `jazz` | ✅ | round2 A 组同上；round1 15655 `tags=nujazz,jazz` |
| 摇滚 / rock | `rock` | ✅ | round2 E 组 1204669 `tags=pop,country,rock` |
| 电子 / electronic | `electronic` | ✅ | round2 B 组 1157361；D 组 9507 `tags=electronic,rock,gothic` |
| 钢琴 / piano | `piano` | ✅ | round1 26737 `tags=chillout,piano,strings` |
| 民谣 / folk | `folk` | ⚠️ 未校准 | 两轮预算用满前未做 `tags=folk` 查询 |
| 国风 | `chinese,traditional` | ⚠️ 未校准 | 未校准；且**两个词自带 AND 语义**，风险最高 |
| 圣诞 | `christmas` | ⚠️ 未校准 | 未校准 |

### 8.2 情绪（mood，`MOOD_TAGS`）

| 触发词 | Jamendo tag | verified | 依据 |
|---|---|---|---|
| 轻快 / 欢快 | `happy` | ✅ | round2 E 组 `tags=happy` 返回 2 条（1204669 / 1157362，`limit=2` 截断非全量） |
| 安静 | `chillout` | ✅ **round3 已校准** | round3 R3-2 `tags=chillout` 实测 2 条：26737 Breathe/Tryad（CC BY-SA 2.5）、15655 Invisible Walls/Revolution Void（CC BY-NC-ND 3.0）；R3-1 `fuzzytags=chill+ambient` = 0 条（不采用） |
| 轻松 | `chillout` | ✅ round3 已校准 | 同「安静」：R3-2 非空（2 条） |
| 舒缓 | `chillout` | ✅ round3 已校准 | 同「安静」：R3-2 非空（2 条） |
| 专注 | `instrumental` | ⚠️ 未校准 | round1 `fuzzytags=instrumental+chill` 非空，**不能**证明单词 `tags=` 非空 |
| 助眠 | `ambient` | ⚠️ 未校准 | R3-1 只测过 `fuzzytags=chill+ambient`（0 条）；**未单独实测** `tags=ambient` |
| 派对 | `dance` | ⚠️ 未校准 | 旁证 round2 E 组 1157362 `tags=dance,edm`，非直接证据 |
| 伤感 | `sad` | ⚠️ 未校准 | 无直接证据 |
| 浪漫 | `romantic` | ⚠️ 未校准 | 无直接证据 |
| **愤怒** | `aggressive` | 🔶 **近似映射** | round2 **C 组 `fuzzytags=angry` = 0 条**；**D 组 `fuzzytags=aggressive` = 2 条**（1521942 `tags=rap,hiphop` CC BY-SA 3.0；9507 `tags=electronic,rock,gothic` CC BY-NC-SA 2.0/de） |

| 英文留位 `chill` | `chill` | ⚠️ 未校准 | round3 只实测了 `tags=chillout`（非空）与 `fuzzytags=chill+ambient`（0 条），**未单独实测** `tags=chill`；仅作英文触发词留位 |

**关于「愤怒」的硬约束**：
- ❌ **不许宣称存在「愤怒专区」**——`angry` 实测 0 条，没有这个分类。
- ❌ **不许把愤怒直接等同摇滚**——`aggressive` 返回的两条一个是 rap/hiphop、一个是 electronic/rock/gothic，谈不上等同。
- ✅ 只作为**近似映射（`approximate=True`）**：模块与文档都显式标注「**非官方分类**」，只在用户明确说愤怒时用。

### 8.3 句式（至少覆盖这些）

`我想要一首<X>的音乐` / `放一首<X>风格的音乐` / `来一首<X>的` / `放<X>音乐` / `我想听点<X>的` /
`换一首`（=next，另含 `再来一首 / 下一首 / 换一首歌`）/ 停止类（`停止播放 / 别放了 / 停下`）。
`<X>` 可**同时含曲风+情绪**，例如「我想要一首轻快的放克风格的音乐」⇒ `mood=轻快, genre=放克`（自测 C10/C10b）。

---

## 9. 标签语义更正（**本轮实证，推翻第一轮的推断**）

引用证据：`evidence/jamendo-calibration-round2-20261014.txt`（2026-10-14 第二轮 5 次真机只读 GET，`limit=2`、
`include=licenses%2Bmusicinfo`、`audioformat=mp31`、`order=popularity_total`）。

| 组 | 查询 | 实测结果 | 结论 |
|---|---|---|---|
| A | `tags=funk,jazz` | 73209（`tags=funk,jazz,jazzfunk` CC BY-NC-ND 3.0）、710584（`tags=funk,jazz,chillout`） | **`tags=` 多词 = AND（全部命中）** |
| B | `fuzzytags=funk+jazz` | 1230403（`funk,soul,rnb`）、1157361（`pop,electronic,funk`）——**都不带 jazz** | **`fuzzytags=` 多词 = OR（任一命中）** |
| C | `fuzzytags=angry` | **0 条** | 没有「愤怒」这一类（见 §8.2） |
| D | `fuzzytags=aggressive` | **2 条**（1521942 / 9507） | 可作「愤怒」的近似映射 |
| E | `tags=happy` | **2 条**（1204669 / 1157362；`limit=2` 截断，非全量） | 单词标签有结果 |

- **更正**：第一轮 `evidence/jamendo-api-verify-20261014.txt` 里曾据「`fuzzytags=instrumental+happy` → 0 结果」
  推断「多 tag 是 AND 语义」；第二轮 A/B 对照证明该推断**不成立**（0 结果只说明该组合无匹配）。
- **模块取用**：曲风+情绪同时出现时用 `tags=`（**逗号连接 ⇒ AND**），只用情绪或只用曲风时同样走 `tags=`
  （`query_tags` :393；自测 C19–C22 与 D17–D27 断言参数序列化：`tags=happy,funk`、`limit`、`offset`、`audioformat=mp31`、`include`）。
- `fuzzytags` 多值分隔符是 `+`（官方示例 `fuzzytags=groove+rock`）；本模块**不用** `fuzzytags`。

---

## 10. 可配置项（全部有默认值）

| 环境变量 | 默认 | 范围 / 说明 |
|---|---|---|
| `AITOY_MUSIC` | 关（未设=关） | 总开关；另需 MAC + agent 白名单 fail-closed |
| `AITOY_MUSIC_PAGE_LIMIT` | **20** | 1–200（Jamendo `limit` 上限 200） |
| `AITOY_MUSIC_MAX_PROBE` | **3** | 1–5；每首歌最多几次 HTTP |
| `AITOY_MUSIC_RECENT_AVOID` | **5** | 1–20；换一首避开最近 N 首 |
| `AITOY_MUSIC_CACHE_TTL` | **600** | 600–900 s（只对元数据生效；audio 直链永不缓存） |
| `AITOY_MUSIC_MIN_INTERVAL` | **5.0** | 进程级最小调用间隔（给离线自测/校准用） |
| `AITOY_MUSIC_RANDOM_SEED` | 未设（随机） | **仅测试用**：注入固定种子，让抽样序列可复现 |
| 其余沿用 | — | `AITOY_MUSIC_AGENT` / `AITOY_JAMENDO_CLIENT_ID` / `AITOY_MUSIC_LEDGER` / `AITOY_MUSIC_DIR` / `AITOY_MUSIC_MAX_SECONDS`(≤30) / `AITOY_MUSIC_FETCH_TIMEOUT` / `AITOY_MUSIC_DOWNLOAD_TIMEOUT` / `AITOY_MUSIC_STRICT_DOWNLOAD` / `AITOY_MUSIC_LICENSE_ALLOW` |

---

## 11. 本轮仍未验收（**不得**据此声称「已上线」）

1. **真机出声**：整条链路（引导语 → TTS 播报 → 音频下发 → 设备真响）未在设备上跑过一次。
2. **30 秒收住**：转码成 ≤30 s wav 的逻辑只有离线 stub 覆盖；容器内 **ffmpeg 真转码**未跑过。
3. **聆听态恢复**：音乐播完后谁把设备按回聆听（`DESIGN_MUSIC.md` §3.3）未在真机确认。
4. **与现役 `play_music` 的优先级**：两台逻辑可能同时响应，未在真机验（见 `README_MUSIC.md` §7）。
5. **mood/genre 映射未校准项**：§8.1 的民谣/国风/圣诞与 §8.2 的安静/轻松/舒缓/专注/助眠/派对/伤感/浪漫
   （round3 后剩 **8 项** `verified: False`：民谣/国风/圣诞 + 专注/助眠/派对/伤感/浪漫；round3 已把安静/轻松/舒缓 3 项转为 `verified: True`）；「愤怒」是**近似映射**而非官方分类。
7. **「安静类」的语义边界**：round3 只校准了 `tags=chillout` 这个**单词标签**非空；`fuzzytags=chill+ambient` 0 条 ⇒ 不采用多词 OR，也不代表「安静」在 Jamendo 有官方分类。
6. **抽样范围本身的边界**：接口层面拿不到库总数，`observed_ceiling` 只能靠实际探测长出来；
   在只播过几次的新进程里，它通常还是初始的 40。

8. **双请求竞态只在离线复现里验证过**：第五轮修掉的「旧请求在 `_supersede` 的 await 期间复活并覆盖新回复」有离线交错测试（`test_music_round4.py` R4-5a…R4-5ao）与 Codex 复现脚本双向对照，但**真机同一秒两条音乐指令**未实测；真机 `_supersede` 的 await 窗口（取消任务 + ffmpeg 退出）可能比离线替身长得多。