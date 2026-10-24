# 第二轮修复记录 —— 回合语义 v3 与返回值语义（2026-10-14）

- 对象包：`C:\AITOY\_tmp\takeover-20261013\city-weather-candidate\`
- 触发：Codex 短审必修 7 条，目标是把「**回合失效后 route 返回 False ⇒ 调用方不 return ⇒ 主链拿旧问题再答一遍**」彻底闭环。
- 约束遵守：只改本包；未 SSH、未部署、未改服务器/数据库/环境变量；未调用真实天气 API（零网络 / 零 LLM / 零 TTS）；
  只用 Python 标准库；所有文本 LF（CR=0，逐个核过）。

## 0. 改动清单（字节 / 行 / sha256）

| 文件 | 改前 | 改后 | sha256（改后） |
| --- | --- | --- | --- |
| `patches/aitoy_city_weather.py` | 37436 B / 803 行 | **46723 B / 940 行** | `13fae9c1197d8544de4243fa7f7c6f0201a28c00b6855cba5ba4eb6bbef9eb28` |
| `patches/aitoy_city_weather.PREV`（新增，逐字节 = 改前原文） | — | 37436 B / 803 行 | `0c32a6a4bb97179dee0b76261ebcb9776376d6f4d3bbb4fafcb993e282028ecc`（== 短审给出的旧 sha，自证通过） |
| `selftest_city_weather.py` | 40069 B / 1065 行（87/87、163 断言） | **44218 B / 1136 行（89/89、177 断言）** | `2290d803db7156d1e4ce0c2ac6d1116143091a9874475ae0e260d5c240368b69` |
| `integration_starttochat_city_weather.py`（新增） | — | **766 行 / 34593 B（16/16、205 断言，v3.1 重跑）** | `897634492701890bea5bcbf7e3bb1f67c220ba2a3226909193bdb6ba021f3c40` |
| `round2.diff`（新增，PREV → 现文件） | — | 20855 B / 343 行（8 个 hunk，+202/−65） | `e42055dbff0bfc8a54edb6d3577f152a3c07bbf2bfadeb3f7f7240fd51c2af30` |
| `README.md` | 18673 B / 235 行 | 32067 B / 386 行 | `533bcd911659e2241fc571a04cfde04f583f27cee5f12e9ed39e8d80a0cdc780` |
| `FIXES_20261014.md` | 32120 B | 32805 B / 576 行（只加顶部横幅） | `04a0b0e20d58c9d89487cbaad1c02ed418bab29206cfe4cec2a2b99d37f31de6` |
| `evidence/integration-turn-20261014.txt` 等 3 个证据 | — | 原样输出 | 见 `SHA256SUMS.txt` |

设计姿态：**不改叙事、不改历史**——`FIXES_20261014.md`（第一轮记录）只在开头加一段「修 1 已被 v3 取代」横幅，
原正文一字未动；`README.md` 第 11.1 节同样只加取代说明，新增第 12 节完整描述现行语义。

## 1. 必修项 1：回合快照必须在**长 await 之前**拍

**问题**：旧版记的是「模块级单槽 `_TT` 的世代 + `sentence_id`」。`_TT` 是本模块**自己的**计数器，
主链 `startToChat` 从不碰它，它只在天气命中时自增 ⇒ 用户在取数的 1~8 秒里插话 / 叫停 / 换话题，
旧版**看不见**；而 `sentence_id` 只在真正开新回复时才轮换，接不住"还在查询时用户又说话"。

**旧代码**（`patches/aitoy_city_weather.PREV:716-727`）：

```python
def _turn_begin(conn):
    global _TT
    if _TT is None or _TT[0] is not conn:
        _TT = (conn, 1)
    else:
        _TT = (conn, _TT[1] + 1)
    return (_TT[1], getattr(conn, "sentence_id", None))
```

**新代码**（`patches/aitoy_city_weather.py:778-791`）：

```python
def _turn_begin(conn):
    gen, gen_present = _gen_of(conn)
    return {"gen": gen, "gen_present": gen_present,
            "sentence_id": getattr(conn, "sentence_id", None),
            "abort": bool(getattr(conn, "client_abort", False)),
            "close": bool(getattr(conn, "close_after_chat", False)),
            "stop": _stop_requested(conn)}
