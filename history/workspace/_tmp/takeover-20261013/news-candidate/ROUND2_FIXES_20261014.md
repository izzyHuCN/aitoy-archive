# 修复② — 回合语义 v3：回合失效后不再回落聊天

- 包：`news-candidate`（`C:\AITOY\_tmp\takeover-20261013\news-candidate`）
- 日期：2026-10-14
- 范围：只改本包 `patches/aitoy_news.py` + 本包文档/测试/证据；**未动** `city-weather-candidate`、`music-candidate`、灯控、三工具、录音、固件、服务器
- 触发：Codex 短审必修 7 条（回合快照 / 复核四值 / 命中即 True / abort 清理时机 / 只读共享代数 / `_send_answer` 内复核 / 不动其它语义）
- 证据：`evidence/integration-turn-20261014.txt`（两份测试的原样输出 + PREV 校验 + diff 套用校验）
- 上游文档：`FIXES_20261014.md`（修复①：前缀/时效/长度护栏）、`README_NEWS.md` §10「回合语义 v3 与返回值语义」

---

## 0. 一页速览

| # | 症状（用户可见 / 审计可见） | 旧行为 | 新行为 | 验证用例 |
|---|---|---|---|---|
| 1 | 问新闻、等抓取时又说了句话 → 旧新闻请求结束，**设备又把旧问题当聊天答一遍** | 抓取后 `return False` → 调用方继续 intent / `send_stt_message` / `conn.chat` | 一律 `return True`（`_discard_turn`） | a1 a2 b c d j l m n |
| 2 | 新回合已到（`_aitoy_lighting_generation` +1）或连接已关，旧回合**照样写 dialogue + TTS 队列 + store_tts_text** | `_is_current` 里 `conn.sentence_id == sentence_id` 恒真（刚在上一行赋值过） | 每次 `await` 后复核；非 ok 就不写任何副作用 | h o3 o4 |
| 3 | 上一轮遗留 `client_abort=True` 时，本条输入要么被判「一直有效」、要么 abort 被无条件清掉 | abort 被塞进「快照相等」，起点 True 会永久判相等，随后 `:771` 无条件清 | 只认「起点 False → 复核 True」的跳变；清 abort 只在确认 ok 且发声前（清完再复核） | f1 f2 |
| 4 | 连接收尾（`close_after_chat` / `stop_event`）时仍然发声 | 旧代码**没有任何** close/stop 判据 | `_turn_check` 返回 `closed` → 整条丢弃且返回 True | g1 g2 g3 o1 o2 |
| 5 | 抓取期间 `abort` 被清（旧回合或新回合都可能） | 清 abort 与发送之间没有复核 | 清 abort 只在 `ok` 之后、发声之前，清完立刻再复核 | f2 o2 |
| 6 | 本包自造「当前回合」计数，与灯控/本地路由不一致 | 无 | 只**读** `conn._aitoy_lighting_generation`；属性不存在 → 退化判据 + `gen=absent` | k |
| 7 | 审计查不出「为什么没播」 | `stale_turn` 一个笼统计数 | `_STATS["discarded"]` 按 5 种原因分桶（`stale_turn` 口径保留） | l m n + 每条日志 |

一句话：**旧代码把「这一回合还算不算数」算错了，而且算错的后果被 `return False` 放大成「再答一遍」。修复② 把两件事一起闭合：判据换成共享代数（+sentence_id+abort+close），返回值语义改成「命中即接管」。**

---

## 1. 修必修 ③：失效回合返回 False → 主链回落聊天（最主要缺陷）

### 1.1 问题

现役调用方（`core/handle/receiveAudioHandle.py:94 startToChat`，本地副本 `local-tools-candidate/patches/receiveAudioHandle.py.CANDIDATE`）：

```python
:144    if await route_lighting_command(conn, actual_text): return
:148    if await _aitoy_local_route(conn, actual_text): return
        # ← 本模块接入点（route_news）
:152    intent_handled = await handle_user_intent(conn, actual_text)
:159    await send_stt_message(conn, actual_text)
:162    conn.client_abort = False
:164    conn.executor.submit(conn.chat, actual_text)
```

`route_news` 一旦返回 `False`，主链就把**同一条已经过期的输入**继续往下送：intent 分析、发 STT、`conn.chat` 拉起 LLM 再答一遍 —— 用户会听到「旧问题被当成新聊天回答」，而且历史里出现重复条目。Codex 短审的实证断点就在这里。

旧代码两处失效分支都是 `return False`（`_PREV`）：

