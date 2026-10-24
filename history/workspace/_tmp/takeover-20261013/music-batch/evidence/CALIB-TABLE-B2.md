# B2 标签校准表（小项 3：风格/特点全量校准）

生成：music-batch/make_calib_candidate.py。数据来源：容器内对 Jamendo 的真 key 只读校准（round4b/4d/4e/4f/4g/4h；URL 里的 client_id 一律脱敏）。

口径说明：
- 上游对同一请求会随机返回空页（status=success、REDACTED、warnings 空），round4c/4g/4h 实测空页率 33%–42%，与请求间隔无关（round4e：间隔 5.0s 与 0.15s 两臂同型）。因此 ns=[…] 是多轮请求的原始条数序列；「可播」= 经许可白名单（by,by-sa）与 https 门过滤后的条数（去重并集）。单次 0 不等于「标签不存在」。
- and_ok/and_bad = 用 include=musicinfo 逐条核对返回曲目是否真的带该标签（验证上游有没有整体回退到无关曲目）。
- 多标签是 AND 语义：jazz,piano 等组合页内 both=20/20、partial=0、none=0（round4f 铁证）。

| 维度 | 槽位 | 旧 tags | 旧 verified | 新 tags | 新 verified | 实测（真 key 只读） | 本轮决定 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 曲风 | 放克 | funk | True | funk | True | round4h tags=funk ns=[50,0,50] 可播 5 / and_ok=100 and_bad=0 | 保持 |
| 曲风 | 爵士 | jazz | True | jazz | True | round4h tags=jazz ns=[50,50,50] 可播 4 / and_ok=150 and_bad=0 | 保持 |
| 曲风 | 摇滚 | rock | True | rock | True | round4h tags=rock ns=[0,50,50] 可播 15 / and_ok=100 and_bad=0 | 保持 |
| 曲风 | 电子 | electronic | True | electronic | True | round4h tags=electronic ns=[50,50,0] 可播 17 / and_ok=100 and_bad=0 | 保持 |
| 曲风 | 钢琴 | piano | True | piano | True | round4h tags=piano ns=[0,50,50] 可播 14 / and_ok=100 and_bad=0 | 保持 |
| 曲风 | 民谣 | folk | False | folk | True | round4g tags=folk ns=[50,50,0] 可播 12 / and_ok=100 and_bad=0 | 校准转 verified |
| 曲风 | 国风 | chinese + traditional | False | guzheng | True | round4g tags=guzheng ns=[24,0,0] 可播 18（池约 24）；对照 chinese 可播 17、traditional 可播 7；旧值是两条标签的 AND 语义 => 实测必空 | 换单标签（本轮最关键的修复） |
| 曲风 | 圣诞 | christmas | False | christmas | True | round4g tags=christmas ns=[50,0,50] 可播 4 / and_ok=100 and_bad=0 | 校准转 verified |
| 曲风 | 嘻哈（新） | - | - | hiphop | True | round4g tags=hiphop ns=[50,50,50] 可播 15 / and_ok=144 and_bad=6；对照 rap 同一页 and_ok=45 and_bad=105（上游大量回退） | 说唱/rap 说法统一走 hiphop |
| 曲风 | 乡村（新） | - | - | country | True | round4g tags=country ns=[50,50,0] 可播 15 / and_ok=100 and_bad=0 | 新增可播槽位 |
| 曲风 | 流行（新） | - | - | pop | True | round4g tags=pop ns=[0,50,50] 可播 17 / and_ok=100 and_bad=0 | 新增；同时是兜底标签 |
| 曲风 | 蓝调（新） | - | - | blues | True | round4g tags=blues ns=[50,0,0] 可播 4 / and_ok=50 and_bad=0 | 新增可播槽位（池小） |
| 曲风 | 雷鬼（新） | - | - | reggae | True | round4g tags=reggae ns=[50,0,0] 可播 4 / and_ok=50 and_bad=0 | 新增可播槽位（池小） |
| 曲风 | 儿歌（新） | - | - | children | True | round4g tags=children ns=[0,50,0] 可播 3 / and_ok=50 and_bad=0；对照 kids ns=[46,46,0] and_ok=44 and_bad=48（一半不是儿歌） | 新增；用 children 而非 kids |
| 曲风 | 古典（未加入） | - | - | - | - | round4d/4g tags=classical 可播 4，但集中在非流行段（要 offset 扫描才拿到） | 如实拒绝（词表里保留） |
| 曲风 | 金属（未加入） | - | - | - | - | round4d tags=metal 可播 1 | 如实拒绝（词表里保留） |
| 曲风 | 二胡（未加入） | - | - | - | - | round4g tags=erhu 可播 0（标签有效，但本部署许可白名单 by,by-sa 内没有可播曲目） | 如实拒绝（词表里保留） |
| 情绪 | 轻快 | happy | True | happy | True | round4h tags=happy ns=[0,50,50] 可播 11 / and_ok=100 and_bad=0 | 保持 |
| 情绪 | 欢快 | happy | True | happy | True | 同「轻快」（同一个标签） | 保持 |
| 情绪 | 安静 | chillout | True | chillout | True | round4h tags=chillout ns=[50,50,0] 可播 4 / and_ok=100 and_bad=0 | 保持 |
| 情绪 | 轻松 | chillout | True | chillout | True | 同「安静」 | 保持 |
| 情绪 | 舒缓 | chillout | True | chillout | True | 同「安静」 | 保持 |
| 情绪 | 专注 | instrumental | False | instrumental | True | round4g tags=instrumental ns=[0,0,50] 可播 8 / and_ok=50 and_bad=0 | 校准转 verified |
| 情绪 | 助眠 | ambient | False | ambient | True | round4g tags=ambient ns=[50,0,0] 可播 6 / and_ok=50 and_bad=0 | 校准转 verified |
| 情绪 | 派对 | dance | False | dance | True | round4g tags=dance ns=[50,50,50] 可播 18 / and_ok=150 and_bad=0 | 校准转 verified |
| 情绪 | 伤感 | sad | False | sad | True | round4g tags=sad ns=[0,50,50] 可播 14 / and_ok=100 and_bad=0 | 校准转 verified |
| 情绪 | 浪漫 | romantic | False | romantic | True | round4g tags=romantic ns=[50,50,0] 可播 4 / and_ok=96 and_bad=4（少量上游回退，如实记录） | 校准转 verified |
| 情绪 | 愤怒 | aggressive | True(approximate) | aggressive | True(approximate) | round4h tags=aggressive ns=[50,0,50] 可播 7 / and_ok=100 and_bad=0；对照 angry 实测 0 条 | 保持近似映射 |
| 情绪 | chill（英文） | chill | True | chillout | True | round4h tags=chill ns=[0,50,0] and_ok=0 and_bad=50（整页没有一条带 chill）=> chill 不可用 | 英文 chill 说法改走 chillout |
| 兜底 | 未指定曲风/情绪 | pop + easy listening | True | pop | True | 带空格的 easy listening 不是合法标签：round4b/4c/4d 累计 10 次请求全空（limit=20 与 limit=50 都是 0） | 去掉非法标签（旧兜底必然查空） |

