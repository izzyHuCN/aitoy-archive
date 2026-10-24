# 修复③：雨问的单日口径与裸雨问可达（2026-10-14）

候选包：`C:/AITOY/_tmp/takeover-20261013/city-weather-candidate`（**未部署**，等短审）

| 项 | 值 |
|---|---|
| 修前（= 线上部署版） | `patches/aitoy_city_weather.py.PREV-R4` = `13fae9c1197d8544de4243fa7f7c6f0201a28c00b6855cba5ba4eb6bbef9eb28`（46723 B / 941 行） |
| 修后（本包现行） | `patches/aitoy_city_weather.py` = `d29a05b5e6ff650bc67eacfea000604f7b63e69e6126a07f60cebf8a5777c535`（48694 B / 965 行） |
| 真实 diff | `round3.diff` = `25fbfd0ad57cacf1502dbb6cbf7ff68b253237b4263bd6861f0fba5ea09a76fd`（10890 B，7 hunk，+40/−16，apply-back 逐字节相同） |

对照用户 m00840 §2 的要求逐条落地：明确日期 / 明确多日窗口优先，只有没指定日期的泛问下雨才默认 3 天；
rain 播报分支也按已选单日回答（不只改 parse）；补今日/明日/后日雨问、明确 3 日雨问、无日期雨问测试；
先交小 diff 与输出短审，不部署、不与音乐捆绑。

---

## 1. 现场证据（只读采集，未重建服务）

板侧串口日志 `C:/AITOY/_tmp/takeover-20261013/zh-weather-news-first-live.log`：24138820ms STT「广州明天会下雨吗？」
→ 24139210ms 收到的是三天窗口回答。容器 `[aitoy weather]` 行（m00721–m00790 只读采集）：

```text
city=广州 period=days days=3 rain=True cached=True ok=True
answer=广州市未来三天（10月14日–10月16日）晴、多云、多云，没有雨（来源：和风天气）  sent=True discarded=null gen=3
```

同族另一次（gen=8）：`city=local period=current ok=False reason=unsupported_city`
answer=`我现在只查得到广州、江门、北京、上海这几个城市的天气。` ← 来自「那你知道那里的天气怎么样吗？」。

修复前本地同源复算（`_r3_probe_parse.py` 加载 `.PREV-R4`，18 句）：

| 句子 | 修前 | 修后 |
|---|---|---|
| 广州明天会下雨吗？ | period=days days=3 | period=tomorrow days=None |
| 广州明日会下雨吗 | unknown=广州明日 → 城市表 | city=广州 period=tomorrow |
| 广州后日会下雨吗 | unknown=广州后日 → 城市表 | city=广州 period=day2 |
| 今日会下雨吗 | unknown=今日 → 城市表 | period=today |
| 明天会下雨吗 | period=days days=3 | period=tomorrow |
| 会下雨吗 | unknown=会下雨吗 → 城市表 | period=days days=3（本地三天） |
| 会不会下雨 / 下不下雨 | unknown=会不 / 下不 → 城市表 | period=days days=3 |
| 下雨吗 / 外面下雨了吗 / 下雪吗 | None（整句不接，落 LLM） | period=days days=3 |
| 下雨天听什么歌 / 如果下雨我就不去了 | None | None（不抢，未扩大匹配） |
| 深圳明天会下雨吗 | unknown=深圳 | unknown=深圳（白名单外地名语义不变） |
| 广州塔天气怎么样 | unknown=广州塔 | unknown=广州塔 |
| 几度 | unknown=几度 | unknown=几度（本次未动） |

## 2. 根因（定位到行；行号为修前 `.PREV-R4`）

1. **雨词抢在日期之前**：`_period()` 的 `if _RAIN_RE.search(text): return "days", 3, True`（`.PREV-R4` :316-317）
   排在 后天/明天/今天 判断（:318-322）**之前** ⇒ 只要句子里有「会不会下雨」就当泛问，回三天窗口。
2. **时间别名不全**：别名表只有 今天/明天/后天 —— `_PERIOD_FRAG`（:180-182）、`_CITY_BOUNDARY_RE`（:203-207）、
   `_UNSUPPORTED_LEAD_RE`（:208-211）、`_STOP_TOKENS`（:175-176）、parse 步骤 3 的本地前缀白名单（:386）。
   缺 今日/明日/后日 ⇒ 「广州明日会下雨吗」被 `_find_city` 当成未知地名「广州明日」（与「广州昨天」同族）。
3. **单日分支不认 rain**：`format_weather_answer()` 的单日分支（:668-683）遇到 rain 请求就回退三天窗口，
   从不针对被问的那一天说「明天有雨 / 明天没有雨」。
4. **裸雨问没有可达路径**：`_find_unknown_place()`（:285-290）把整句裸雨问当地名（「会下雨吗」「会不」「下不」）
   ⇒ 回城市表；而「下雨吗」「外面下雨了吗」又过不了步骤 3 的本地前缀白名单 ⇒ 整句不接。用户 m00840 §2 要求的
   「没指定日期的泛问下雨才默认 3 天」在修前**根本没有触达路径**。