```python
734        if not _turn_ok(conn, turn):
735            # 慢查询返回时这一回合已经失效：整条丢弃——不发 STT、不进 TTS、不覆盖回合
736            _STATS["stale_turn"] += 1
737            if logger is not None:
738                logger.bind(tag=TAG).info(
739                    "[aitoy news] stale turn after fetch (snapshot=%s now=%s abort=%s); discarded"
740                    % (turn, getattr(conn, "sentence_id", None), getattr(conn, "client_abort", False)))
741            return False                      # ← 致命：交回主链
...
767        if not _turn_ok(conn, turn):
768            _STATS["stale_turn"] += 1
769            return False                      # ← 同上
...
774        sent = await _send_answer(conn, text, answer, sentence_id, state)
...
782        return bool(sent)                     # ← 发送失败（tts=None / 复核失败）也 False
783    except Exception as exc:
...
785            logger.bind(tag=TAG).warning("[aitoy news] failed after_send=%s: %s: %s" % (
786                state["sent"], type(exc).__name__, exc))
787        # 已经发过 STT/历史/TTS：必须当作「已处理」，否则主链会再答一次、历史重复
788        return bool(state["sent"])            # ← 只在「已发 STT」时才 True；抓取/格式化异常 = False
```

### 1.2 新代码

`patches/aitoy_news.py`：

```python
724 def _discard_turn(conn, logger, reason, phase, turn, state):
725     """回合失效：整条丢弃 —— 不发 STT、不进 TTS、不写 dialogue、不动 sentence_id、不清 abort。
726
727     返回 **True**：现役调用方是 `if await route_news(...): return`；返回 False 会把同一条旧输入再
728     交给 intent / send_stt_message / conn.chat 用 LLM 答一遍（这正是修复前的缺陷）。
729     """
730     _note_discard(reason)
731     state["discarded"] = reason
732     if logger is not None:
733         logger.bind(tag=TAG).info(
734             "[aitoy news] turn discarded=%s phase=%s sent=False gen=%s snapshot_gen=%s sid=%s snapshot_sid=%s abort=%s snapshot_abort=%s close=%s"
735             % (reason, phase, _gen_label(_gen_of(conn)), _gen_label(turn["gen"]),
736                getattr(conn, "sentence_id", None), turn["sentence_id"],
737                bool(getattr(conn, "client_abort", False)), turn["abort"],
738                bool(getattr(conn, "close_after_chat", False))))
739     return True
```

```python
805 async def route_news(conn, text, now=None, fetch=None):
806     """命中即接管：**只要 parse 出命中，无论后续结局一律返回 True**。
...
813     state = {"sent": False, "discarded": None}
815     parsed = False                            # parse 出命中后置 True：从此一律返回 True
816     try:
817         if not enabled():                     return False
819         if (_mac(conn) or "") != TARGET_MAC:  return False
821         allowed, agent, agent_source = _agent_allowed(conn)
822         if not allowed:                       return False
826         language = _language(conn)
827         req = parse_request(text, language)
828         if req is None:                       return False
830         if language != "zh":                  return False
834         parsed = True                         # ← 命中：从这里到函数返回，任何结局都是 True
...
848             feed_text, status = await load_feed(now=now_epoch, fetch=fetch)
849             verdict = _turn_check(conn, turn)     # await 之后复核
850             if verdict != TURN_OK:
851                 return _discard_turn(conn, logger, verdict, "after_fetch", turn, state)   # True
...
872         answer = result["answer"]
873         if not answer:
874             # 命中却没有答案（内部异常态）：仍然不回落聊天 —— 回落 = 让主链用 LLM 再答一遍
875             if logger is not None:
876                 logger.bind(tag=TAG).warning("[aitoy news] hit but empty answer; handled, no fallback")
877             return True
...
880         verdict = _turn_check(conn, turn)
881         if verdict != TURN_OK:
882             return _discard_turn(conn, logger, verdict, "before_send", turn, state)       # True
...
887         verdict = _turn_check(conn, turn)          # 清 abort 后再复核
888         if verdict != TURN_OK:
889             return _discard_turn(conn, logger, verdict, "after_abort_clear", turn, state) # True
...
894         sent = await _send_answer(conn, text, answer, sentence_id, state, send_turn)
...
904         return True                            # ← 正常播报、失败播报：都是 True
905     except Exception as exc:
906         if state["discarded"] is None:
907             state["discarded"] = "exception"
908             _note_discard("exception")
909         if logger is not None:
910             logger.bind(tag=TAG).warning("[aitoy news] failed parsed=%s sent=%s discarded=%s: %s: %s" % (
911                 parsed, state["sent"], state["discarded"], type(exc).__name__, exc))
912         # 已经 parse 出命中（或已经发过 STT/历史/TTS）：一律当作「已处理」，
913         # 否则主链会再答一次、历史重复 —— 这正是修复前「失效后仍回落聊天」的根因
914         return True if parsed else bool(state["sent"])
```

