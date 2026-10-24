# ROUND5 · 新闻礼貌前缀（2026-10-15）· **已在本候选包内落地（仍未部署）**

## 0. 一句话结论

`patches/aitoy_news.py` 现已接住「我想听新闻」与「请帮我播报两条新闻」（以及同批闭集话术），
**旧语义一字未动**：数量词 / 四个 `fullmatch` / 否定·引用·假设三类拒绝 / 150 字边界全保留，
未删任何未知字符、未放宽任何兜底命中。做法是**先定死数字语义**，再加一层**闭集词表的显式分词器**
作为旧剥离之后的**第二条前缀通道**（旧剥离先跑、命中即返回 ⇒ 新语义是旧语义的**严格超集**）。
本轮同样只改了候选包，**未部署、未连服务器、未改主链文件**。

## 1. 目标话术现在返回什么（实测）

| 用户说法 | PREV-R5（现行部署版） | 本候选 | 结果 |
| --- | --- | --- | --- |
| 我想听新闻 | `None` | `('news', None, 2)` | ✅ 新接住 |
| 请帮我播报两条新闻 | `None` | `('news', None, 2)` | ✅ 新接住 |
| 我想听三条新闻 | `None` | `('news', None, 3)` | ✅ 新接住 |
| 我想看两条科技新闻 | `None` | `('category', '科技', 2)` | ✅ 新接住 |
| 帮我播报三条科技新闻 | `None` | `('category', '科技', 3)` | ✅ 新接住 |
| 我两条新闻 / 我想两条新闻 / 我十条新闻 | `None` | `None` | ✅ 仍拒 |
| 我帮你看新闻 / 帮我看看新闻 / 我要两条新闻 | `None` | `None` | ✅ 仍拒 |
| 麻烦你给我播报两条新闻 | `None` | `None` | ⚠️ **本轮未接住**（见 §5） |

## 2. 数字语义（本轮先定死的东西）

前缀只在两处收尾，**不接受第三处**：

1. **数字前一位是动作词**：数字落在动作词之后（`我想听` + `三条新闻`、`帮我播报` + `三条科技新闻`）；
2. **数字前一位是礼貌词「给我」**：纯礼貌链且链首是「给我」时，允许直接收尾（`给我` + `两条新闻`、`给我十条新闻`）；
3. 其余相邻关系 —— 代词后直接跟数字（`我`+`两条新闻`）、非「给我」的礼貌词后直接跟数字（`帮我`+`两条新闻`）——
   **一律返回 0 长度前缀**，残余仍整体 `fullmatch` ⇒ 落回 `None`。

对应实现是 `patches/aitoy_news.py:150` 的 `_zh_prefix_len(text)`：它**不靠段序号反推字符宽度**，
只维护「最后一个被接受词元的字符末端」，两条收尾路径分别 `return ends[pos]`（动作词本身也算进前缀）
与 `return last_end`（纯礼貌链 + 链首「给我」）。

## 3. 实现面（最小改动，判别层零改动）

- 新增块 `patches/aitoy_news.py:106-206`，插在「开关 / 设备与身份门禁」分隔注释之前：
  闭集词表 `_ZH_PRONOUN` / `_ZH_POLITE` / `_ZH_INTENT` / `_ZH_ACTION` / `_ZH_FILL` / `_ZH_VOCAB` / `_ZH_WORD_MAX` / `_ZH_PREFIX_MAX`
  与三个函数 `_zh_split(text)`(:128)、`_zh_prefix_len(text)`(:150)、`_zh_prefix_cut(text)`(:195)；
- 原 `_zh_parse` 本体抽成 `def _zh_parse_body(cleaned, body)`（四条模式、`_ZH_GUARD`、`_count_value`、常量一字未改）；
- `_zh_parse` 改为「先旧后新」：先跑旧的一次性 `re.sub` + 四条 `fullmatch`，命中即返回；否则
  `cut = _zh_prefix_cut(cleaned)`，`cut == 0` 直接 `None`，否则用 `cleaned[cut:]` 重跑同一套 `_zh_parse_body`。
- 三条不可谈判的边界写进了块头注释与代码：前缀必须**逐字命中闭集词表**；**对不上的字立即停**（不跳过、不删除）；
  残余必须整体 `fullmatch`，未知文字照旧 `None`；未知字符一个都不删。

## 4. 测试（全部离线：零网络 / 零 LLM / 零 TTS）

```
python selftest_news.py                 -> SUMMARY: 112 checks, 0 FAIL   (exit 0)   # 旧 103 原样 + 新 9
python integration_starttochat_news.py  -> SUMMARY:  98 checks, 0 FAIL   (exit 0)   # 旧  92 原样 + 新 6
```

- **旧断言一字未改**：`selftest` 原 103 项、`integration` 原 92 项全部保持 PASS（见 `evidence/round5-20261015.txt`）。
- **两条失败复现测试**（本轮必交项，验收口径「新候选 PASS、真实 PREV 上 FAIL」）：
  `count_after_action_word`（数字前一位是动作词：`我想听三条新闻` → 3 条）与
  `count_after_polite_geiwo`（数字前一位是礼貌词「给我」：`给我两条/三条/十条新闻` → 2/3/3）；
  二者都用 `load_news_baseline()` 直载 `patches/aitoy_news.py.PREV-R5` 做反向对照，
  基线断言写成 `prev is None`，故这两条在 PREV-R5 上**必 FAIL**。
  另有 `repro_target_phrases_none_on_prev_r5`（两句目标话术在 PREV-R5 上是 `None`）与
  `repro_prefix_fails_on_prev_r5`（PREV-R5 能过的旧边界只有 `帮我看新闻` / `帮我看一下新闻` / `给我来两条新闻` 三条，
  按 `prev_expected_leak` 白名单核对，确保本轮**不新增泄漏**）。
- **主链集成**（`receiveAudioHandle → startToChat` 真实顺序，离线假 conn / 假 TTS）：新增 `case_p()` 6 条 ——
  `p1_polite_prefix_route_true_no_llm_fallback`（`news=True intent=0 main_stt=0 chat=0`，无角色 LLM 回落）、
  `p1_polite_prefix_broadcast_once`（`dto=3 hist=2 stored=1`，只播报一次）、
  `p1_polite_prefix_count_and_text`（播报文本 `'中新网即时新闻，2条要闻，今天 国考报名今开始：拟招3.57万人…'`）、
  `p1_polite_prefix_no_discard`（`stale=0`）、`p2_prev_r5_same_phrase_missed`、`p3_polite_action_number_in_main_chain`。

## 5. 仍未接住 / 未验收的项（逐句，不静默回滚）

- 未接住（闭集词表的边界，非回归）：`麻烦你给我播报两条新闻`、`你能不能给我播报两条新闻`、
  `你能播报两条新闻吗`、`可以帮我播报两条新闻吗` —— 由 `politeness_not_yet_covered_stays_none` 锁住「必须仍是 `None`」，
  以免下一轮改动悄悄放宽。