## 3. 改动（4 组，现行行号）

### ③-a 单日优先（`_period()` :322-344）

```python
    if "后天" in text or "后日" in text:
        return "day2", None, False                   # 明确单日（修复③：先于下雨默认）
    if "明天" in text or "明日" in text:
        return "tomorrow", None, False
    if "今天" in text or "今日" in text:
        return "today", None, False
    if _RAIN_RE.search(text):
        return "days", 3, True                       # 没指定日期/窗口的泛问下雨，才默认三天
    return "current", None, False
```

几天 / N 天窗口仍排在最前（`几天` :329-330、`(?:[一两二三四五六七]|\d{1,2})天` :331-335），语义未动。

### ③-b 别名补齐（同一批，缺一处即回退城市表）

`_STOP_TOKENS` :182 加 今日/明日/后日；`_PERIOD_FRAG` :187 加 明日|后日；
`_CITY_BOUNDARY_RE` :210 加 明日|后日；`_UNSUPPORTED_LEAD_RE` :215 前瞻加 今日|明日|后日；
parse 步骤 3 守卫 :406 的本地前缀白名单加 今日|明日|后日。

### ③-c 单日雨答口径（`format_weather_answer()` :703-707）

```python
        no_rain = "，没有雨" if (req.get("rain") and not _is_rainy(day)) else ""
        return "%s%s（%s）%s%s，气温 %d~%d℃（来源：%s）" % (
            city, word, _md(day["date"]), day["weather"], no_rain, day["low"], day["high"], SOURCE_NAME)
```

有雨由天气词直接回答（小雨/中雨/阵雨/雷阵雨），没雨明说「没有雨」；**不再回退三天窗口**。

### ③-d 裸雨问可达（新增整句锚定 + 地名守卫）

```python
_BARE_RAIN_RE = re.compile(                          # :175-181，紧接 _LOCAL_WORDS 之后
    r"^(?:外面|外边|外边儿|街上|阳台|这儿|这里|这|那)?"
    r"(?:会不会|下不下|下没下|会|要|有|可能)?"
    r"(?:下雨|下雪|雨|雪)(?:了吗|了么|没有|了|过|吗|呢|呀|么|嘛)?$"
)
```

- parse 步骤 3 守卫放行：`:404-408` 的 `if not re.match(...) and not _BARE_RAIN_RE.match(body): return None`；
- `_find_unknown_place()` 两处排除：`:299-300`（整段就是裸雨问 ⇒ 不是地名）、
  `:304-305`（token 判定加 `not _WEATHER_RE.search(token)`）。

**这一组可整块、独立回退**（回退 `_BARE_RAIN_RE` 块 + :406-408 的放行 + :299-305 两处排除），
回退后这类句子落回 LLM / 城市表，③-a/b/c 仍独立成立。

### 未动（刻意保持）

`_RAIN_RE` :164、`_WEATHER_RE` :163、`_QUERY_HINT_RE`、`_REFUSE_RE` :170-173（否定/引述/假设）、
`_LOCAL_WORDS` :174、`fetch_weather()`（period 无关、按城市缓存）、`_is_rainy()` :621、
`MAX_ANSWER_CHARS=150`、开关与 fail-closed 白名单、回合语义 v3/v3.1（命中即 True、失效回合零副作用）。
仍是「有限前缀 + 整体 fullmatch」，没有为了多接几个说法而放宽判别。

## 4. 测试（全部离线：零网络 / 零 LLM / 零 TTS）

```powershell
python selftest_city_weather.py                     # 改前 89/177 → 现在 105 例 / 208 断言
python integration_starttochat_city_weather.py      # 改前 16/205 → 现在 18 例 / 224 断言
$env:AITOY_WEATHER_MOD='patches/aitoy_city_weather.py.PREV-R4'   # 反向对照（必须失败）
python integration_starttochat_city_weather.py
```

| 运行 | 结果 |
|---|---|
| `selftest_city_weather.py` | `cases=105 pass=105 fail=0 asserts=208` EXIT=0 |
| `integration_starttochat_city_weather.py` | `cases=18 pass=18 fail=0 asserts=224` EXIT=0 |
| 反向对照（同一集成 + `.PREV-R4`） | `cases=18 pass=16 fail=2 asserts=210` EXIT=1 |

反向对照失败的正是两条新用例，证明它们真的在测这次修复：

```text
FAIL  k_board_rain_sentence_single_day -> AssertionError: 必须是明天的单日回答: '广州市未来三天（10月14日–10月16日）晴、多云、多云，没有雨（来源：和风天气）'
FAIL  l_local_bare_rain_three_days -> AssertionError: 取数 1 没有在限定步数内进入
```

（其余 16 条是回合语义 v3/v3.1 用例，与本次修复无关，故两侧都通过。）

新增用例：

