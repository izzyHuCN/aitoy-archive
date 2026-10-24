# 修复③：动词第二段槽补「播报」（2026-10-14）

**一句话**：真机两次「给我播报两条最新的新闻。」都没命中新闻模块（容器日志 `[aitoy news]` 0 行，
同一时刻出现「大模型收到用户消息」），根因是 `_ZH_VERB` 第二段动词槽只有单字「播」，
把「播报」吃成半个词；本次只补词形（长词在前），不放宽任何判别。

## 1. 现场证据（只读采集，未重建服务）

板侧 `C:/AITOY/_tmp/takeover-20261013/zh-weather-news-first-live.log`：

| 时间（ms，会话内计时） | 事件 |
| --- | --- |
| 24150330 | STT「给我播报两条最新的新闻」 |
| 24151480 | 回复「…得借个工具去听一听…」（**LLM 自述**，不是本模块失败句，不能当部署状态证据） |
| 24181520 | STT 同一句（第二次） |
| 24182480 | 回复「工具好像没接上…」（同上） |

容器侧（只读，服务器 `/tmp/obs_round3.log`）：

- `[aitoy news]` **0 行**；
- 02:04:01 与 02:04:32 各出现 `识别到文本: 给我播报两条最新的新闻。` 紧接
  `大模型收到用户消息: 给我播报两条最新的新闻。` ⇒ 未命中原句后主链确实继续跑 LLM，
  缺陷症状在容器级复现（不是板侧 STT 问题）。

## 2. 根因（定位到行）

`patches/aitoy_news.py:233`（修复后行号）`_ZH_VERB` 的**第二段**动词槽只有 `来|放|播|念|读|听|看|想|要`。
「给我播报两条最新的新闻」经 `:295` 的 `re.sub(r"^" + _ZH_VERB + ...)` 后，`给我` + `播` 被吃掉，
残余 `报两条最新的新闻` 过不了四个中文 fullmatch ⇒ `parse_request` 返回 `None` ⇒ 回落聊天。

离线复现（同一模块同 sha = `530a1298…`）：

| 输入 | 修复前 | 修复后 |
| --- | --- | --- |
| 给我播报两条最新的新闻。 | `None`（失配） | `news, count=2` |
| 给我播报两条最新的新闻 | `None`（失配） | `news, count=2` |
| 给我播报两条新闻 | `None`（失配） | `news, count=2` |
| 播报两条最新的新闻 | `news, count=2`（一直命中） | `news, count=2` |
| 来两条新闻 | `news, count=2`（一直命中） | `news, count=2` |

## 3. 改动（唯一一处，+6/−1）

`patches/aitoy_news.py:228-233` —— 第二段槽补 `播报`，长词必须排在 `播` 之前：

```python
# 修复前（旧 :228）
_ZH_VERB = r"(?:麻烦|请|帮我|帮忙|给我|来点|来条|来个|来|放|播报|播|念|读|听|看|想|要)?(?:来|放|播|念|读|听|看|想|要)?(?:一?点|一?下|一?个|一?些)?"
# 修复后（新 :233，另加 :228-232 五行注释记录现场与根因）
_ZH_VERB = r"(?:麻烦|请|帮我|帮忙|给我|来点|来条|来个|来|放|播报|播|念|读|听|看|想|要)?(?:播报|来|放|播|念|读|听|看|想|要)?(?:一?点|一?下|一?个|一?些)?"
```

**没有动的**：四个中文模式仍是「有限前缀 + 整体 `fullmatch`」；`_ZH_GUARD` `:94`（否定/引述/假设）；
数量上限 `MAX_COUNT = 3` `:65`；`MAX_ANSWER_CHARS = 150` `:70`；`DEFAULT_COUNT = 2` `:64`；
未删任何未知字符来扩大匹配。`parse_request` `:339` 的判别骨架未改。

**行号位移**（因新增 5 行注释）：README 早期引用的四个中文模式常量 `:244-249` → **`:249-254`**；
运行时自检块 `:258-266` → **`:259-268`**。

## 4. 测试

新增 `selftest_news.py` §2b（`:284-320`）：

- 正例 11 条（`live_phrase_broadcast_hit` `:310`）：板侧原话（带 / 不带 `。`）、`？`、末字「吧」、
  不带「的」、「请播报…」「麻烦播报两条要闻。」「帮我播报两条最新新闻。」「帮我播报三条科技新闻。」
  （count=3 / category=科技），以及修复前已命中的「播报两条最新的新闻」「来两条新闻」对照；