- 旧边界（**PREV-R5 就能过**，本轮不动旧语义，只在报告里列明）：`帮我看新闻`、`帮我看一下新闻`、`给我来两条新闻`。
- 包内不发部署脚本执行：本轮**未部署**，`patches/aitoy_news.py` 仍是候选文件。

## 6. diff 与字节状态

| 文件 | 字节 | sha256 |
| --- | --- | --- |
| `patches/aitoy_news.py.PREV-R5` | 49 304 | `74a5844641deffff1afa351ce02340674395e2c8bdbf9cd61d1ba5707eada19c` |
| `patches/aitoy_news.py`（本轮候选） | 56 096 | `007cbba21d872dbe2fe10d4f7e4d7095b4363c7592e846e296f9153de2367b0e` |
| `round5.diff` | 10 398 | 见 `SHA256SUMS.txt` |

`round5.diff` 是**最小 diff**（2 hunks，+136/−2），并用自实现的 `apply_hunks` 做了**双向逐字节验证**：
前向 `PREV-R5 + round5.diff == 新候选`、反向 `新候选 + 反号 diff == PREV-R5`，两次 `identical=True`，
sha256 分别对上 `007cbba2…` 与 `74a58446…`（本机无 `patch.exe`，`git diff --no-index` 也不可用，故验证器自带套用实现）。

## 7. 本轮现场教训（供下一轮复用）

1. Python `re` 的「可空组 + 交替 + 量词」拼前缀**不可推理**：等价的手工子模式能 `fullmatch`，拼出来的大 OR 却不能 ⇒ 前缀识别改用显式分词器。
2. 变长词表下**词元序号 ≠ 字符数**，必须逐段累加字宽；用段序号反推长度会少算一段。
3. 「独立 `if` 落穿」这类分支级联 bug 会让前缀少剥一个词（`我想听新闻` 只剥到 `我想`），记账口径改成「最后一个被接受词元的字符末端」后消失。
4. 调试期**不要靠手算断言**：本轮两次「应该返回 3」的自陈都被探针实测推翻，一律以探针输出为准。

---

# ROUND4 · 新闻礼貌前缀小候选（2026-10-15）· **未落地，候选已回滚到现行口径**

## 0. 一句话结论

本轮目标是让 `patches/aitoy_news.py` 多接「我想听新闻」「请帮我播报两条新闻」这类**有限礼貌前缀**，
并保留全部既有保护。**实测证明现有前缀剥离做不到，重写尝试也未达标**，按「宁可不接、不许回退」的原则，
`patches/aitoy_news.py` 已**回滚为现行部署版原样**（49 304 B / sha256 `74a58446…`），
候选本体**零改动、零回归**。

## 1. 改动前后的字节状态

| 文件 | 字节 | sha256 |
| --- | --- | --- |
| `patches/aitoy_news.py.PREV-R4` | 49 304 | `74a5844641deffff1afa351ce02340674395e2c8bdbf9cd61d1ba5707eada19c` |
| `patches/aitoy_news.py`（改后 = 回滚后） | 49 304 | `74a5844641deffff1afa351ce02340674395e2c8bdbf9cd61d1ba5707eada19c` |

两者**字节完全相同**（已用 sha256 + 长度双重校验）。PREV-R4 保留在包内，作为本轮失败尝试的真实证据。

## 2. 为什么不落地：重写方案没通过「不许回退」这条线

重写思路：把 `_zh_parse` 里「一次 `re.sub` 剥前缀 + 四个 fullmatch」换成**闭集词表 + 广度优先**的显式扫描器
（礼貌词 / 代词 / 意图词 / 动作词 / 量词五张表，只吃整段命中的词元，绝不吞未知字符）。

迭代过程中该实现曾达到过：

- `selftest_news.py` 103 项 **全绿**；
- `integration_starttochat_news.py` 92 项 **全绿**；
- 必做话术命中：`我想听新闻` ✅、`请帮我播报两条新闻` ✅、`我帮你看新闻` ✅、`麻烦你给我播报两条新闻` ✅、`你看新闻` ✅、`我要播报新闻` ✅。

但它**没有稳定住**：同一时刻的对照探针里，现行版能拒的 `我两条新闻` 被误命中，且一改「数字相邻」的收尾规则，
`给我十条新闻`（现行版能命中、自测里有断言）就掉。反复权衡后判定：**风险高于收益**，不予交付。

### 根因（写下来供下一次直接复用）

现行 `patches/aitoy_news.py` 的前缀剥离靠一条 `_ZH_VERB` 可空词表 + `_strip_known_prefix` 循环，语义耦合在三处：

1. 词表里的「礼貌词」同时包含**代词**（帮我 / 给我）与**动作词**（播报 / 看 / 听），一个槽最多吃三段；
2. `_zh_parse` 第 0 遍还会先用 `re.sub("^" + _ZH_VERB + …)` **再剥一次**（这是老实现能接住 `给我两条新闻` 的关键）；
3. 数字（一 / 两 / 十 / 99…）在词表里**既是量词前缀又是条数**，剥离时吃到几个数字，条数槽就少几个。

把这三件事改成一个统一状态机时，「动作词 + 代词 + 数字 + 量词」四种相邻关系会互相干扰：
放宽「代词可收尾」→ `我两条新闻` 误命中；收紧到「数字前必须是动作词」→ `给我十条新闻` 掉；
两者都放行 → 残余里出现孤立量词，`parse_request` 又退回 None。**下一次动手应当先定死数字语义**
（建议：剥离只允许在「数字前一位是动作词」或「数字前一位是代词且该代词属于礼貌词的宾语」这两处收尾，
并给这两条规则各写一条失败复现测试），再谈词表。

## 3. 本轮实测得到的、对下一轮有用的判据

- **必做话术**（题面要求）：`我想听新闻`、`请帮我播报两条新闻` —— 现行版都返回 `None`（命中失败）。
- **必须保持的既有语义**（现行版现状，本轮一次都没被改动）：
  - `给我两条新闻`（2 条）/ `给我三条新闻`（3 条）/ `给我十条新闻`（截断到 3 条）；
  - `我不想听新闻`、`别放新闻`、`他说我想听新闻`、`如果我想听新闻` 一律 `None`；
  - 150 字边界（`MAX_ANSWER_CHARS`）与 `_headline` 截断用例；
  - 回合语义 v3.1（`TURN_OK/SUPERSEDED/ABORTED/CLOSED`、`_discard_turn`）——集成自测 92 项覆盖。
- 「我不能靠删未知字符实现命中」这条硬约束，与「必须接住多段自然前缀」是**天然敌对**的：
  能同时满足两者的方案只能是**闭集词表的显式状态机**，不能用正则 OR 兜底（正则分支先到先得，
  实测 `^(?:我|你)(?:看)?` 对 `我帮你看新闻` 只给 span (0,1)，`^(?:我|你)(?:(?:播报|…))?` 直接吃 0 字）。

## 4. 本轮未交付、也未改动的清单

- 未新增/未改动任何测试（`selftest_news.py`、`integration_starttochat_news.py` 保持原样，均全绿）；
- 未生成 round4 diff（候选与现行口径字节相同，空 diff 无意义）；
- 未部署、未连服务器、未改任何主链文件、未改 music-candidate 下任何文件。