- **单元 r01–r16**（`selftest_city_weather.py`，F2 组，插在 f15 之后）：r01 广州明天会下雨吗？→tomorrow+rain+days=None；
  r02 今天；r03 后天；r04 明日别名；r05 后日别名；r06 广州最近三天会下雨吗→days3；r07 无日期裸雨问家族 7 句
  （city None、unsupported 假、days=3、rain、defaulted）；r08 无城市 明天/明日/后日/今日 雨问不得判未知地名；
  r09 广州明天天气怎么样（普通单日）不变；r10 单日**无雨**格式含「没有雨」且无「未来」、≤150 字；
  r11 单日**有雨**（江门市明天 阵雨）不含「没有雨」；r12 今天无雨格式；r13 后天有雨（中雨）；
  r14 普通单日不出现「没有雨」；r15 整句锚定不抢活（下雨天听什么歌 / 如果下雨我就不去了 / 下雨 / 播放新闻）；
  r16 真地名不受影响（深圳明天会下雨吗→unknown=深圳、广州塔天气怎么样→unknown=广州塔、阳江今天天气怎么样→unknown=阳江）。
- **集成 k**（`integration_starttochat_city_weather.py`，插在 j2 之后）：板侧真句「广州明天会下雨吗？」
  按现役 startToChat 顺序驱动 —— 停在天气路由、STT 先发原话、`FETCH` 只 1 次且 `location=广州`、三条 TTS DTO、
  answer 含「明天（10月15日）多云，没有雨」且不含「未来」、ctx `period=tomorrow`+`rain`、日志 `sent=True discarded=null`。
- **集成 l**：「会下雨吗」→ `location=None`（交给现役 get_weather 按设备 IP 定位）、answer 含「未来三天」「没有雨」
  且不含「只查得到」。

## 5. diff 与交付件

```text
round3.diff   10890 B  165 行  7 hunk  +40 / −16
sha256        25fbfd0ad57cacf1502dbb6cbf7ff68b253237b4263bd6861f0fba5ea09a76fd
左  a/patches/aitoy_city_weather.py == patches/aitoy_city_weather.py.PREV-R4  13fae9c1…（46723 B / 941 行）
右  b/patches/aitoy_city_weather.py == 现行                                    d29a05b5…（48694 B / 965 行）
apply_back_identical=True   rebuilt_sha == 右（逐字节）
```

生成器 `_mk_round3_diff.py`（6542 B / 131 行，sha `33e34bf115cf59c3658eac0ba2da0d598837a392ee2a902aeb17d300f09f649f`）：
difflib unified（n=3，LF-only 断言）+ 自带 hunk applier 反向套用验证（与新闻包同一套模板）。

本包新增/更新的交付件：

| 文件 | 说明 |
|---|---|
| `round3.diff` | 真实 diff（可逐字节反向套用） |
| `_mk_round3_diff.py` | diff 生成 + apply-back 验证 |
| `ROUND3_FIXES_20261014.md` | 本文件 |
| `README.md` §13 | 行为变更与验收口径 |
| `evidence/selftest-output-round3-20261014.txt` | 105 例输出 |
| `evidence/integration-round3-20261014.txt` | 18 例输出 |
| `evidence/integration-round3-reverse-20261014.txt` | 反向对照（2 FAIL） |
| `evidence/parse-before-after-round3-20261014.txt` | 同 18 句 parse 前后对照 |
| `patches/aitoy_city_weather.py.PREV-R4` | 修前真实字节（= 线上部署版），每个保留版本各一份 |

## 6. 交审与回退

- 本次**不部署**：等用户看过 `round3.diff` 与上面三份输出后单独放行；天气不与音乐包捆绑。
- 部署流程沿用既有规范：硬空闲门 `ss -tnH state established '( sport = :8000 )' | wc -l` = 0 →
  唯一备份 `/opt/xiaozhi/backup/weather-rain-<ts>/`（含 `.before` + 重建前 voice 日志 + SHA256SUMS）→
  落 `/opt/xiaozhi/patches/aitoy_city_weather.py`（644 root）→ `docker compose config -q` →
  `up -d --force-recreate --no-deps xiaozhi-esp32-server` → 容器内真模块 parse 探针（用板侧真句）→ 健康/SHA/参数无漂移核对。
- 回退：`③-d` 可整块回退（见 §3）；整包回退 = 用备份里的 `.before`（`13fae9c1…`）覆盖 `patches/aitoy_city_weather.py` 后重建 voice。

## 7. 已知未覆盖（诚实清单）

1. 未部署、未真机出声：需要用户放行后按 §6 走一遍，真机复测「广州明天会下雨吗？」一次即可。
2. 只覆盖中文；英/西语接口留位（`parse_weather_request` :368 直接 None）。
3. 「几度」仍是未知地名、回城市表 —— 本次刻意不动（避免扩大匹配面），如要修另开一版。
4. 单日回答不查未来窗口：问明天就答明天（有雨写在天气词里、没雨明说），这是口径而非缺陷。
5. 裸雨问默认 3 天是**本轮口径**：「会下雨吗」无城市时交现役 `get_weather` 按设备 IP 定位（出口 IP → 江门），
   与「城市上下文」无关；同一会话里先说广州再问「会下雨吗」是否该沿用广州，本轮不动（需另设上下文语义）。
6. 未做流量/成本评估：取数次数不变（每回合 ≤1 次 HTTP）、缓存仍按城市分键，新增的只是本地字符串判定。