- 负例 8 条（`live_phrase_guards_kept` `:320`）：别播报 / 不要给我播报 / 不用给我播报 / 他说给我播报 /
  如果给我播报 / 假设给我播报 / 新闻功能怎么用才播报 / 播报…报错了 —— 必须全部 `None`。

结果（`evidence/selftest-output-round3-20261014.txt`、`evidence/integration-turn-round3-20261014.txt`）：

| 项 | 结果 |
| --- | --- |
| `python selftest_news.py` | **103 checks, 0 FAIL, EXIT=0**（修复前 101） |
| `python integration_starttochat_news.py` | **92 checks, 0 FAIL, EXIT=0** |
| `python -m py_compile patches/aitoy_news.py` | OK |

## 5. diff 与交付

- `round3.diff`（2789 B，1 hunk，+6/−1）：左 = `patches/aitoy_news.py.PREV-R3`
  = `530a12983978352e9403308cf9ec03d5f7a90905e0b1b82921c1e139deb8a105`（48720 B / 948 行，
  修复前的真实字节，与线上部署版逐字节相同）；右 = `patches/aitoy_news.py`
  = `74a5844641deffff1afa351ce02340674395e2c8bdbf9cd61d1ba5707eada19c`（49304 B / 953 行）。
- 生成器 `_mk_round3_diff.py`（difflib n=3、断言 LF-only、自带 hunk applier）复算：
  `apply_back_identical=True` ⇒ 把 diff 套回 `.PREV-R3` 得到的字节与现行模块 sha256 完全相同。

## 6. 部署记录（2026-10-14 11:02:41，只重建 voice）

| 项 | 值 |
| --- | --- |
| 硬空闲门 | `ss -tnH state established '( sport = :8000 )'` = **0**（第 1 次即通过） |
| 唯一备份 | `/opt/xiaozhi/backup/news-verb-20261014-110241/`（`aitoy_news.py.before` = `530a1298…`、`docker-compose.cloud.yml.before`、`voice-pre-recreate.log.gz` 17173 B、`SHA256SUMS.txt`） |
| 落盘 | `/opt/xiaozhi/patches/aitoy_news.py` = `74a5844641de…`（`644 root`，49304 B） |
| 编排 | `docker compose config -q` = CONFIG_OK；`docker-compose.cloud.yml` = `233ca922…`（**未改**） |
| 重建 | `up -d --force-recreate --no-deps xiaozhi-esp32-server` → healthy（第 5 次探测）；web / redis / db **未动** |
| 容器内指纹 | `patches/aitoy_news.py` = `74a58446…`；`core/handle/receiveAudioHandle.py` = `ffc624e0…`（与部署前一致） |
| 健康 | `127.0.0.1:8000/healthz` = 200；`127.0.0.1:8002/` = 200；重建后 `Traceback` 计数 0 |
| env | `AITOY_*` 13 条（含 `AITOY_NEWS=1`、`AITOY_NEWS_AGENT=ag_rabbit_r26_zh`）；录音相关 env = **0**（未动） |
| 探针（容器内真模块纯 parse，不发声 / 不建连接） | 7 条正例全 PASS（含板侧原话带 / 不带句号、`帮我播报三条科技新闻。` → count=3/category=科技）、6 条负例全 PASS、`PROBE_FAILS=0` |

部署证据：`evidence/evidence-news-verb-deploy-20261014.txt`（服务器 `/tmp/evidence_news_verb_20261014-110241.txt` 原件）。

**回滚**：

```bash
install -m 644 -o root -g root /opt/xiaozhi/backup/news-verb-20261014-110241/aitoy_news.py.before /opt/xiaozhi/patches/aitoy_news.py
cd /opt/xiaozhi && docker compose -f docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server
```

（hook 与 compose 本轮未改，不需回滚。）

## 7. 已知未覆盖（不静默扩大匹配）

- 「请帮我播报两条新闻」（三个前缀槽：请 + 帮我 + 播报）仍 `None`；「我想听新闻」（句首「我」不在动词表）
  仍 `None`。两者都需要扩前缀结构，属**另一次**改动，本次未做。
- 真机出声复测：本轮只请用户复测原失败句**一次**；不要求用户为绕过缺陷长期改说短句。
- 本次不涉及天气（见 m00840 第 2 部分，另修候选）、不涉及音乐包。