## 5. 验证（2026-10-15 顺序执行，零网络 / 零 LLM / 零 TTS）

```
python selftest_news.py                 -> SUMMARY: 103 checks, 0 FAIL   (exit 0)
python integration_starttochat_news.py  -> SUMMARY:  92 checks, 0 FAIL   (exit 0)
```

原样输出见 `evidence/round4-20261015.txt`。

---

# AIToy 玩偶 · 新闻播报（中新网公开 RSS）候选包

离线候选包：**默认关闭、未部署**。本目录不含任何已生效变更；不改服务器、不写数据库、不调用付费服务、
不调用 LLM、不改网络/代理设置、不给其它 agent 加 schema。

| 文件 | 说明 |
| --- | --- |
| `patches/aitoy_news.py` | 候选模块本体（默认关闭；接入点与 `aitoy_local_route.py` 同一处） |
| `selftest_news.py` | 离线自测：零网络 / 零 LLM / 零 TTS，**101 项检查**（含 2026-10-14 新增 39 项），全绿退出码 0（修复② 后重跑仍全绿） |
| `fixtures/chinanews-scroll-news.xml` | 录制的中新网即时新闻 RSS 原始响应（生产数据源） |
| `fixtures/chinanews-finance.xml` | 录制的中新网财经 RSS 原始响应（**仅作证据**，本候选不接入） |
| `fixtures/SOURCE.md` | 抓取事实：URL / 时间(带时区) / HTTP 状态 / 字节数 / 条目数 / 最新 pubDate |
| `fixtures/news-shuffled-dates.xml` | **合成**夹具（非真实新闻）：乱序 + 无日期 + 坏日期 + 同刻两种时区表示，用于排序/时效用例 |
| `fixtures/news-long-titles.xml` | **合成**夹具（非真实新闻）：3 条 60+ 字长标题，用于 150 字边界用例 |
| `FIXES_20261014.md` | 2026-10-14 第一轮三处修复（修复①）的修前/修后对照、file:line、测试与抓取证据 |
| `ROUND2_FIXES_20261014.md` | **新增**（修复②）：回合语义 v3「问题→旧代码→新代码→为何这样改→验证方式」 |
| `round2.diff` | **新增**（修复②）：`patches/aitoy_news.py.PREV` → 现行 `patches/aitoy_news.py` 的标准 unified diff（`git apply` 可套用） |
| `patches/aitoy_news.py.PREV` | **新增**（修复②）：改动前的原文（39 216 B / sha256 `b40d24ee…`），即 `round2.diff` 的左侧 |
| `integration_starttochat_news.py` | **新增**（修复②）：按现役 `startToChat` 真实顺序驱动的回合语义集成自测，**82 项检查**，零网络 / 零 LLM / 零 TTS |
| `evidence/integration-turn-20261014.txt` | **新增**（修复②）：2026-10-14 两份离线自测的原样输出（含命令与退出码） |
| `ROUND4_NEWS_POLITENESS_20261015.md` | **新增**（第四轮）：礼貌前缀候选尝试的结论与根因；本轮**回滚到现行口径**（见文首） |
| `patches/aitoy_news.py.PREV-R4` | **新增**（第四轮）：本轮改动前的真实副本（49 304 B / sha256 `74a58446…`，与现行部署版字节相同） |
| `evidence/round4-20261015.txt` | **新增**（第四轮）：2026-10-15 两份离线自测的原样输出（103 / 92 项，0 FAIL，退出码 0） |
| `round5.diff` | **新增**（第五轮）：`patches/aitoy_news.py.PREV-R5` → 现行候选的标准 unified diff（2 hunks，+136/−2；双向 `apply_hunks` 校验字节一致） |
| `patches/aitoy_news.py.PREV-R5` | **新增**（第五轮）：本轮改动前的真实副本（49 304 B / sha256 `74a58446…`，与现行部署版字节相同） |
| `ROUND5_NEWS_POLITENESS_20261015.md` | **新增**（第五轮）：礼貌前缀落地报告（数字语义定死、实现面、双向 diff、全部实测数字） |
| `evidence/round5-20261015.txt` | **新增**（第五轮）：2026-10-15 两份离线自测的原样输出（112 / 98 项，0 FAIL，退出码 0） |
| `SHA256SUMS.txt` | 本目录全部交付文件的 sha256（不含 SHA256SUMS.txt 自身；本轮新增自 sha 说明见文件尾） |

---

## 1. 支持与拒绝的句式（中文优先；英/西仅留位，路由层不接）

### 支持（命中即由本模块播报，不再进入原聊天/LLM）

| 用户说法（示例） | 解析结果 |
| --- | --- |
| 今天有什么新闻 / 今天有什么新闻吗 / 今天有新闻吗 | 综合要闻，2 条 |
| 有什么新闻 / 有什么新闻？ | 综合要闻，2 条 |
| 今天新闻 / 今天的新闻 / 最新新闻 | 综合要闻，2 条 |
| 播报新闻 | 综合要闻，2 条 |
| 来一条要闻 / 读一条新闻 | 综合要闻，1 条 |
| 给我两条新闻 / 给我三条新闻 | 综合要闻，2 / 3 条 |
| 念三条资讯 | 综合要闻，3 条 |
| 给我 99 条新闻 / 四条新闻 | 综合要闻，**3 条**（上限截断） |
| 给我两条科技新闻 / 科技新闻 / 今天有什么经济新闻 | 解析出分类（科技/财经），但**源无分类** → 见 §2 |
| 体育新闻两条 / 财经新闻三条 / 有什么体育新闻吗 | 同上（数量后置语序也支持） |

### 明确拒绝（返回 `False`，交回原聊天，本模块不插话）

- 否定/禁止：我不想听新闻、别放新闻、不要播报新闻
- 假设/条件：如果今天有什么新闻就告诉我、假设有什么新闻
- 引述/转述：他说今天有什么新闻
- 元问题/功能询问：新闻功能怎么用、这个新闻插件报错、新闻联播几点开始
- 别的需求：今天天气怎么样、给我讲个笑话、把灯调亮一点、23乘17是多少、你会说西班牙语吗
- 非当天泛问：明天有什么新闻、昨天有什么新闻
- 无法理解的数量词：给我 0 条新闻、0 条新闻、十几条新闻、一条
- 光杆「新闻」不计入拒绝项：它等价于「有什么新闻」（综合要闻 2 条）——这是有意为之。

英/西：解析模板留位（`give me two news` / `noticias de hoy` 能解析出结构化请求），但
`route_news` 在 `language != "zh"` 时直接返回 `False`，**不播报**。未验收。

---

## 2. 不伪造分类（硬约束）

- 现场取证：`https://www.chinanews.com.cn/rss/scroll-news.xml` 的 `<item>` 只有
  `title / link / description / pubDate`，**没有 `<category>`**（selftest 里 `parser_no_category_field`
  用夹具原文断言这一点）。同类 `/rss/finance.xml` 也没有 `<category>`。