返回值语义表（与 README §10.3 一致）：

| 结局 | 返回 | 出声 | 写 dialogue/TTS | 备注 |
|---|---|---|---|---|
| 未命中 / 开关关 / 非目标 MAC / 未授权 / 语言不支持 | **False** | 无 | 无 | 唯一允许回落的情况 |
| 正常播报 | True | 有 | 有 | `sent=True` |
| 失败播报（无当天新闻 / 超时 / 网络错误 / 坏数据） | True | 有（短说明） | 有 | 仍算「本模块已处理」 |
| 命中但答案为空 | True | 无 | 无 | `hit but empty answer; handled, no fallback` |
| 被新回合淘汰 / abort / 连接关闭 | True | 无 | 无 | `discarded=superseded\|aborted\|closed` |
| 发送失败（`conn.tts is None`） | True | 无 | 无 | `discarded=send_failed` |
| 内部异常（≥ 命中后） | True | 视位置 | 视位置 | `discarded=exception` |

### 1.3 为何这样改

- 判「本模块是否接管」的语义层级应是 **「这条输入是不是我的问题」**，而不是「我这次有没有成功说完」。前者在 `parse_request` 命中时就已确定，后者取决于网络/设备/时序。把两者混在一个布尔量里，任何失败都会掉回主链。
- 主链是「回落式」设计（`if route: return`），它没有「这条输入已被处理但失败」的表达位；因此路由必须自己吞下失败。
- 汇合点收在 `parsed` 一个布尔量上：门禁阶段（开关/MAC/授权/语言/未命中）保持原样返回 False，命中之后就再没有 `return False` 的代码路径 —— 这一点**可被静态检查**（新代码 `route_news` 内 `return False` 只出现在 :818/:820/:825/:829/:833 五处门禁行）。

### 1.4 验证方式（用例 → 断言）

| 用例 | 场景 | 关键断言 |
|---|---|---|
| a1 | 慢抓取（`fetch` 挂起）期间新输入只让 gen+1、sentence_id 不变 | 旧请求 `route_news==True`；`rec.downstream()==0`（intent+STT+chat 全 0）；旧 STT/TTS/dialogue/store 全 0；`discarded["superseded"]==1` |
| a2 | 同上并发两条（后者在前者等待期间进入） | 前者丢弃、后者正常播报；两者都 True；下游调用只来自后者 |
| b | 同类并发两条（两条都是新闻问题） | 与 a2 同款 + 第一条零副作用 |
| c | 天气 → 新闻 | 天气回合正常播报；新闻回合接管；无跨回合串扰 |
| d | 新闻 → 天气 | 新闻回合的等待期间被天气回合顶掉 → 新闻丢弃且 True；天气正常 |
| e | 转普通聊天（未命中，`query=...` 之外的话） | `route_news==False`；LLM **恰好 1 次**；不抓取 |
| j | 失效回合零状态 | 新闻侧：无 dialogue/store/dto；（天气侧零副作用由 c/d 覆盖） |
| l | 失败播报（超时短句） | True + 短说明 + `timeout=1` |
| m | `conn.tts=None` | True + `discarded["send_failed"]==1` |
| n | STT 内部抛异常 | True + `discarded["exception"]==1` + 日志 `failed parsed=True … sent=False` |

**旧自测里 3 条断言的期望值按新语义改掉了**（这是语义变更的必然结果，不是「放宽测试」）：

| selftest 用例 | 旧期望 | 新期望 |
|---|---|---|
| `fault_before_send_returns_false` → 改名/改断言为「命中即 True」 | `got is False` | `got is True` + 零副作用 |
| `route_slow_fetch_stale_turn_discarded` | `got is False` | `got is True` + `stale_turn` 计数 + 零副作用 |
| `route_abort_during_fetch_discarded` | `got is False` | `got is True` + `discarded["aborted"]` + abort 未被清 |

并且按要求**禁止**用 `got is False` 当失效回合的正确断言：集成测试里失效回合统一断言「主链停止（`rec.downstream()==0`）+ 零副作用」。

---

## 2. 修必修 ①⑥：`_is_current` 恒真 → 旧回合照样写副作用

### 2.1 问题