```

调用点：`route_city_weather` `:855`（在 `:861` 的 `await fetch_weather(...)` **之前**）；
发声阶段是另一个 await 窗口，所以 `:884` 在换上新 `sentence_id` 之后**再拍一次**。

**为何这样改**：主链每次进入 `startToChat` 都会先调 `invalidate_lighting_reply(conn)`
（`patches/aitoy_lighting.py:287-289`：`conn._aitoy_lighting_generation = getattr(conn, '_aitoy_lighting_generation', 0) + 1`，
**无条件、无开关守卫**）——用户插话、换话题、叫停都算一次新输入。所以共享世代才是"外面换回合了"的可靠信号。

**验证**：selftest `h05`（monkeypatch `mod._turn_begin`，断言快照在取数回调**之前**已经拍下、`gen=7`）；
集成 `a`（新输入只让世代 +1、`sentence_id` 保持 `None`，旧请求整条丢弃）。

## 2. 必修项 2：复核函数与三类失效（superseded / aborted / closed）

**问题**：旧 `_turn_valid` 只返回 bool，且**起点 `client_abort` 为真就算失效** —— 用户被打断过一次之后，
天气就永远答不出来（上一轮的遗留标志被当成这一轮的打断）；也没有 `stop_event`。

**旧代码**（`patches/aitoy_city_weather.PREV:730-740`）：

```python
def _turn_valid(conn, turn):
    if not _TT or _TT[0] is not conn or _TT[1] != turn[0]:
        return False
    if getattr(conn, "sentence_id", None) != turn[1]:
        return False
    if getattr(conn, "client_abort", False):
        return False
    if getattr(conn, "close_after_chat", False):
        return False
    return True
```

**新代码**（`patches/aitoy_city_weather.py:794-814`）：

```python
def _turn_check(conn, turn):
    if not turn:
        return TURN_SUPERSEDED
    if bool(getattr(conn, "close_after_chat", False)) or _stop_requested(conn):
        return TURN_CLOSED
    gen, gen_present = _gen_of(conn)
    if turn.get("gen_present") and gen_present and gen != turn.get("gen"):
        return TURN_SUPERSEDED
    if getattr(conn, "sentence_id", None) != turn.get("sentence_id"):
        return TURN_SUPERSEDED
    if not turn.get("abort") and bool(getattr(conn, "client_abort", False)):
        return TURN_ABORTED
    return TURN_OK
```

判定顺序：**closed → superseded → aborted → ok**（连接已收尾时说什么都没人听，优先判 closed；
世代/sentence_id 变了说明换回合；只有"起点假、现在真"才是本回合的新打断）。

**为何这样改**：三类的处置其实一样（丢弃、不发声），分开只是为了**日志可对账**，
以及把「上一轮遗留的 abort」从失效里排除掉——它是用户上一轮的打断，不该永久毒化天气功能。

**验证**：selftest `h06`（世代 +1、`sentence_id` 故意不变 → 仍必须判失效）、`h07`（连接上没有共享世代属性
→ 退化为 `sentence_id + abort + close`，正常回合照样播报）；集成 `f1`（同世代 new abort）、`f2`（遗留 abort 可恢复）、
`g1/g2/g3`（close / stop / 请求前就已收尾）。

## 3. 必修项 3：返回值语义 —— **命中即认领（True）**，本轮最关键

**问题**（Codex 实证的旧缺陷）：旧版在回合失效时 `return False`。调用方是
`if await route_city_weather(conn, actual_text): return`，返回 `False` 时调用方**不 return** ⇒
主链继续 `handle_user_intent` → `send_stt_message` → `conn.chat`，把**旧问题**再答一遍。

**旧代码**（`patches/aitoy_city_weather.PREV:776-780、:791-792、:799-803`）：

```python
        if not _turn_valid(conn, turn):
            ...
            return False                     # ← 缺陷：失效把这条输入还给了主链
        ...
        sent = await _send_answer(conn, text, answer, sentence_id, state)
        if not sent:
            return False
        ...
    except Exception as exc:
        ...
        return bool(state["sent"])
```

**新代码**（`patches/aitoy_city_weather.py:835、:852、:864-868、:885-889、:895-902`）：

```python
    state = {"hit": False, "stt": False, "sent": False, "discarded": None}
    ...
        req = parse_weather_request(conn, text, language)
        if req is None:
            return False
        # ↓↓↓ 从这一行起就是"本模块认领了这条输入"：后面无论什么结局都返回 True（v3 返回值语义）
        state["hit"] = True
        ...
        verdict = _turn_check(conn, turn)
        if verdict != TURN_OK:
            state["discarded"] = verdict
            _log_discarded(logger, verdict, turn, req, state)
            return True
        ...
        if not sent:
            if state["discarded"] is None:
                state["discarded"] = "send_failed"
            _log_discarded(logger, state["discarded"], turn, req, state)
            return True
        ...
    except Exception as exc:
        if state["discarded"] is None:
            state["discarded"] = "exception"
        ...
        return bool(state["hit"])