- 因此本候选**只支持综合要闻**。用户点名「科技/财经/体育」时：
  - 播报一句短说明：`我这儿只有综合要闻，科技分类暂时查不了。`（20 字）
  - **不抓取**（`fetch == 0`）、**不循环追问**、**不自称能查分类**、**不按 URL 路径猜分类**（猜分类=伪造分类）。
- 未来若要真分类：必须换到「确有分类字段」的源（例如另一个带分类的 RSS），
  并且届时要把分类词与源字段做映射——本候选不做这件事。

---

## 3. 播报格式、条数与长度

- 每次最多 **3 条**（默认 2 条）。用户要更多（如「99 条」）按 3 条播报，不报错、不追问。
- 播报 = **来源 + 日期 + 标题**（+ 源里确有 description 时的源摘要），格式：
  `中新网即时新闻，2条要闻，今天 标题一；　摘要一；昨天 标题二；　摘要二。`
  - 来源名固定以 `中新网` 打头；RSS 频道名（`中新网即时新闻`）作为补充，两者都来自源原文。
  - 日期：条目就是「今天」时说「今天」，就是「昨天」时说「昨天」，否则说 `X月X日`。
- 标题：源原文，超 42 字截断并加 `…`，修剪尾部标点。
- 摘要：**仅当源里确有非空 description** 才用，且只用源文本（清理空白），超 40 字截断加 `…`。
  本模块不含任何 LLM 调用，**没有"编正文/改写事实"的代码路径**。
- 整段答案上限 **150 字**（`MAX_ANSWER_CHARS = 150`，2026-10-14 从 200 收口）：
  - 与现役护栏**同口径**（`patches/aitoy_reply_limit.py:7 REPLY_CHARACTER_LIMIT = 150`）；
    旧实现播 200 字再由护栏截到 150，会切在半句，现已在**生成处**就守到 150。
  - 装配方式：**整条进 / 整条退**——逐条往上加，加不下就少一条，绝不切半句；
    声明的「N 条要闻」与实际念出的条目数来自同一个列表（`_format_feed` 的 `spoken`）。
- **不念 URL**：链接只出现在返回结构与日志里（`result["items"][i]["link"]` / `result["url"]`），
  供 App 元数据使用。selftest 用 `"http" not in answer` 断言。

---

## 4. 时效诚实（硬约束）

- 所播条目里**没有任何一条是今天**时，答案前面先说：
  `最新一条是10月14日的，不是今天的。`
- 绝不把旧内容说成「今天最新」；也绝不把「今天」贴到非今天的条目上。
- 判定使用**宿主时钟**（`time.time()`，可注入 `now=` 便于自测），不依赖源里的时间串格式；
  日历日固定按 **Asia/Shanghai**（`NEWS_TZ`）折算，不看设备本地 TZ。
- 「最新一条」与 §4 的日期文案、§3 的条目日期都取自**同一个解析后的时间戳**，
  所以排序、条数、时效文案三者不可能互相矛盾（2026-10-14 修复，见 §9）。
- 相关自测：`fresh_says_today`、`stale_declares_not_today`、`host_clock_freshness_rule`、
  `route_shuffled_freshness_line_matches_newest`、`cross_month_order_uses_timestamps`。

---

## 5. 缓存、超时与"不重复回答"

| 项 | 行为 |
| --- | --- |
| 单次 HTTP 超时 | **6 秒**（`HTTP_TIMEOUT_S = 6`，`urllib.request.urlopen(timeout=6.0)`）；同步调用只发生在 `asyncio.to_thread` 的工作线程里，不占事件循环 |
| 重试 | **不重试**。一次请求一次结果，超时/错误直接走短句（无重试风暴） |
| 缓存 | 进程内 `_CACHE[url]`，默认 TTL **600 秒**（`AITOY_NEWS_TTL` 可改，上限 3600） |
| 缓存命中 | TTL 内同一查询不再抓取；selftest 断言 `calls == 1`（抓 1 次、命中 1 次） |
| 缓存过期 | TTL 过后重新抓取（selftest 断言 `calls == 2`） |
| 抓取期间回合失效 | 抓取返回后按**共享回合代数**复核（`gen` / `sentence_id` / `abort` / `close`，见 §10）；已失效则整条丢弃：不发 STT、不进 TTS、不写历史、不动 `sentence_id`、不清 `abort` —— **并返回 `True`**（不回落聊天） |
| 响应体上限 | **512 KiB**（`MAX_BODY_BYTES`）。超限即放弃该次抓取（`too_large`）：不解析、不缓存、不播报内容，只给一句短说明 |
| 失败后重复回答 | 已纳入防重：`state["sent"]` 在 `send_stt_message` 之后立即置 `True`；且**命中之后无论结局一律返回 `True`**（§10.3），主链不会再答一遍。STT 发出后复核不通过时，旧 STT 已发出但**不写 dialogue、不进 TTS 队列、不 store_tts_text** |

失败短句（全部是一句，不追问）：

| 状态 | 播报内容 |
| --- | --- |
| 超时 | `新闻源这次超时了，稍后再问我一次吧。` |
| HTTP 错误 | `新闻源这次没回应，稍后再问我一次吧。` |
| 网络错误（连不上） | `现在连不上新闻源，稍后再问我一次吧。` |
| 坏数据（解析不出来） | `新闻源给的数据读不出来，稍后再试。` |
| 空数据（没有条目） | `这会儿没拿到新闻，稍后再问我一次吧。` |
| 响应体超限（>512 KiB） | `新闻源这次的数据太大了，我没敢念，稍后再试。` |
| 慢查询返回时回合已失效 | **什么都不播**（不发 STT、不进 TTS、不覆盖回合、不写历史）——静默丢弃、**返回 `True`**（绝不回落给 LLM 再答一遍），日志记 `discarded=superseded|aborted|closed` |
| 无当天新闻 | 正常播报 + §4 的「最新一条是 X月X日的」前缀（不是错误） |
| 分类请求 | §2 的一句短说明 |

---

## 6. 开关与回滚

### 开关（**默认关闭**，两道闸都要过）

1. **env 总闸**：`AITOY_NEWS=1`（真值集：`1/true/yes/on`，大小写不敏感）。缺失或其它值 = 关闭。
2. **单板 MAC 白名单**：`TARGET_MAC = "d0:cf:13:31:63:d4"`。设备 MAC 不匹配 = 不处理。
3. **agent 白名单（fail-closed）**：`AGENT_WHITELIST = ("ag_rabbit_r26_zh", "ag_rabbit_r26_en", "ag_rabbit_r26_es")`。
   - 从 `conn.agent_id / agentId / agent / config / role_id` 依次取标识；
   - **取不到标识 = 拒绝**；`role_id` 恰等于 MAC（说明"没有标识"）也拒绝；
   - 现场要放开时用 env 显式声明：`AITOY_NEWS_AGENT=ag_xxx`（仍必须在白名单内，否则拒绝）。

可选 env：`AITOY_NEWS_URL`（换源，默认中新网 scroll-news）、`AITOY_NEWS_TTL`（秒）。