旧 `_send_answer`（`.PREV:654-678`）：

```python
664    await send_stt_message(conn, text)
665    state["sent"] = True                      # 之后即使异常也不能说「未处理」
666    if not _is_current(conn, sentence_id):
667        return True                           # 已发 STT 后被新回合替代，旧回合仍算已处理
668    conn.dialogue.put(Message(role="user", content=text))
669    conn.dialogue.put(Message(role="assistant", content=answer))
670    install_reply_limit(tts, sentence_id, new_reply=True)
671-676    tts.tts_text_queue.put(三条 TTSMessageDTO)
677    tts.store_tts_text(sentence_id, answer)
```

而 `_is_current`（`.PREV:640-641`）是：

```python
640 def _is_current(conn, sentence_id):
641     return getattr(conn, "sentence_id", None) == sentence_id and not getattr(conn, "client_abort", False)
```

调用方在 `.PREV:772-773` 刚刚执行：

```python
772        sentence_id = uuid.uuid4().hex
773        conn.sentence_id = sentence_id
```

⇒ `conn.sentence_id == sentence_id` **恒真**，第一个合取项恒为 True。于是「新输入已到（共享代数 +1，但入口不换 sentence_id）」这一类失效它**完全看不见**：旧回合照样写 dialogue、灌 TTS、`store_tts_text` ⇒ 设备用旧答案覆盖新回合的上下文/语音。`abort` 那一半只能覆盖「被 abort」这一类。

### 2.2 新代码

```python
742 async def _send_answer(conn, text, answer, sentence_id, state, turn):
745     回合语义 v3：发声前复核一次；`await send_stt_message` 之后再复核一次 —— 这次 await 期间若被新
746     回合顶掉 / abort / 连接关闭，则**不写 dialogue、不进 TTS 队列、不 store_tts_text**：旧 STT 已经发
747     出去收不回来，但绝不把它变成新一轮的回答（上层照样返回 True，主链不再重复回答）。
...
759     verdict = _turn_check(conn, turn)                 # 发声前复核：这一回合仍有效才动 TTS
760     if verdict != TURN_OK:
761         state["discarded"] = verdict
762         _note_discard(verdict)
763         return False
764     await send_stt_message(conn, text)
765     state["sent"] = True                              # 之后即使异常也不能说「未处理」
766     verdict = _turn_check(conn, turn)                 # 发声后复核：await 期间换回合就不再补答案
767     if verdict != TURN_OK:
768         state["discarded"] = verdict
769         _note_discard(verdict)
770         return False
771     conn.dialogue.put(Message(role="user", content=text))
...
781     return True
```

上层拿到 `sent=False` 时**不再**把 False 传出去：`:904 return True`；日志区分 `sent=False` 与 `discarded=<原因>`。

另外 `route_news` 在换 `sentence_id` 之后**重拍一张发声阶段快照**（`:893`），交给 `_send_answer`：

```python
891         sentence_id = uuid.uuid4().hex
892         conn.sentence_id = sentence_id                    # 自己开新回复，才轮换 sentence_id
893         send_turn = _turn_snapshot(conn)                  # 发声阶段快照（sid 已换、abort 已清）
894         sent = await _send_answer(conn, text, answer, sentence_id, state, send_turn)
```

为什么不能复用抓取前那张：它拍在 `sentence_id` 轮换**之前**，拿它复核必然报 `superseded`（自己换的 sid）。重拍一张把「这一回合有效」的基准推进到发声阶段，`_send_answer` 里的复核才有意义（且与自己换 sid 不冲突）。

### 2.3 验证方式

| 用例 | 场景 | 断言 |
|---|---|---|
| h | `send_stt_message` 的 `await` 期间换回合（stub 在 await 内把 gen+1 且改 sid） | 旧回合 TTS 队列 0、`store_tts_text` 0、dialogue 0；旧 STT 已发（不可撤）；`route_news==True`；主链不重复回答（`rec.downstream()==0`） |
| o3 | `close_after_chat` 在第 6 次读取（= `_send_answer` 内 STT 之前）翻 True | 一个字都不发（TTS 0、历史 0）；STT 也未发；True |
| o4 | 同上但在第 7 次读取（= STT 之后）翻 True | STT 已发但 TTS/历史/store 全 0；True |

---

## 3. 修必修 ①④：起点 `abort=True`（上一轮遗留）与 abort 清理时机

### 3.1 问题

旧判据把 `abort` 放进「快照相等」（`.PREV:644-651`）：

