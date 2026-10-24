# 短审捆绑（音乐包 v3，独立审；与天气/新闻两包**分开审、分开部署**）

生成：Lead，2026-10-15。本文件只覆盖音乐候选包 `music-candidate`（任务单第 ④ 项：在线随机点播 + 第三轮「安静类」校准）。
天气包与新闻包的短审见 `REVIEW_BUNDLE_V31_20261015.md`（**不要把两件事混在一次部署里**）。

## 0. 一句话

把「固定播返回页第一首」改成「每次点播都真去在线查一次 + 在过滤后的候选里用可注入种子的随机数选一首」，
默认关（`AITOY_MUSIC` 不设 = 关）、≤30 秒硬上限、许可与台账口径不变、离线自测零网络；
**本轮未部署、未联网播放、未真机出声** —— 本捆绑要审的是**代码与证据**，不是「已经能放歌」。

审的范围：`patches/aitoy_music_route.py`（候选模块）、`selftest_music.py`（离线自测）、`music_route_v3.diff`（相对合成基线）、
`SHA256SUMS.txt`（27 条）、`README_MUSIC.md` / `RANDOM_SELECTION_DESIGN.md` / `DESIGN_MUSIC.md`、`evidence/`（真 key 只读证据 + 离线证据 + 自测输出归档）、`fixtures/`。

**不在本次范围**：任何部署动作；真实播放听感；`63:d4`（设备）30 秒试听 —— 那些要单独批准，见 §8。

## 1. 最终指纹（路径 → sha256 · 字节 · 行数）