### 接入（未执行，仅供参考）

`core/handle/receiveAudioHandle.py` 的 nointent 分支，`route_lighting_command` 之后、意图分析之前：

```python
try:
    from patches.aitoy_news import route_news
except Exception:                     # 导入失败：降级为"不处理"
    async def route_news(conn, text):
        return False
...
    if await route_news(conn, actual_text):
        return
```

新闻命中在意图分析之前，因此命中时**不会**再走 LLM/工具链（省一次 token 与一次误答）。

### 回滚

1. 关闸：删掉 `AITOY_NEWS`（或置 0），**然后重建 voice 容器**，模块才不再处理任何话；即使接入点还在也不影响原聊天。
   - **更正（2026-10-14）**：env 来自 compose 编排，改/删 env **不会**在运行中的进程里立刻生效——必须重建容器，
     且只重建语音服务即可：
     ```bash
     docker compose up -d --force-recreate --no-deps xiaozhi-esp32-server
     ```
   - 依据：同族部署记录（`city-weather-candidate/README.md:133`「只重建 voice：… `--force-recreate --no-deps
     xiaozhi-esp32-server`」、`:142`「立即失效：删掉（或置 0）`AITOY_CITY_WEATHER` 环境变量 → 只重建 voice」）；
     本候选包与那份记录出自同一次部署取证。此前 README 写的"删/置 0 即立刻生效"是错的。
2. 撤接入：删掉 `receiveAudioHandle.py` 里上面那 3 行 `if` 与导入块（本包**未改动**该文件）。
3. 删模块：`patches/aitoy_news.py`。本模块**不落地任何磁盘状态**（无文件、无数据库、无队列），
   删掉即彻底消失；缓存只在进程内，随进程结束释放。注意：这个文件是 bind-mount 进容器的，
   换 inode（删/换文件）后普通 `docker compose up -d` 不会重建容器，同样要走上面的
   `--force-recreate` 才彻底。
4. 本模块不改任何 env、不改网络/代理设置、不注册任何 agent 配置，所以没有需要反向清理的全局改动。

---

## 9. 2026-10-14 修复

见 `FIXES_20261014.md`（修前/修后对照 + file:line + 测试与抓取证据）。摘要：

| # | 问题 | 修法 | 关键位置 |
| --- | --- | --- | --- |
| ① | async 路由里直接同步抓取，会阻塞事件循环 | 所有阻塞 HTTP 一律 `await asyncio.to_thread(...)`；抓取前后复核回合快照，失效即静默丢弃（**修复②** 把判据升级为共享回合代数、返回值改为 `True`，见 §10） | `patches/aitoy_news.py:381-424`（`load_feed`）、`:401`（to_thread）、`:650-739`（回合语义 v3 块）、`:848-851`（抓取后复核） |
| ② | 播报上限写 200 字，会被现役 150 字护栏切半句；条数与实际播出可能不一致 | `MAX_ANSWER_CHARS = 150`；按**完整条目**装配（加不下就少一条），`result["count"]` 与答案同源 | `:70`（常量）、`:606-625`（`build_answer` 返回 `(answer, spoken)`）、`:626-646`（`format_answer`）、`:917-925`（`_format_feed`） |
| ③ | 用 `sort(reverse=True)` 配日期字符串：`date=None` 的条目被翻到最前，还被当作「最新一条」 | 按**解析后的时间戳**（`email.utils.parsedate_to_datetime` + 显式 `Asia/Shanghai`）排序；无时间戳条目稳定排在最后 | `:441-485`（`parse_pubdate` / `_pub_epoch` / `_epoch_label`）、`:527-534`（`_item_sort_key`）、`:595-605`（`_freshness_prefix`） |

修复不引入任何新依赖（只用标准库 `asyncio` / `urllib` / `email.utils`），开关、MAC/agent 闸门、`state["sent"]` 防重复、TTL 600s 缓存、不念 URL 等既有性质保持不变。

> 同日晚些的**修复②**（回合语义 v3 与返回值语义）不在本表：它改的是§5/§6 的回合与返回值口径，
> 见 §10、`round2.diff`、`ROUND2_FIXES_20261014.md`。上表的 `file:line` 已按修复② 之后的文件刷新。

---

## 10. 回合语义 v3 与返回值语义（2026-10-14 修复②）

### 10.1 为什么必须用「共享回合代数」

现役入口 `core/handle/receiveAudioHandle.py:94 startToChat` 每次收到一条输入，第一件事就是
`invalidate_lighting_reply(conn)`（定义在 `patches/aitoy_lighting.py:287-289`）：

```python
conn._aitoy_lighting_generation = getattr(conn, "_aitoy_lighting_generation", 0) + 1
```

而入口**不更新 `sentence_id`**（`sentence_id` 只在真正开新回复时才轮换）。所以「慢抓取还在路上、
用户又说了新话」时：`sentence_id` 没变、`client_abort` 往往是 False（新输入是另起一句，不是中止），
**只有 `conn._aitoy_lighting_generation` 变了**。

修复① 只比 `(sentence_id, client_abort)`，于是旧请求抓完回来仍被判「有效」继续发声；更要命的是它把这条
旧输入当成「未处理」（返回 `False`），主链接着走 `handle_user_intent` → `send_stt_message` →
`conn.chat`，让 LLM 把同一个问题再答一遍。修复② 同时改掉这两点。

### 10.2 快照与复核（`patches/aitoy_news.py:650-739`）

- **快照**（长 await 之前拍，`:685` `_turn_snapshot`）：`gen`（共享代数，取不到 = `None`）、
  `sentence_id`、`abort`（起点 `client_abort`）、`close`（`close_after_chat`）、
  `stop`（`stop_event.is_set()`，没有该属性 = False）。纯只读，不动 `conn` 任何状态。
- **复核**（`:694` `_turn_check`，纯只读，**绝不清 abort**）返回四值之一：

| 裁决 | 判据 |
| --- | --- |
| `superseded` | 共享代数变了（新输入 = 入口 `invalidate_lighting_reply` 再 +1），**或** `sentence_id` 变了 |
| `aborted` | 归一化之后 `abort` 由 `False` 变 `True` —— 只认这一次跳变；**起点已经是 `True` 的上一轮遗留**由 `_normalize_stale_abort`（`:716`，清零 `:727`）在命中后、任何 await 之前受控复位 |
| `closed` | `close_after_chat` 或 `stop_event.is_set()` |
| `ok` | 以上都不成立 |

  判据顺序固定为 `superseded → aborted → closed`（同时成立时，日志里出现的是前者）。
- **复核点共 4 处**：抓取后（`:871`，`phase=after_fetch`）、发声前（`:902`，`before_send`）、
  `_send_answer` 内 STT 之前（`:778`）与 STT 之后（`:785`）；另在发声窗口起点再取一次快照（`:912`），
  该快照 `abort` 已为真即丢弃（`phase=send_snapshot`）——**v3.1 取代 v3.0 的 `after_abort_clear`**。