```python
644 def _turn_snapshot(conn):
646     return (getattr(conn, "sentence_id", None), bool(getattr(conn, "client_abort", False)))
649 def _turn_ok(conn, snapshot):
651     return _turn_snapshot(conn) == snapshot
```

如果 `startToChat` 进来时 `client_abort` 已经是 `True`（上一轮 abort 遗留，见 `receiveAudioHandle.py:139-140` 可能置位），快照拍的是 `(sid, True)`，之后一直 `True` ⇒ `_turn_ok` 恒真 ⇒ 这条输入被当成「仍然有效」，随后 `.PREV:771 conn.client_abort = False` **无条件**清掉并播报。两种后果都不对：要么该被 abort 的回合说话，要么把上一轮的 abort 语义悄悄吞掉、且清 abort 与发送之间没有复核。

### 3.2 新代码

```python
694 def _turn_check(conn, turn):
695     """复核（每个 await 之后 / 发声前 / 发声后各一次）：ok | superseded | aborted | closed。
696
697     superseded：共享代数变了（新输入 = 入口 invalidate_lighting_reply +1），或 sentence_id 变了；
698     aborted：起点 abort=False、复核时 True —— 只认这一次 False→True 跳变；起点就是 True 属于上一轮
699              遗留，**不算**这一回合失效（旧实现把 abort 塞进「快照相等」里，起点 True 会一直判相等、
700              随后又被无条件清掉，本函数纠正这一点）；
701     closed：close_after_chat / stop_event（连接在收尾）。
702     本函数**只读**：绝不清 abort（清 abort 只能发生在确认 ok 之后、真正发声之前）。
703     """
704     gen = _gen_of(conn)
705     if turn["gen"] is not None and gen != turn["gen"]:
706         return TURN_SUPERSEDED
707     if getattr(conn, "sentence_id", None) != turn["sentence_id"]:
708         return TURN_SUPERSEDED
709     if not turn["abort"] and bool(getattr(conn, "client_abort", False)):
710         return TURN_ABORTED
711     if bool(getattr(conn, "close_after_chat", False)) or _stop_set(conn):
712         return TURN_CLOSED
713     return TURN_OK
```

```python
884         # 受控清 abort（与现役主链 receiveAudioHandle.py:162 同款）：只在确认 ok 之后、真正发声之前；
885         # 等待期间绝不清 abort；清完必须立刻再复核一次（起点 abort=True 属上一轮遗留，允许在这里清）
886         conn.client_abort = False
887         verdict = _turn_check(conn, turn)
888         if verdict != TURN_OK:
889             return _discard_turn(conn, logger, verdict, "after_abort_clear", turn, state)
```

判据顺序是刻意的：`superseded`（gen → sid）优先于 `aborted` 优先于 `closed`。新输入进来时既可能 gen+1 又可能 abort，先判 superseded 才能给出准确原因（审计用），而 abort 只在「起点 False、现在 True」这一跳变下成立。

### 3.3 验证方式

| 用例 | 场景 | 断言 |
|---|---|---|
| f1 | 同 gen（sentence_id 不变）下 `abort` False→True（抓取期间） | 丢弃、`discarded["aborted"]`=1、**abort 仍为 True（等待期间没被清）**、True、零副作用 |
| f2（v3.1 改写） | 起点就是 `abort=True`（上一轮遗留），抓取期间无变化 | **不算失效**：命中后、任何 await 之前已被归一化为 `False`；正常播报；sid 轮换；True；`discarded` 全 0 |
| o2 | `AbortFlipConn(flip_at=4)`，打在**发声窗口快照**（v3.1 的 `send_snapshot`） | `phase=send_snapshot` 丢弃：STT 0、TTS 0、历史 0；True。o3 / o4 的翻转点随之前移 6→5、7→6 |

---

## 4. 修必修 ②④：`closed`（`close_after_chat` / `stop_event`）旧代码完全看不见

### 4.1 问题

旧 `_turn_snapshot` 只比 `(sentence_id, abort)`，**没有任何**连接收尾判据；`_is_current` 也没有。设备侧「这一轮对话结束 / 连接要关」时（`close_after_chat=True`，或 `stop_event` 已 set），旧回合仍会 `await send_stt_message` 并把 TTS 推进队列 —— 在已经关掉的连接上说话，属于孤儿子回合。

### 4.2 新代码