```

返回值总表：

| 情况 | 返回值 |
| --- | --- |
| 开关关 / 非目标 MAC / 未授权 agent / 语言不支持 / 句式未命中 | `False`（彻底交回主链） |
| **只要句式解析命中** | **一律 `True`**：正常播报 / 失败播报 / 被新回合淘汰 / abort / 连接关闭 / 发送失败 / 异常 |

**为何这样改**：`True` 的语义不是"播出去了"，而是"**这条输入归我管**"。命中即认领，主链必须停；
"播没播出去"是另一个维度，由日志的 `sent=` / `discarded=` 表达。失效回合的正确断言是
「主链停住 + 本模块零副作用」，而不是 `route(...) is False`。

**日志**（`_log_discarded` `:704-709`，前缀与既有一致）：`[aitoy weather] discarded=<verdict> (city=…) sent=False stt=<bool> gen=<世代|absent>`；
成功行 `:892-894` 结尾 `sent=True discarded=null gen=<世代>`。

**验证**：集成 `a/b/c/f1/g1/g2/g3/h/j1` 全部**正面断言**：`route` 返回 `True`（且 `route_results == [(text, True)]`）、
`handle_user_intent` / 主链 `send_stt_message` / `conn.chat` 调用数 **= 0**、本模块零副作用；
`e` 反向证明未命中确实返回 `False` 且 LLM **恰好 1 次**、交给 LLM 的是**新**问题。
**反向对照**：同一套用例跑在 `PREV` 上 → **3/14、EXIT=1**，失败项正是"失效后主链仍在回答 / 已经发声"的现场。

## 4. 必修项 4：`client_abort` 只在确认 ok 之后、真正发声之前清

**旧代码**（`patches/aitoy_city_weather.PREV:784-787`）：`_turn_valid` 通过后**无条件** `conn.client_abort = False`
（而且 await 期间从不检查 abort ⇒ 用户在网络查询期间的打断被直接吞掉）。

**新代码**（`patches/aitoy_city_weather.py:872-879`）：

```python
        # abort 只能在**确认回合有效之后、真正发声之前**清（与主链 receiveAudioHandle.py:162 同款）；
        # 等待期间一律不许清——那正是用户的打断。起点就有的旧 abort 在这里被受控清掉。
        conn.client_abort = False
        verdict = _turn_check(conn, turn)           # 清完必须再复核一次
        if verdict != TURN_OK:
            state["discarded"] = verdict
            _log_discarded(logger, verdict, turn, req, state)
            return True
```

**为何这样改**：与主链 `receiveAudioHandle.py:162` 的位置语义对齐——"确认要回答这句话"之后才清打断标志。
等待期间清掉等于替用户撤销打断；清完不复核则可能在清的那一瞬间回合已经变了。

**验证**：集成 `f1`（等待期间置 `client_abort=True` → 丢弃，且断言 `conn.client_abort is True` **没被清**）、
`f2`（起点就是遗留 `True` → 不算失效，确认 ok 后清掉并照常播报三条 TTS DTO）。

## 5. 必修项 5：不再新增本包专属的"当前回合"计数

- 删除模块级 `_TT` 与 `_turn_valid` / `_is_current`；只读**共享**属性：
  `patches/aitoy_city_weather.py:82` `GEN_ATTR = "_aitoy_lighting_generation"`。
- 属性不存在时:`_gen_of`（`:756-764`）返回 `(None, False)` → `_turn_check` 跳过世代判据，
  退化用 `sentence_id + abort + close`；日志标 `gen=absent`，**不报错**（`_gen_label` `:817-819`）。
- grep 复核：现行文件里已无 `_TT` / `_turn_valid` / `_is_current` 的任何**代码**引用（只剩历史说明文字）。

**验证**：selftest `h07`（无共享世代属性的连接照样正常播报）；集成全量用例里只有主链替身写这个属性。

## 6. 必修项 6：`_send_answer` 内也要复核（STT 也是 await 窗口）

**旧代码**（`patches/aitoy_city_weather.PREV:698-701`）—— 两处毛病：失效时**返回 True**（上层于是照样写天气上下文并宣告成功），
且 `state["sent"]` 把「STT 发出去了」当成了「整条回复发出去了」：

```python
    await send_stt_message(conn, text)
    state["sent"] = True                     # 之后即使异常也不能说"未处理"
    if not _is_current(conn, sentence_id):
        return True                          # ← 缺陷：失效也宣告成功