- **abort 的清理时机（v3.1）**：命中之后、**任何 await 之前**由 `_normalize_stale_abort`（`:716`，清零 `:727`）
  把上一轮遗留的 `client_abort` 受控复位（与现役主链 `receiveAudioHandle.py:162` 同款）；等待期间
  （抓取 / STT）**绝不清**。v3.0 的「确认 ok 之后清一次、清完再复核」**已删除**——在 await 之后清，
  等于把用户刚发来的新打断一起吞掉。
- 本模块**只读**共享代数，**不新增**自己的「当前回合」全局计数；`gen` 取不到时（旧 hook / 精简桩）
  自动退化为 `sentence_id + abort + close`，日志标 `gen=absent`，不报错。

### 10.3 返回值语义（**命中即 True**，本轮最关键）

| 情形 | 返回 | 理由 |
| --- | --- | --- |
| 未命中 / 开关关 / 非目标 MAC / 未授权 / 语言不支持 | `False` | 这本来就不是本模块的活，必须交回原聊天 |
| 命中且正常播报 | `True` | 接管完毕 |
| 命中但只能播失败短句（超时/HTTP/网络/坏数据/空数据/超限） | `True` | 已经用短句答过，再回落 = 同一个问题被 LLM 答第二遍 |
| 命中但被新回合淘汰 / abort / 连接关闭 | `True` | 旧 STT 可能已经发出；回落 = 同一个问题被 LLM 答第二遍（**本轮必修缺陷**） |
| 命中但发送失败（无 `tts`）/ 内部异常 | `True` | 同上；异常分支还要看 `state["sent"]` |

调用方是 `if await route_news(...): return`，**返回 `False` = 交回主链**（`handle_user_intent` →
`send_stt_message` → `conn.chat`），所以「parse 出命中之后一律 True」。
判定锚点：`:834` 的 `parsed = True`（命中后置位）、`:914` 的 `return True if parsed else bool(state["sent"])`。
失效回合的正确断言永远是「**主链停止 + 零副作用**」，**不是** `got is False`。

### 10.4 日志与计数（审计口径）

- 每次命中一条 info（前缀仍是 `[aitoy news]`，**未改前缀**）：
  `[aitoy news] status=… agent=… count=… chars=… answer=… sent=True|False discarded=<superseded|aborted|closed|send_failed|exception|null> gen=… meta=…`
- 回合被丢弃时另有一条：
  `[aitoy news] turn discarded=<reason> phase=<after_fetch|before_send|send_snapshot> sent=False gen=… snapshot_gen=… sid=… snapshot_sid=… abort=… snapshot_abort=… close=…`
- `_STATS` 新增按原因分桶的 `discarded`（`superseded` / `aborted` / `closed` / `send_failed` / `exception`），
  同时照旧累加 `stale_turn`（只在三种**回合**原因时 +1，与原口径一致）；`meta=` 里带上整份分桶。
  事后一句话审计：`sent=True` = 真的播了；`sent=False discarded=superseded` = 旧回合静默丢弃且**没有**回落聊天。
- `_reset_for_test()` 已改为嵌套安全（`:794-802`），分桶计数也能被清零。

### 10.5 与修复① 的关系（哪些**没有**动）

修复① 的「抓取前后复核」方向是对的，缺陷在**返回值**（`return False`）与**判据太窄**（只有
`sentence_id + client_abort`）。修复② 保留 `asyncio.to_thread` 不阻塞事件循环、150 字护栏、时间戳排序、
TTL 缓存、MAC/agent 闸门、`state["sent"]` 防重复、不念 URL、日志前缀等全部既有性质，只换掉回合判据与
返回值口径。对照与验证见 `ROUND2_FIXES_20261014.md`、`round2.diff`、
`evidence/integration-turn-20261014.txt`（`integration_starttochat_news.py` 92 checks, 0 FAIL）。

---

## 7. 已知边界与未验收项

- **只支持综合要闻**（源无分类字段）。`/rss/finance.xml` 虽已录制存在，但本候选**不接入**；
  `/rss/it.xml` 现场探测返回 HTTP 200 但只有 454 字节（疑为错误页），也未接入。
- **英/西仅留位**：能解析、路由层直接拒绝，**未在真机验收**，也没有对应语言的播报文案。
- **未在真机验收**：本包是离线候选。未在 `ag_rabbit_r26_zh` 设备上跑过，未验证真机 TTS 断句、
  `install_reply_limit` 与现役插件（`get_news_from_chinanews.py` / `get_news_from_newsnow.py`）
  的优先级冲突，也未验证与 `route_lighting_command` 的顺序叠加效果。
- **真机 TTS 断句**：150 字是按**字符**守的，TTS 怎么断句、会不会在「；」处停顿，只能在真机听。
  离线自测只保证「送进 TTS 的文本 <=150 字且以句号收尾」。
- **慢查询的线程不可取消**：`asyncio.to_thread` 包住的调用即使已判定回合失效也无法从外部打断，
  它会照常把 HTTP 读完再被丢弃（丢的是结果，不是那次请求）。要真正省掉这次 I/O，得换成可取消的
  `httpx.AsyncClient`（本机无现役 httpx 证据，故未引入新依赖）。
- **与现役新闻插件的重叠**：服务器上已有 `plugins_func/functions/get_news_from_chinanews.py`。
  本包若接入且命中，会**先于**意图分析返回，等于抢在现役插件之前接手；未做互斥开关。
  若要二者共存，建议给现役插件的触发词留出更窄的范围，或直接不接入本包。
- **150 字上限只减条数、不切半句**：条目多或标题长时，后面的条目**整条不播**（声明的条数同步变少，
  见 §3）。这是长度控制的取舍，不是数据缺失。
- **摘要 40 字截断**：源 description 常见 100+ 字，超长只保留前 40 字加 `…`。
- **缓存是进程内、按 URL 键**：多进程/多设备不共享；进程重启后第一次请求必定重新抓取。
- **宿主时钟依赖**：§4 的"今天"判定基于设备本地时钟。设备时钟漂移会让时效判定跟着偏
  （selftest 用注入时钟验证的是逻辑，不验证设备时钟本身准不准）。
- **RSS 结构漂移**：解析对"没有 `<item>` / 没有 `<title>` / 坏 XML"都能安全退化成短句
  （`parser_drops_untitled` / `parser_bad_xml_reports_error` / `parser_empty_reports_error`），
  但**不保证**中新网改版后仍能解析；改版时以 selftest 夹具重新录制即可复测。
- **未做**：不做联网搜索、不做 LLM 摘要、不做翻译、不做多源聚合、不做分类映射、不写数据库。

---

## 8. 离线自测

```
python -W error::SyntaxWarning selftest_news.py                 # 旧自测：101 checks, 0 FAIL
python -W error::SyntaxWarning integration_starttochat_news.py  # 回合语义 v3.1 集成自测：92 checks, 0 FAIL
```