```python
674 def _stop_set(conn):
675     """conn.stop_event 若存在且已 set → 连接正在收尾；取不到一律当 False（绝不上抛）。"""
676     event = getattr(conn, "stop_event", None)
677     if event is None:
678         return False
679     try:
680         return bool(event.is_set())
681     except Exception:
682         return False
...
685 def _turn_snapshot(conn):
686     """长 await 之前拍一张回合快照（纯只读，不动 conn 任何状态）。"""
687     return {"gen": _gen_of(conn),
688             "sentence_id": getattr(conn, "sentence_id", None),
689             "abort": bool(getattr(conn, "client_abort", False)),
690             "close": bool(getattr(conn, "close_after_chat", False)),
691             "stop": _stop_set(conn)}
```

`closed` 判定在 `_turn_check:711-712`：`close_after_chat` **或** `stop_event`。注意 `close`/`stop` 是「瞬时状态」而非「跳变」——快照里带它们只为日志可读（`close=%s`），判定用实时值。

`stop_event` 的部分特意包了 `try/except`：真实 `conn` 上它是 `asyncio.Event`（`.is_set()` 可用），但旧 hook / 精简桩上可能是别的对象甚至属性缺失，取不到一律当 False，**绝不让复核自己抛异常**（复核抛异常会把「已判定的丢弃」变成「未处理异常」，那才是真会回落聊天）。

### 4.3 验证方式

| 用例 | 场景 | 断言 |
|---|---|---|
| g1 | 抓取期间（`fetch` 挂起）`close_after_chat` 翻 True | `discarded["closed"]`=1、`phase=after_fetch`、True、零副作用 |
| g2 | 进入时 `close_after_chat=True`（起点即关闭） | 同上（`phase=after_fetch`） |
| g3 | `stop_event` 已 set（`_Stop` 桩） | `discarded["closed"]`=1、True、零副作用 |
| o1 | `close_after_chat` 在第 3 次读取（= 发声前复核）翻 True | `phase=before_send` 丢弃：一个字都不发、STT 0；True |

---

## 5. 修必修 ⑤：只读共享代数，不新增本包「当前回合」计数

新代码只**读** `conn._aitoy_lighting_generation`：

```python
664 def _gen_of(conn):
665     """共享回合代数；属性不存在（旧 hook / 精简桩）返回 None → 退化为 sentence_id+abort+close。"""
666     value = getattr(conn, "_aitoy_lighting_generation", None)
667     return None if value is None else value
670 def _gen_label(value):
671     return "absent" if value is None else str(value)
...
705     if turn["gen"] is not None and gen != turn["gen"]:
706         return TURN_SUPERSEDED
```

依据（现役代码，只读核实）：`patches/aitoy_lighting.py:287-289`

```python
def invalidate_lighting_reply(conn):
    conn._aitoy_lighting_generation = getattr(conn, "_aitoy_lighting_generation", 0) + 1
```

`startToChat` 每次输入（`:94` 之后第一件事，`:95`）就调用它 ⇒ 「有没有新输入到」有一个**跨路由共享**的单调计数器直接用；而 `sentence_id` 只在真正开新回复时轮换，**入口不更新**，所以只能当辅助判据。本模块不新增任何自己的全局/连接级「当前回合」计数（避免与灯控/本地路由的三方判据漂移）。

退化路径：属性不存在（旧 hook、精简桩、非 ESP32 连接对象）→ `turn["gen"] is None` → 跳过 gen 判据，仅用 `sentence_id + abort + close/stop`，日志打 `gen=absent`，**不报错、不抛异常**。

| 用例 | 场景 | 断言 |
|---|---|---|
| k | `legacy_entry=True`（驱动时跳过 `invalidate_lighting_reply`，模拟旧 hook；`conn` 上无该属性） | 复核正常工作（不抛异常）；无 gen 时靠 sid/abort/close 判据；日志 `gen=absent` |

---

## 6. 修必修：`_STATS.discarded` 审计分桶（不改日志前缀）

```python
101 # stale_turn 保留原口径（本回合失效总计：被顶掉 / abort / 连接关闭）；discarded 按原因细分便于审计
102 _STATS = {"fetch": 0, "cache_hit": 0, "timeout": 0, "error": 0, "too_large": 0, "stale_turn": 0,
103           "discarded": {"superseded": 0, "aborted": 0, "closed": 0, "send_failed": 0, "exception": 0}}
...
716 def _note_discard(reason):
717     """审计计数：stale_turn 沿用原口径（回合失效总计），discarded 再按原因细分。"""
718     if reason in (TURN_SUPERSEDED, TURN_ABORTED, TURN_CLOSED):
719         _STATS["stale_turn"] += 1
720     bucket = _STATS["discarded"]
721     bucket[reason] = bucket.get(reason, 0) + 1
```