```

**新代码**（`patches/aitoy_city_weather.py:712-743`）：

```python
async def _send_answer(conn, text, answer, sentence_id, state, turn):
    ...
    await send_stt_message(conn, text)
    state["stt"] = True                      # STT 已经出去了：对外不能说"完全没处理"
    verdict = _turn_check(conn, turn)
    if verdict != TURN_OK:
        state["discarded"] = verdict
        return False                         # 不写 dialogue、不进 TTS 队列、不 store_tts_text
    conn.dialogue.put(Message(role="user", content=text))
    conn.dialogue.put(Message(role="assistant", content=answer))
    install_reply_limit(tts, sentence_id, new_reply=True)
    ... 三条 TTSMessageDTO（FIRST/ACTION、MIDDLE/TEXT+answer、LAST/ACTION）...
    tts.store_tts_text(sentence_id, answer)
    return True
```

上层：`sent = await _send_answer(conn, text, answer, sentence_id, state, _turn_begin(conn))`（`:884`，**重新拍快照**）；
`if not sent:` → 记 `discarded=send_failed`（若还没记过）+ `_log_discarded` + **`return True`**（`:885-889`）。
`sent` 与 `stt` 分成两个字段：`sent=True` 才代表"整条回复都发出去了"，`_set_ctx` 只在 `:890` 那条路径上调用。

**为何这样改**：`await send_stt_message` 本身就是一个 await 窗口（用户正好在这期间插话）。
已经发出去的 STT 撤不回，但**后面能不再写**：不写 dialogue、不进 TTS 队列、不 store、不写天气上下文——
既不会让旧天气被念出来，也不会污染下一轮上下文。

**验证**：集成 `h`（STT 的 await 期间世代 +1 → 恰好 1 次 STT、**0** 条 TTS DTO、`stored=={}`、
`dialogue==[]`、`_get_ctx is None`、`conn.chat` 0 次、route 仍返回 `True`）；selftest `h06` 同构。

## 7. 必修项 7：不改本包其它语义（逐项核对）

- **常量**：PREV 与新文件的 12 条常量逐行比对**完全一致**（`MAX_ANSWER_CHARS=150`、`FETCH_TIMEOUT=8.0`、
  `CACHE_TTL=900.0`、`CTX_TTL=240.0`、`TARGET_MAC=d0:cf:13:31:63:d4`、`AGENT_WHITELIST`、`DEFAULT_CITIES`、
  `ENV_SWITCH` / `ENV_AGENT` / `ENV_CITIES`、`SOURCE_NAME`、`MAX_FORECAST_DAYS`）。
- **150 字截断**（`:870` `[:MAX_ANSWER_CHARS]`）、**时间戳/日期口径与排序**、**900 s 缓存与跨午夜重算**、
  **许可/白名单/门禁**、**日志前缀 `[aitoy weather]`**：均未触碰。
- **`round2.diff` 只有 8 个 hunk / 343 行（+202/−65）**，全部落在 `_is_current/_send_answer/回合块/route_city_weather` 这几个
  回合语义相关的范围里；其余（解析、取数、缓存、格式化、城市匹配）零改动。
- 未动：灯控、三工具、录音、固件、服务器、其它候选包（`news-candidate` / `music-candidate`）。

## 8. 验证方式（全部离线；零网络 / 零 LLM / 零 TTS / 零真实 API）

1. 旧测试（必须继续全绿）：
   `python -B selftest_city_weather.py` → `cases=89 pass=89 fail=0 asserts=177`，**EXIT=0**
   （旧基线 87/87/163 的 87 条全部继续通过；H 组 g05/h01/h02/h03 断言按新契约翻转、h05 重写、新增 h06/h07）。
2. 新集成测试：
   `python -B integration_starttochat_city_weather.py` → `cases=14 pass=14 fail=0 asserts=179`，**EXIT=0**；
   原样输出 `evidence/integration-turn-20261014.txt`。
   它按现役 `receiveAudioHandle.py:94-164 startToChat` 的**真实顺序**驱动：
   invalidate → abort 处理 → 灯控 → 本地路由 → 本包 route → intent → `send_stt_message` → `client_abort=False` → `conn.chat`；
   慢查询用"取数停在 `asyncio.Event` 上"模拟（真机就是 8 秒取数 await）。用例：
   a 慢查询期间新输入只 gen+1（旧请求丢弃）、b 同类并发两条（先到的淘汰、只有一条播报）、
   c 天气→新闻、d 新闻→天气、e 转普通聊天（LLM 恰好 1 次且是新问题）、f1 同世代 abort、
   f2 上一轮遗留 abort 可恢复、g1 `close_after_chat`、g2 `stop_event`、g3 请求前就已收尾、
   h STT 的 await 期间换回合、i 有效请求正常播报（3 条 DTO + `store_tts_text` + dialogue + ctx + 成功日志）、
   j1 失效回合不写天气上下文、j2 新闻回合零痕迹。
3. **反向对照**（证明这套用例真的能抓住旧缺陷）：
   `AITOY_WEATHER_MOD=<包>/patches/aitoy_city_weather.PREV python -B integration_starttochat_city_weather.py`
   → `cases=14 pass=3 fail=11 asserts=78`，**EXIT=1**；原样输出 `evidence/integration-turn-20261014-pre-fix-control.txt`。

## 9. 未覆盖 / 待真机（诚实清单）

1. **真机一次日志核对未做**（本包不部署、不 SSH，不能声称已验）：需要在容器日志里看到
   `discarded=superseded|aborted|closed`、`sent=True|False`、`gen=<数字|absent>` 这几类行才算线上闭环。
2. `stop_event` 只在连接上确实存在该属性且 `is_set()` 可调用时才参与判定；不存在按"没有该信号"处理。
3. 已经开出新 `sentence_id` 之后、用户恰好在 `send_stt_message` 的 await 期间插话：本模块**不再往下写**，
   但已开出去的 `sentence_id` 不会退回（与 v2 相同，没有改主链语义）；下一轮主链自己会换掉它。
4. 集成测试复刻的是现役 `receiveAudioHandle.py:94-164` 的语义与顺序；线上文件若与本地副本不同，
   插入位置仍以 `README.md` 第 8 节第 4 步为准（在 `_aitoy_local_route` 之后、`handle_user_intent` 之前）。
5. 失效回合"不写天气上下文"只在离线断言（集成 `j1` / selftest `h01-h03`）；真机需看下一句纠错追问是否按预期生效。

## 10. v3.1 追加（2026-10-14；Codex 必修② + 用户 abort 边界）

- 诉求：起点 `client_abort` 已是 `True` 时，布尔比较分不出「等待期间又被插话」，
  且现役核心 `core/handle/abortHandle.py:12-19` 无递增打断计数 ⇒ 采用「命中后、任何 await 之前起点归一化」。
- 新增 `_normalize_stale_abort(conn, turn)`（`patches/aitoy_city_weather.py:828`，清零在 `:838`）：
  把上一轮遗留的 `conn.client_abort` 置回 `False`，并把快照里的 `turn["abort"]` 归一化为 `False`。
- 调用点 `:884-887`：紧跟 `turn = _turn_begin(conn)`，**在** `await fetch_weather(...)` `:893` **之前**。
- 删除 v3.0 的「确认 ok → 清 abort」；`:904-905` 留注释说明为何不再清（清了就吞掉新打断）。
- 发声窗口改为 `send_turn = _turn_begin(conn)`（`:917`）；`send_turn["abort"]` 为真即
  `discarded=TURN_ABORTED` + `_log_discarded` + `return True`（`:918-921`）。
- 集成测试：`f2` 改写为「命中后、任何 await 之前已归一化」；新增 `f3`（起点遗留 True → 抓取途中再次 abort）、
  `f4`（起点遗留 True → STT await 期间再次 abort）；**16/16、205 断言、EXIT=0**。
- 反向对照：`AITOY_WEATHER_MOD=<包>/patches/aitoy_city_weather.PREV` → `pass=3 fail=13`、`EXIT=1`。
- 行号：本文 §1–§9 引用的模块行号为 **v3.0**；v3.1 后按符号名检索（`_turn_begin` `:787`、
  `_turn_check` `:804`、`_normalize_stale_abort` `:828`、`route_city_weather` `:851`、
  `state["hit"]` `:881`、发声窗口 `:917`）。