## 词表扩展（自然说法覆盖）

- GENRE_TAGS/MOOD_TAGS 每条新增 aliases：自然说法 -> 规范键（最长优先匹配），规范键没命中时才兜底；别名同样要过点播判句（「我在看学习资料」不会被劫持）。
- 覆盖示例：睡前/催眠/哄睡 -> 助眠；纯音乐/轻音乐/器乐/无人声 -> 专注；放松/解压 -> 轻松；难过/失恋/想哭 -> 伤感；甜蜜/情人节 -> 浪漫；蹦迪/嗨起来 -> 派对；中国风/古风/古筝/民乐 -> 国风；说唱/rap -> 嘻哈；童谣 -> 儿歌；电音 -> 电子；布鲁斯 -> 蓝调。
- CANDIDATE_MOOD_WORDS/CANDIDATE_GENRE_WORDS 同步扩到「出现类别词但词表没有」的范围；未覆盖类别（古典/金属/二胡）保持如实短句拒绝，不硬凑。

## 空页补偿（提命中率，不动任何时限）

- 新 env AITOY_MUSIC_EMPTY_RETRY（默认 2、硬上限 3，0 = 关闭）；只在「已发出的成功响应全是空页」时授予，且总请求数受 HARD_MAX_PROBE(=5) 与 probe_total_budget()(=18s) 夹住，补偿 offset 只在当前采样上界内取且不重复。
- 台账新增 kinds / empty_retry_allow / empty_retry_granted / empty_retry_offsets，线上可直接量空页率。

## 本轮明确不做（附理由）

- 跨维度回退阶梯（genre+mood 查空 -> 退成 genre-only -> mood-only）：用户说「安静的国风」时放到不安静的曲子属于对意图的静默降级，而且加载语已经念出 mood/曲风；稀有组合如实 no_result 更诚实。本轮只做同维度标签替换（本表）与空页补偿。
- 调整 30s 播放上限 / 完整播放：属大项 5，需求变更要单独成文，本轮一个字节没动。

## 与生产/候选的关系

- 本表描述的是候选 code/aitoy_music_route.B2-CALIB.py（未部署）。
- 生产底子（本批开始前）已是 R12-FINAL 96ddf454…；回滚底本 = prev/B2-PREV-B1COPY.py（逐字节等于 B1 文案候选）。