- **不变式**：`stale_turn` 仍是「回合失效总计」（superseded + aborted + closed），与旧口径一致 ⇒ 既有监控/日志分析不被打断；`discarded` 是新增细分，`send_failed` / `exception` **不计入** `stale_turn`（它们不是「回合失效」，是「本回合没说完」）。
- 日志：`[aitoy news] … sent=%s discarded=%s gen=%s meta=…`（前缀仍是 `[aitoy news]`，字段追加不改前缀），`meta` 里带 `discarded` 全量快照；丢弃路径单独一条 `turn discarded=<原因> phase=<站点> sent=False gen=… snapshot_gen=… sid=… snapshot_sid=… abort=… snapshot_abort=… close=…`。
- `_reset_for_test()` 改为嵌套安全（`:794-802`）：`discarded` 是 dict，逐键清零，不再被整数覆盖。

---

## 7. 明确没动的部分（Codex 必修 ⑦）

- 常量/门禁：`TARGET_MAC d0:cf:13:31:63:d4`、`AGENT_WHITELIST` 三语、`AITOY_NEWS`/`_AGENT`/`_URL`/`_TTL`、`MAX_ANSWER_CHARS=150`、`NEWS_TZ=Asia/Shanghai`、6 s 超时、512 KiB 上限、TTL 600 / 上限 3600 —— 全部未改。
- 其它语义：150 字护栏与条目边界取舍、时间戳倒序与「最新一条是 X月X日的」时效诚实、缓存 TTL、许可/白名单 fail-closed、日志前缀 `[aitoy news]` —— 未改。
- 包外：灯控（`aitoy_lighting.py`）、三工具（`aitoy_local_route.py` 等）、录音、固件、服务器 —— **未动**；`city-weather-candidate` / `music-candidate` —— **未动**。
- 未部署、未 SSH、未连设备：本次全部验证为零网络/零 LLM/零 TTS/零真实 API 的离线桩测试。

---

## 8. 验证总表与复跑方法

| 项 | 结果 |
|---|---|
| 旧自测 `selftest_news.py` | **101 checks, 0 FAIL**，退出码 0（`python -W error::SyntaxWarning -B`） |
| 新增集成 `integration_starttochat_news.py` | **92 checks, 0 FAIL**，退出码 0（v3.1 扩到 19 个用例） |
| `patches/aitoy_news.py.PREV` 校验 | sha256 = `b40d24eeb1adc5918adda2cd029e344a3a7b8545ea8ac1936019eb0fdef06cfa`，与主 agent 给的旧 sha 一致（39216 B / 799 行 / LF / 无 BOM） |
| `round2.diff` 套用校验 | `git apply --check` exit 0；真套用后 sha256 = `530a12983978352e9403308cf9ec03d5f7a90905e0b1b82921c1e139deb8a105`，与包内现行文件**逐字节一致** |
| 证据存档 | `evidence/integration-turn-20261014.txt`（9465 B / 110 行 / LF / 无 BOM / 0 TAB）
| 证据存档（自测，v3.1 新增） | `evidence/selftest-output-round2-20261014.txt`（9824 B / 104 行 / LF / 无 BOM / 0 TAB；`SUMMARY: 101 checks, 0 FAIL`） | |

复跑（PowerShell，包目录内）：

```powershell
$env:PYTHONIOENCODING = "utf-8"
cd C:\AITOY\_tmp\takeover-20261013\news-candidate
python -W error::SyntaxWarning -B selftest_news.py            # 期望 SUMMARY: 101 checks, 0 FAIL
python -W error::SyntaxWarning -B integration_starttochat_news.py   # 期望 SUMMARY: 92 checks, 0 FAIL
```

集成测试怎么「真」：`SourceFileLoader` 直接加载 `patches/aitoy_news.py`（不是复制品），`core.*` 用内存桩；`start_to_chat()` 严格按现役 `startToChat` 的顺序驱动（`invalidate_lighting_reply` 的实现在 harness 里照抄 `aitoy_lighting.py:287-289`），天气路由是**契约替身**（同一套 gen/sid/abort/close 判据、命中即 True），因此不会导入 `city-weather-candidate`。核心判据 `rec.downstream()` = `intent + main_stt + chat` 调用数之和：为 0 即「主链在 `route_news` 返回 True 之后确实停住了」。

---

## 9. 未覆盖项与风险（如实列出）