- 零网络：所有 HTTP 走注入的 `fetch` 桩；夹具是本地文件。
- 零 LLM：模块里没有 LLM 调用路径。
- 零 TTS：`core.*` / `patches.aitoy_reply_limit` 全部是模块桩，只记录调用（`sent` / `dto_queue` / `history`）。
- 结果：**101 checks, 0 FAIL**，退出码 0（修复② 后重跑仍全绿；原样输出见 `evidence/integration-turn-20261014.txt`）。
  覆盖：开关与 env、默认源、数量词解析（含 0 条 / 99 条 / 十几条）、
  支持句式 25 例、拒绝句式、分类短说明（含"不抓取"）、夹具解析（30 条 / 最新 2026-10-14 / 链接保留 /
  标题来自源）、时效（今天 vs 非今天）、缓存命中与过期、超时 ≤6s、各类失败短句、
  发送路径与 state['sent'] 防重复、MAC/agent/语言三道闸、故障注入（发送前故障→**`True` 且零副作用**；
  发送后故障→`True` 且不重发）。
- **修复② 同步改了 3 条断言口径**（不是删检查，总数仍 101）：`fault_before_send_returns_false` 改名
  `fault_before_send_returns_true_no_side_effect`；`route_slow_fetch_stale_turn_discarded` 与
  `route_abort_during_fetch_discarded` 由「`is False`」改为「`is True` + 零副作用 + `discarded` 分桶
  （`superseded` / `aborted`）」。理由见 §10.3；失效回合的正确断言是「**主链停止 + 零副作用**」。
- 2026-10-14 新增 39 项（原 62 项全部保留）：
  - **不阻塞事件循环**（`load_feed_is_async`、`fetch_path_uses_bounded_thread`、
    `route_sync_fetch_runs_in_thread`、`route_sync_fetch_timeout_bound`、
    `route_sync_fetch_does_not_block_loop`、`route_sync_fetch_off_loop_thread`、
    `route_cache_ttl_no_second_fetch`、`fetch_coroutine_supported`、`feed_at_limit_ok`、
    `feed_too_large_reports_short_line`、`feed_too_large_discarded_not_cached`、
    `route_slow_fetch_stale_turn_discarded`、`route_abort_during_fetch_discarded`、
    `stale_discard_keeps_turn_usable`）：同步桩 0.12 秒阻塞被证明发生在工作线程（其间事件循环仍在
    推进 ≥3 次 tick），超时永远是 6000 ms，`MAX_BODY_BYTES+1` 判超限且不缓存，
    回合被顶掉/被 abort 时整条丢弃（无 STT、无 TTS、无历史），丢弃后同一连接仍可正常播报。
  - **150 字边界**（`long_fixture_parses`、`long_answer_within_guard`、
    `long_answer_item_count_consistent`、`long_answer_no_partial_sentence`、
    `long_title_truncated_keeps_full_sentence`、`single_long_title_within_guard`、
    `route_long_tts_within_guard`、`route_long_result_count_matches_tts`）：
    3 条 60+ 字标题（合成夹具）最终播报 107 字、声明 2 条并实际念 2 条、以「…。」收尾。
  - **排序与时效同源**（`shuffled_fixture_parses`、`shuffled_sorted_by_timestamp_desc`、
    `undated_items_go_last`、`undated_items_have_no_date`、`newest_is_truly_newest`、
    `equal_instants_keep_source_order`、`naive_pubdate_assumed_asia_shanghai`、
    `undated_item_not_called_newest`、`date_field_is_shanghai_calendar_day`、
    `sort_key_flags_undated_last`、`route_shuffled_newest_first`、
    `route_shuffled_future_item_not_called_today`、`route_shuffled_freshness_line_matches_newest`、
    `shuffled_answer_no_url_and_count_ok`、`fmt_date_label_matches_parsed_date`、
    `cross_month_order_uses_timestamps`、`cross_month_freshness_line`）：
    乱序源排序后无日期/坏日期条目在最后且互不越位、未来条目不会被叫成「今天」、
    9 月条目与 10 月条目跨月也不再靠字符串比较排错。
- **回合语义 v3 集成自测**（`integration_starttochat_news.py`，修复② 新增、v3.1 扩到 **92 checks, 0 FAIL**）：
  按现役 `startToChat` 的真实顺序驱动（`invalidate_lighting_reply` → abort 处理 →
  `route_lighting_command` → `_aitoy_local_route` → 天气路由（契约替身）→ `route_news` →
  `handle_user_intent` → `send_stt_message` → `client_abort=False` → `conn.chat`），
  零网络 / 零 LLM / 零 TTS（`core.*` 与 `patches.aitoy_reply_limit` 全是内存桩，只记录调用）：
  - **a / b**：慢抓取等待期间新输入只让共享代数 +1、`sentence_id` 不变 → 旧请求返回 `True`、
    主链 0 次（intent / STT / `conn.chat`）、零副作用（无 STT / 无 TTS / 无历史 / 无 `store_tts_text`）、
    `discarded=superseded`；同类并发两条时后一条正常播报、前一条不重复回答。
  - **c / d**：天气→新闻、新闻→天气（两个路由共用同一个共享代数，互不越位）。
  - **e**：转普通聊天（未命中）→ `False`，LLM **恰好 1 次**，且不抓取。
  - **f1**：同一代之下 `abort` False→True → 丢弃且 **`abort` 不被清掉**（等待期间绝不清）。
  - **f2**（v3.1 改写）：起点 `abort=True`（上一轮遗留）在命中后、任何 await 之前被归一化为 `False`，
    正常播报；断言点由「发声前受控清掉」改为「窗口开始处已归一化」。
  - **f3 / f4**（v3.1 新增）：起点遗留 `True` → 抓取途中再次 abort（丢弃且 **`abort` 保持 `True`**）；
    起点遗留 `True` → STT await 期间再次 abort（已发出的 STT 不回收，不写历史 / 不进 TTS 队列 / 不 `store_tts_text`）。
  - **g**：`close_after_chat`（抓取中变 True / 一开始即 True）与 `stop_event` 三种关闭 → `True` + 零副作用。
  - **h**：`send_stt_message` 的 await 期间换回合 → 旧 TTS **0** 条、旧历史 0 条、主链不重复回答。
  - **i**：有效请求 → TTS 三条 DTO + `store_tts_text` + 两条历史 + `install_reply_limit` +
    `sentence_id` 轮换 + 送进 TTS 的文本 ≤150 字。
  - **j / k**：失效回合不写上下文、不落任何状态、不动 `sentence_id` / 不清 `abort`；旧 hook 没有
    `_aitoy_lighting_generation` 时退化为 `sentence_id` 判据并标 `gen=absent`。
  - **l / m / n**：失败播报（超时短句）、发送失败（无 `tts`）、内部异常 → 一律 `True` 且零副作用。
  - **o1–o4**：防御性复核（故障注入：`close_after_chat` 在第 N 次读取时翻转）——`before_send`、
    `send_snapshot`、STT 之前、STT 之后四个点各打一次；它们之间没有 await，正常路径打不到，
    只有注入才能证明「复核一旦不是 ok 就整条丢弃、一个字都不发、上层照样 True」。其中 o2 用
    `AbortFlipConn(flip_at=4)` 专打 `send_snapshot` 分支（v3.1 起 o3 / o4 的翻转点相应前移 6→5、7→6）。