包根：`C:\AITOY\_tmp\takeover-20261013\music-candidate\`。行数口径 = 按 `\n` 切分去掉末尾空串（`wc -l` 可能差 1）。

| 文件 | sha256（全 64 位） | 字节 | 行 |
|---|---|---|---|
| `patches/aitoy_music_route.py` | `b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6` | 71704 | 1603 |
| `patches/aitoy_music_route.py.PREV`（合成基线，见 §2.3） | `ee8db2c6f80e8bb404498a38104c549cb11f13c334492eeec0624d2adbdbafb5` | 62919 | 1435 |
| `music_route_v3.diff` | `357f70934c88dc3c9c881e8db25c802f6fa8d25c5fc2a4067905d064b7430b42` | 27856 | 491 |
| `selftest_music.py` | `73035d5a89cbdc3f55cf0b36033119dc308e56638e66b9ab3d0d8081882093d1` | 84022 | 1773 |
| `README_MUSIC.md` | `1fb2e05fd058cf770775908eff8695a19ad290f4139ab792f0df7d1bdb54dd64` | 30046 | 283 |
| `RANDOM_SELECTION_DESIGN.md` | `f1dd25e2c22f8a515de42ab51f2d673802ceccbfdae1b28e9ae9808cc2ce7b07` | 17095 | 224 |
| `DESIGN_MUSIC.md` | `b0ba3b35d9b6e5e03aeeedfa358161a716757e257b5fcc9696f188dfad674882` | 33775 | 269 |
| `evidence/selftest-run-round3-20261014.txt`（Lead 终检 263/263 原始输出归档） | `30301b5630bde087ea716d904c62e7b4cd478bf245a786aca4e2be896e56cb12` | 10272 | 317 |
| `evidence/random-selection-offline-evidence-20261014.txt`（离线用例逐项证据） | `c6447e6e1749deda57e49fac0a43f5707afd13e6caeb2b607666aa46c3b7d0b6` | 23949 | 318 |
| `evidence/jamendo-calibration-round3-20261014.txt` / `.json`（第三轮真 key 只读） | `06ea541998593fe6ccef05eb0be410aa18979f34d7c3f3a670c1b6760dc6e3d0` / `68d749e763e4b198915e0944501ccff53dddadaadf3bc2d4ec6864ba1dc9ca02` | 3745 / 9812 | — |
| `evidence/sample-ledger-selftest.jsonl`（一次自测的样例台账） | `701f6856dc256572289b289aee401e6deb37f485c17c6a6694df5fcf19ac9b05` | 2128 | 4 |
| `SHA256SUMS.txt` | `5dfec806809da7b70feadc497050c99ddfcf804584677eb2c7219b338a43aa44` | 2579 | 27 |

**清单口径**（`README_MUSIC.md` §1 第 34 行）：包内全部交付文件 + 三个可复现脚本 + 两份原始自测输出；**排除** `data/aitoy_music_ledger.jsonl`（运行期台账，交付保持 0 字节）、`SHA256SUMS.txt` 自身、`__pycache__/`、`_selftest_tmp/`。
Lead 逐行复核：**27 条、0 mismatch、磁盘上无「未列入」文件**。

```
b0ba3b35d9b6e5e03aeeedfa358161a716757e257b5fcc9696f188dfad674882  DESIGN_MUSIC.md
f1dd25e2c22f8a515de42ab51f2d673802ceccbfdae1b28e9ae9808cc2ce7b07  RANDOM_SELECTION_DESIGN.md
1fb2e05fd058cf770775908eff8695a19ad290f4139ab792f0df7d1bdb54dd64  README_MUSIC.md
6c4e1e05dc5d497179c67ba01c700099b3b5549c37109bb99d344665271805c3  _mk_diff.py
0916986aa023cdcec50571b0c55dff781ece9aa2a0fef0894976a4c84d8a2a23  _mk_prev2.py
1cc5028a7a73b439819a48061f7c1f1a7ba4f7d20b363db9ebf208b3e87112c8  _run_plain.txt
b1dd4d20f0d9560c78e890e1b4f01c5128d1b530117060bd8c3f68bf808c56cb  _run_values.txt
80d36515cfd77bba79e76c4087b42c1050d728da6b82ed05525225e07838f1e6  _smoke_prev.py
0f92a191e7b066c58b7504063fdc7e838bb08a592f6aa573ea98a91790edc842  evidence/jamendo-api-verify-20261014.txt
4657c860a7f198afda21afde3c75223222a493b78b9ea308ffefc0372e5c9b82  evidence/jamendo-calibration-round2-20261014.txt
68d749e763e4b198915e0944501ccff53dddadaadf3bc2d4ec6864ba1dc9ca02  evidence/jamendo-calibration-round3-20261014.json
06ea541998593fe6ccef05eb0be410aa18979f34d7c3f3a670c1b6760dc6e3d0  evidence/jamendo-calibration-round3-20261014.txt
c6447e6e1749deda57e49fac0a43f5707afd13e6caeb2b607666aa46c3b7d0b6  evidence/random-selection-offline-evidence-20261014.txt
701f6856dc256572289b289aee401e6deb37f485c17c6a6694df5fcf19ac9b05  evidence/sample-ledger-selftest.jsonl
30301b5630bde087ea716d904c62e7b4cd478bf245a786aca4e2be896e56cb12  evidence/selftest-run-round3-20261014.txt
cab9d46fcf27ebcbf273f9ca6ef15133dd0d4da5d43888e0f4640d2dcd2e089a  fixtures/README_FIXTURES.md
bc424ccc88cf754f6d465e543ef54c4e85101403ade1230c37044eab4e81d823  fixtures/jamendo_nokey_error.json
7600d77e82421e8f991209be6a67a0a1e3c4cc0f443b453511451ba48b88aef2  fixtures/jamendo_tracks_sample.json
1d3769c0593aa7fe97572ec1d2572a60caa3df0610cb327a676e634ffecdd6ea  fixtures/make_fixtures.py
9623afc24a77f9112c0fe5fbece3f9eac2f9a67b504a1d5918149c3974dff188  fixtures/silence_24k_mono.wav
68dafd9d2360fe0f6035e61543c49af4d70f4c9130e349bbb639076c101d2cb8  fixtures/tone_48k_stereo.wav
e6d8696cf687542d64cb16447d97ef91fb298161bb746afbac64da4284eacec7  fixtures/tone_a_24k_mono.wav
c5c256676abc31ac1ad49173f1bdf59215828ff1369d4f5a7268786bd7f5ba4f  fixtures/tone_b_24k_mono.wav
357f70934c88dc3c9c881e8db25c802f6fa8d25c5fc2a4067905d064b7430b42  music_route_v3.diff
b82a327868d5ae1af399dad1ff7b69cf51307db0ad85d47ffc3d317c88b93da6  patches/aitoy_music_route.py
ee8db2c6f80e8bb404498a38104c549cb11f13c334492eeec0624d2adbdbafb5  patches/aitoy_music_route.py.PREV
73035d5a89cbdc3f55cf0b36033119dc308e56638e66b9ab3d0d8081882093d1  selftest_music.py
```

## 2. 相对基线改了什么

### 2.1 diff 统计

`difflib.unified_diff(n=3)`：**17 hunks / +254 −86**，`music_route_v3.diff` 491 行。
套用校验（手写 hunk applier，逐字节比较）：`patches/aitoy_music_route.py.PREV` + `music_route_v3.diff` → **与现行模块完全相同**（`identical = True`）。

### 2.2 行为变化（旧 → 新）

| 环节 | 旧（PREV） | 新（本模块） |
|---|---|---|
| 取页 | 只查 `offset=0`、`limit=10` | **有界 offset 探测**（每首歌 ≤ `AITOY_MUSIC_MAX_PROBE` 次 HTTP，默认 3、硬上限 5），`limit=``AITOY_MUSIC_PAGE_LIMIT`（默认 20） |
| 选曲 | `tracks[0]`（永远首页第一首） | 过滤（许可允许表 + 必须有 `audio` 流地址）**之后**用可注入种子的随机数挑一首 |
| 分类 | 只有 mood（17 项） | **曲风 genre 与 mood 分别解析**，可同时出现；查询统一 `tags=`（逗号连接 = **AND 交集**） |
| 换一首 | 复用已有候选 | 重新在线选，并避开最近 `AITOY_MUSIC_RECENT_AVOID` 首（默认 5、读台账） |
| 失败 | 静默换/空 | **如实短说明**；不静默降级、不放无关类型、不放本地备曲 |

### 2.3 诚实声明：`.PREV` 是**合成基线**，不是服务器上的真实旧字节

真实的上一版（`f1388c3f450d850fffc8f80d578af60fdff9d84238dc194ddc72e75b601f9fd9`，851 行）在本机**不可恢复**：全树 + rewind 快照 + `TEMP` 共扫 **10123 个文件**零命中（`_tmp/` 被 `.gitignore` 忽略）。
因此 `.PREV` 由 `_mk_prev2.py`（**18 条反向精确替换规则**，每条落空即 `assert` 失败）从现行模块反向剥出，文件头已写明「结构位置可比 / 字节不可鉴别 / 不能用 sha256 对齐」。
Lead 复核：把 `_mk_prev2.py` 的 PKG/PREV 两处改成临时路径后重生成 → `PREV compiles: OK`、`PREV lines: 1435`、`applied rules: 18`、**`PREV_REGENERATION_IDENTICAL = True`**（与包内 `.PREV` 逐字节相同）。
⇒ **请只把这份 diff 当作「改了什么」的说明，不要当作可 `git apply` 的历史补丁**；它对 `.PREV` 能精确套用，对服务器上的真实旧文件不保证。

## 3. 算法与边界（要审的核心口径）

### 3.1 随机抽样：真实范围（照抄口径，别被「随机点播」四个字骗）

- 每次点播都**真发 GET**：`offset_sequence()` 第 1 位在 `[0, observed_ceiling]` 内随机取，空页折半，预算内最后一次强制 `0`；每页 `fetch_page(force_fresh=True)`（**强制现取，不吃缓存页**）→ 许可过滤 → 剔除最近曲目 → `rng.choice`。
- **实际抽样范围 = `offset ∈ [0, observed_ceiling]`，不是全库均匀随机，也拿不到库总数。** 依据：Jamendo `/tracks` 没有 `order=random`；`results_count` 只是本次条数；唯一分页线索是 `headers.next`。
- `observed_ceiling` 是**进程内、按查询键**维护的近似值；重启回落保守默认（约 40）⇒ **冷启动抽样范围更窄**，这条写进了 `README_MUSIC.md` §10.2 与 `RANDOM_SELECTION_DESIGN.md`。

### 3.2 缓存与直链

音频直链（`audio` / `audiodownload`）**绝不缓存**（URL 带时效令牌 `from=`）；只缓存剥掉 `audio` 的标签/分页元数据（TTL 600–900 s，默认 600）。
由此的代价如实记：重复点播同一类别**不会**省掉 GET。

### 3.3 失败语义（不静默降级）

未知类别 ⇒ 短说明 + **后端零 HTTP**（自测有 `fetch == 0` 断言）；`tags=` 交集为空 ⇒ 如实说「组合暂时没有」，**不**降级成只按情绪或只按曲风搜；最近曲目全被避开 ⇒ 如实说明，不重复播同一首、不补本地备曲。

### 3.4 回合有效性 / 不阻塞

网络全在 `asyncio.to_thread`；每次查询/下载前记 `sentence_id` + 单调递增 `gen`，返回后在**探针返回 / 下载后 / 转码后**三处复核；失效即丢弃（不下载、不投递、不覆盖 `sentence_id`、不写台账）。`停止播放` 用 `stop_counter` 作废待播结果并清理临时文件。

### 3.5 可配置项（都有默认值）

`AITOY_MUSIC_PAGE_LIMIT=20`（夹 1–200）｜`AITOY_MUSIC_MAX_PROBE=3`（夹 1–5）｜`AITOY_MUSIC_RECENT_AVOID=5`（夹 0–20）｜`AITOY_MUSIC_CACHE_TTL=600`（夹 600–900）｜`AITOY_MUSIC_MIN_INTERVAL=5.0`｜`AITOY_MUSIC_RANDOM_SEED`（**仅测试**，部署必须留空）。
主开关 `AITOY_MUSIC` 默认关；`AITOY_MUSIC_AGENT` 白名单 + MAC 绑定，不匹配即 `return False`（fail-closed）；缺 `AITOY_JAMENDO_CLIENT_ID` **不命中且绝不退回公共/测试 id**。

## 4. 自证命令与实测结果（都可复制粘贴）

```powershell
cd C:\AITOY\_tmp\takeover-20261013\music-candidate
$env:PYTHONUTF8="1"; $env:PYTHONIOENCODING="utf-8"
python -u selftest_music.py        # 期望末行：SELFTEST PASS 263/263，exit 0
python -B _smoke_prev.py           # 期望 exit 0：PREV 无 force_fresh、NEW 有
python -B _mk_prev2.py             # 重新生成 .PREV（会覆盖同名文件！先备份）
python -B _mk_diff.py              # 重新生成 music_route_v3.diff（会覆盖）
# 逐行复核清单（与 §1 同一口径）
python -c "import hashlib,io,os;[print(h==hashlib.sha256(open(os.path.join('.',r.replace('/',os.sep)),'rb').read()).hexdigest(), r) for h,r in [l.split('  ',1) for l in io.open('SHA256SUMS.txt',encoding='utf-8') if l.strip()]]"
```

Lead 实测（本机 Python 3.12，全部 EXIT=0）：

| 项目 | 结果 |
|---|---|
| 自测 | `SELFTEST PASS 263/263`、**0 FAIL**、exit 0；原始输出归档 `evidence/selftest-run-round3-20261014.txt`；重跑确定性一致（`evidence/sample-ledger-selftest.jsonl` sha 不变） |
| 离线冒烟（PREV vs NEW，同一内存假端点） | `[PREV] sig_force_fresh=False \| probe_track=1000000 \| ledger_rows=1 \| downloads=1` ↔ `[NEW] sig_force_fresh=True \| probe_track=1000250 \| ledger_rows=2 \| downloads=1` |
| 合成基线可复现 | `PREV_REGENERATION_IDENTICAL = True`（18 条规则） |
| 编译 | 全包 `.py` `py_compile` **0 失败** |
| diff 套用 | `.PREV` + `music_route_v3.diff` → 现行模块 **逐字节相同** |
| 清单 | 27 条 **0 mismatch**；磁盘无未列出文件 |
| 运行期台账 | `data/aitoy_music_ledger.jsonl` **仍 0 字节**（本轮没有一次真实播放） |

**真 key 只读证据（三轮，凭据不落盘、URL 脱敏；每次 GET 预算都单独批准）**：
round1 3 次（鉴权对照 `code=5` vs `code=0`；4 首逐字段；Range `206 audio/mpeg`）→ round2 5 次（`tags=` = AND / `fuzzytags=` = OR 的 A/B 对照；`tags=happy` 非空并拿到 CC BY 3.0 的 1204669）→ round3 2 次（**R3-1** `fuzzytags=chill+ambient` → `REDACTED` **不采用**；**R3-2** `tags=chillout` → 2 条：26737 Breathe/Tryad（CC BY-SA 2.5）、15655 Invisible Walls/Revolution Void（CC BY-NC-ND 3.0））。
第三轮 JSON 里 `next` URL 曾**带真实 client_id `1d6a7706`**，落盘前已替换为 `***`。

**映射更新（本次唯一的功能改动面）**：`MOOD_TAGS` 的「安静 / 轻松 / 舒缓」→ `tags: ["chillout"]`、`verified: True`（依据 R3-2）；「助眠（ambient）」「chill（英文留位）」仍 `verified: False`。
**未校准 8 项**：民谣 / 国风 / 圣诞 / 专注 / 助眠 / 派对 / 伤感 / 浪漫（+ `chill` 英文留位）。「愤怒」是**近似映射**到实测非空的 `aggressive`（`angry` 实测 0 条）——**非官方分类，也没有「愤怒专区」**。

## 5. 诚实清单（不许被读成「已经能用」）

1. **未部署、未真机、未真出声**：本包与服务器零接触；所有「会不会响、30 秒是否收住、聆听态是否恢复、换一首听感」全部未被验证。
2. **没有一次真实播放**：`data/aitoy_music_ledger.jsonl` 仍是 0 字节；`fixtures/` 里的音频是脚本合成的正弦音，不是音乐资源。
3. **`.PREV` 是合成基线**（§2.3）：可复现、可套用，但**不是**服务器上的真实旧字节。
4. **抽样不是全库均匀随机**（§3.1）：只覆盖 `[0, observed_ceiling]`，冷启动更窄；「随机点播」不得被写成「全库随机」。
5. **许可口径未放宽、也未定案**：`audiodownload_allowed=true` ≠ 可再分发；NC 只作非商用原样流播证据；ND 与「转码 ≤30 s 再下发」有解释风险；BY-SA 的 share-alike 对私域临时缓冲是否构成分发**属未决解释**。`AITOY_MUSIC_LICENSE_ALLOW` 默认空 = 不过滤。
6. **本轮的收尾动作**（Lead 做，均已复核）：删除 `patches/__pycache__/`；新增自测输出归档；`_run_plain.txt` / `_run_values.txt` 统一成 UTF-8 + LF 并去掉 PowerShell 管道包装的 5 行错误记录；重建清单（27 条）。
7. **请求量比旧实现高数倍**（每首歌最多 3 次 GET）：Jamendo 侧配额/限流影响未在真机观测。

## 6. 未验收项（不得对外声称「已上线」）

真机出声｜≤30 秒收住｜聆听态恢复｜与现役 `play_music` 的优先级冲突｜容器内 ffmpeg 真身真转码（离线是 stub）｜`aitoy_reply_limit.py` 真身未参与自测（用本地复刻 stub）｜未校准的 8 个槽位与「愤怒」近似映射的真实听感｜冷启动抽样覆盖宽度｜多设备并发与进程级节流体验｜`filter_tracks` 未做域名白名单（只校验 `https://`）｜`audioformat` 的 `mp31` 已验证、`mp32` 未验证。