1. `before_send`（v3.1 `:902`）与发声窗口快照 `send_snapshot`（`:912`；v3.0 的 `after_abort_clear` 已于 v3.1 删除）在**真实单线程流程**里前后没有 `await`，事件循环不会切走 ⇒ 正常路径不可达，只能靠故障注入打到（集成测试 o1/o2 用 `FlippingConn` / `AbortFlipConn` 的第 3/4 次读取实现）。属防御分支，保留。
2. 「失效回合不写上下文（天气）」在集成测试里由 `j` 组（新闻侧零状态断言）与 `c`/`d`（天气回合零副作用）共同覆盖；天气模块本身的回合语义属 `city-weather-candidate` 包，本包不越界修。
3. 真机未验收：未部署、未连设备；「设备端是否会因为旧 STT 已发而自行接话」这一点无法离线证伪（本包只能保证不再写 dialogue/TTS/store 并返回 True）。
4. 未验证与现役插件 `get_news_from_chinanews.py` 的优先级冲突（两者都答新闻问题时谁先接管）—— 不在本包范围。
5. 集成测试未覆盖 english/spanish 模板与分类短说明这两类（`selftest_news.py` 已覆盖，且本次未改这两条路径）。

---

## 10. 文件清单（本次交付）

| 文件 | 字节 | 行 | sha256 |
|---|---|---|---|
| `patches/aitoy_news.py.PREV` | 39216 | 799 | `b40d24eeb1adc5918adda2cd029e344a3a7b8545ea8ac1936019eb0fdef06cfa` |
| `patches/aitoy_news.py` | 48720 | 948 | `530a12983978352e9403308cf9ec03d5f7a90905e0b1b82921c1e139deb8a105` |
| `round2.diff` | 20926 | 346 | `e926c7d734c521c9c9cb61732d0bf39d508c47f75ef38c16d8053587e82591c2` |
| `integration_starttochat_news.py` | 48622 | 989 | `850532dc0788053f4a324ee1d6b8cdd93fb86e59cc9417a2bd5d24a983ae8466` |
| `selftest_news.py` | 40381 | 795 | `eb8cbd2b5022dfd65b6a01e99640f2e387a9d675a6493a397780bfb9d35c4d17` |
| `README_NEWS.md` | 32782 | 407 | `c109d14739fce9e01a5b1ac0e86da0dd091687051f323486c3838e607cfa1c2d` |
| `evidence/integration-turn-20261014.txt` | 9465 | 110 | 见 `SHA256SUMS.txt` |
| 本文件 `ROUND2_FIXES_20261014.md` | — | — | 见 `SHA256SUMS.txt` |

（包内全部文件的最新 sha/字节/行以 `SHA256SUMS.txt` 为准；该文件不含自身。）

## 11. v3.1 追加（2026-10-14；Codex 必修② + 用户 abort 边界）

- 诉求：起点 `client_abort` 已是 `True` 时，布尔比较分不出「等待期间又被插话」；
  现役核心 `core/handle/abortHandle.py:12-19` 没有递增打断计数 ⇒ 采用「命中后、任何 await 之前起点归一化」。
- **新增** `_normalize_stale_abort(conn, turn)`（`patches/aitoy_news.py:716`，清零在 `:727`）：
  命中后立刻调用，把上一轮遗留的 `conn.client_abort` 置回 `False`，并归一化快照里的 `abort`。
- **删除** v3.0 的 `:886`「确认 ok 之后清 abort」与 `:887` 的 `after_abort_clear` 复核点；
  只保留 `:901-904` 的 `before_send` 复核（此时清 abort 等于吞掉新打断）。
- **发声窗口**：换新 `sentence_id` 后取 `send_turn = _turn_snapshot(conn)`（`:912`）；
  若 `send_turn["abort"]` 为真 → `_discard_turn(..., TURN_ABORTED, "send_snapshot", ...)` + `return True`。
- **用例**：`f2` 改写；新增 `f3`（起点遗留 True → 抓取途中再次 abort）、`f4`（起点遗留 True → STT await 期间再次 abort，
  用 `STT_HOOK["during"]` 注入）；`o2` 改打 `send_snapshot` 分支，`o3`/`o4` 翻转点 6→5、7→6；
  main 注册行 `:955` 加入 `case_f3`/`case_f4`。集成自测 **92 checks, 0 FAIL, EXIT=0**（原 82）。
- **行号**：本文 §1–§9 与其中的 diff 片段是 **v3.0 快照**；v3.1 后按符号名检索
  （`_gen_of` `:664`、`_turn_snapshot` `:685`、`_turn_check` `:694`、
  `_normalize_stale_abort` `:716`、`_discard_turn` `:743`、`_send_answer` `:761`、
  `route_news` `:824`、`parsed = True` `:853`、`send_turn` `:912`）。