### 10.6 v3.1 追加：起点遗留 abort 的受控归一化（2026-10-14）

**问题**：只比较「快照时 abort / 复核时 abort」，在**起点就已经是 True**（上一轮打断的遗留）时
分不出「这一次等待期间又被插话」——两次都是 True。v3.0 的折中是「确认 ok 之后、发声之前清一次」，
既把清理放在 await **之后**（窗口内的新打断被一起吞掉），也仍然没有解决判据本身。

**为什么不用递增打断标记**：现役核心 `core/handle/abortHandle.py:12-19` 的 `handleAbortMessage` 只有
`close_after_chat = False`、`client_abort = True`、`clear_queues()`、一条 `{"type":"tts","state":"stop"}` 与 `clearSpeakStatus()`；
`core/connection.py` 里 `client_abort` 只有 `:117` 初始化与 `:1166`/`:1234` 两处布尔读取，**无递增计数**。
改核心不在本包授权范围 ⇒ 选「命中后、任何 await 之前起点归一化」。

| 位置 | 行为 |
| --- | --- |
| `_normalize_stale_abort` `:716` | 命中后立刻调用；`:727` 把 `conn.client_abort` 置回 `False` 并归一化快照 |
| 删除 `:886`/`:887` | 不再有「确认 ok 之后清 abort」与 `after_abort_clear` 复核点 |
| `:901-904` | 保留 `before_send` 复核（此刻清 abort = 吞掉新打断，故不清） |
| `:912` | `send_turn = _turn_snapshot(conn)`；`send_turn["abort"]` 为真 → `_discard_turn(..., TURN_ABORTED, "send_snapshot", ...)` + `return True` |

**用例**：`f2` 改写为「窗口开始处已归一化」；新增 `f3`（起点遗留 True → 抓取途中再次 abort：丢弃且 abort 保持 True）与
`f4`（起点遗留 True → STT await 期间再次 abort：已发出的 STT 不回收，不写历史 / 不进 TTS 队列 / 不 `store_tts_text`）；
`o2` 改打 `send_snapshot` 分支（`AbortFlipConn(flip_at=4)`），`o3`/`o4` 翻转点 6→5、7→6。
集成自测 **92 checks, 0 FAIL, EXIT=0**（原 82），旧自测仍 **101 checks, 0 FAIL**。

**行号与口径**：§10.2–§10.5 里引用的 `:849`/`:880`/`:886`/`:887`/`:759`/`:766`/`:834`/`:914` 是 **v3.0 行号**；
v3.1 对应 `after_fetch` `:871`、`before_send` `:902`、`_send_answer` 内 `:778`/`:785`、
`parsed = True` `:853`、发声窗口 `:912`。不确定处按符号名检索。

## 11. 修复③：动词第二段槽补「播报」（2026-10-14，真机原话复现）

**症状**：真机两次「给我播报两条最新的新闻。」都落给 LLM（容器日志 `[aitoy news]` 0 行，同秒出现
「大模型收到用户消息」）；LLM 自述的「得借个工具去听一听」「工具好像没接上」**不是**本模块的失败句。

**根因**：`patches/aitoy_news.py:233` 的 `_ZH_VERB` **第二段**动词槽只有单字 `播`，
`给我` + `播` 被 `:295` 的前缀剥离吃掉后，残余「报两条最新的新闻」过不了四个 fullmatch ⇒ `None`。

**修复**：第二段槽补 `播报`，**长词在「播」之前**（唯一改动，+6/−1）：

```python
# :233（修复后）
_ZH_VERB = r"(?:麻烦|请|帮我|帮忙|给我|来点|来条|来个|来|放|播报|播|念|读|听|看|想|要)?(?:播报|来|放|播|念|读|听|看|想|要)?(?:一?点|一?下|一?个|一?些)?"
```

**没有动**：仍是「有限前缀 + 整体 `fullmatch`」；`_ZH_GUARD` `:94`、`MAX_COUNT` `:65`、
`MAX_ANSWER_CHARS` `:70`、`DEFAULT_COUNT` `:64` 全部未改；未删任何未知字符扩大匹配。
因新增 5 行注释，**常量块行号整体后移 5**：四个中文模式 `:244-249` → `:249-254`，自检块 `:258-266` → `:259-268`。

**测试**：`selftest_news.py` §2b `:284-320` 新增 11 条真机正例（`live_phrase_broadcast_hit` `:310`）
与 8 条负例（`live_phrase_guards_kept` `:320`）。结果 `selftest` **103 checks / 0 FAIL**（原 101）、
`integration_starttochat_news` **92 checks / 0 FAIL**、`py_compile` OK。

**diff**：`round3.diff`（1 hunk，+6/−1），左 = `patches/aitoy_news.py.PREV-R3` = `530a1298…`（真实旧字节），
右 = `patches/aitoy_news.py` = `74a58446…`（49304 B / 953 行）；`apply_back_identical=True`。

**部署**（2026-10-14 11:02:41，单文件、只重建 voice）：备份 `/opt/xiaozhi/backup/news-verb-20261014-110241/`；
容器内模块 = `74a58446…`、hook 未变 = `ffc624e0…`；`config -q` OK；healthy；8000/8002 = 200；
`AITOY_*` 13 条未漂移、录音相关 env 0；容器内真模块纯 parse 探针 7 正 + 6 负全 PASS。

**已知未覆盖**：「请帮我播报两条新闻」（三重前缀）与「我想听新闻」（句首「我」）仍是 `None`，
需要另行扩前缀结构。完整记录见 `ROUND3_FIXES_20261014.md`。

---

## SHA256SUMS.txt 自身说明

`SHA256SUMS.txt` **不包含自身**的 sha256（否则自指无法定值）。第五轮落地后，`README_NEWS.md`、
`ROUND5_NEWS_POLITENESS_20261015.md` 与 `evidence/round5-20261015.txt` 之间**不再互写对方的 sha256**
（否则哈希互相引用会循环漂移）：**核对哈希一律以本清单为唯一入口**，清单自身不入表。

**口径（第五轮明确）**：清单列出本目录**全部交付文件**（含本轮新增 `patches/aitoy_news.py.PREV-R5`、`round5.diff`、
`ROUND5_NEWS_POLITENESS_20261015.md`、`evidence/round5-20261015.txt`、`_mk_round5_diff.py`），
排除项只有三个：`SHA256SUMS.txt` 自身（自指定值）、历史清单 `SHA256SUMS-round2-20261014.txt`、
以及生成器 `_mk_sums_round3.py`（后者排除是为了让清单可重复重算、不因脚本自指漂移；
`_mk_round5_diff.py` **在表内**，与前两轮的 `_mk_*` 归档口径一致）。
包内**不留** `__pycache__/`、`_dbg_*`、`_tmp`（本轮调试脚本已清理，未进清单）。

重算方式（与本文件同目录）：`python _mk_sums_round3.py`（沿用第三轮方法学，`EXCL_DIRS={"__pycache__", ".git"}`，按相对路径排序输出 `sha256  relpath`）。