## 7. 希望这次短审重点回答的 5 个问题

1. §3.1 的抽样口径是否**足够诚实且够用**（`[0, observed_ceiling]` + 冷启动回落 40）？还是要先补一版更宽的覆盖策略才允许上真机？
2. §3.4 的回合有效性（`sentence_id` + `gen` 三处复核 + `stop_counter`）有没有漏掉的失效路径（例如「换一首」与「停止播放」交错、探针返回后恰逢停止）？
3. §3.2「缓存页永不作为候选」的实现是否真的**不存在绕过路径**（`force_fresh` 是否在所有播放入口都传到了）？
4. §3.3「不静默降级」的边界是否有漏洞（组合为空 vs 单类为空 vs 全被最近曲目避开，三种失败是否都不会误报成功）？
5. §2.3 的合成基线口径是否可接受，还是要求先用别的方式重建真实基线再谈 diff？

## 8. 部署与试听（**都不在本次范围**）

- 音乐模块**保持关闭**（服务器上没有 `AITOY_MUSIC`，也没有挂载，也没有 hook 两行）；任何部署都要走与天气/新闻同级的「硬空闲门 + 唯一备份 + 只重建 voice + 台账」，并且**必须单独批准**。
- 用户提到的 `63:d4` 设备 30 秒试听属**真机行为**，同样要单独批准后做；做完前不得写「已能用」。
- 与天气/新闻的关系：三包**互相独立**。天气先部署、新闻随后（见 `REVIEW_BUNDLE_V31_20261015.md`），音乐等本次短审结论。
