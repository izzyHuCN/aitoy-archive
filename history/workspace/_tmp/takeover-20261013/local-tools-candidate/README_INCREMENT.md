# 中文工具路由增量候选 v2.1（**候选，未部署**）

适用：现役部署版 `patches/aitoy_local_route.py` = `f936a594b1d096f90d390c6d8f81dcea8460fd7d124abf43b0484f690524f28d`（hook `26563bac…`）。
本增量只改**三处**，不新增功能、不碰 hool/挂载/compose/固件，默认仍需 `AITOY_LOCAL_ROUTE=1` 才生效。

## 1. 修的三个真实漏命中（全部来自 2026-10-13/14 实机）

| # | 真实识别文本 | 部署版行为 | 原因 | 增量行为 |
| --- | --- | --- | --- | --- |
| 1 | 「请问一下，23乘17等于多少」 | 不命中 → 普通 LLM 抢答 | `_strip_polite` 剥掉「请问一下」后残余以「，」开头，`_zh_calc` 的 `fullmatch([0-9.+\-*/()\s]+)` 失败 | 命中 → `23*17` |
| 2 | 「请问一下23乘17等于多少」 | 不命中 | `_zh_parse` **先**跑 guard，`_ZH_UNCERTAIN` 里的「问」把整句误杀（`_ZH_POLITE` 本来就有「请问一下」，纯粹是顺序问题） | 命中 → `23*17` |
| 3 | `3,798×29等于多少`（00:00:03 实测被 LLM 抢答） | 不命中 | 千位逗号不在 `[0-9.+\-*/()\s]` 内 | 命中 → `3798*29` = 110142 |

顺带修好（同一根因）：「请帮我算一下，3乘4等于多少」这类**双层礼貌前缀 + 逗号**。

## 2. 改动（完整 diff 见 `diff_route_increment.txt`）

1. `_strip_polite`：剥掉前缀后继续 `lstrip("，,、；;：:　")`。
2. `_zh_parse`：**先** `body = _strip_polite(text)`，**再**跑引述/否定/疑问 guard，之后解析 `body`；
   解析结果回填 `source_text = text`（保留原始识别文本用于日志/历史对账）。
3. `_zh_calc`：`inner = re.sub(r"(?<=\d),(?=\d{3}(?!\d))", "", inner)` —— **只**删数字之间的千位逗号。

**没有削弱的保护**（用例逐条锁死）：引述「他说…」「他问…」「你问一下…」、假设「如果…」、
明确拒绝「别问我…」、疑问语气「…吗」、未知文字（`3乘4abc是多少`、`故事里3乘4是多少`）、
ASR 误识别（「玉米是多少英寸」「你估计一下一米是多少英寸」）、非本工具范围（灯控/天气）——**一律仍不命中**。
`38,79×29` 这种非千位分组的逗号也不会被删。

## 3. 仍然**保持**的已知边界（如实记录，不修）

* 「200。×39等于多少」：ASR 在句中插了句号，`fullmatch` 失败 → **保持不命中**（删内部标点有语义风险，不猜）。
* 多字中文数字（「三千七百九十八乘二十九」）明确不支持。
* 「你估计一下一米是多少英寸」：前缀不在礼貌表内 → 不命中，交回普通聊天（不猜测用户意图）。

## 4. 离线证据

| 套件 | 结果 |
| --- | --- |
| `selftest_local_route_increment.py`（本增量） | **11/11，66 断言**（3 处修复 + 5 条同根因 + 全部回归/拒绝对照） |
| `selftest_local_tools.py`（工具层，未改动） | 49/49 |
| `selftest_local_route.py`（路由层原有套件） | 27/27 |

零网络、零 LLM、零 ASR/TTS。对照断言明确写出「部署版此处漏命中」，修的是**已观测的真实句子**，不是想象句式。

## 5. 部署（待批准，本包不做任何部署）

1. 备份 `/opt/xiaozhi/patches/aitoy_local_route.py`（现 sha `f936a594…`）。
2. 覆盖为 `patches/aitoy_local_route.py.INCREMENT`（sha `8bb75f4387d7358fa220397dc26ad6642d2271080e9371394afbdc269ae0e7e3`，LF，644 root）。
3. **只**重建 voice：`docker compose up -d --force-recreate --no-deps xiaozhi-esp32-server`。
4. 不动：hook `26563bac…`、灯控 `8f6be13e…`、compose、caps/302/绑定、录音开关、账本。
5. 验收：真机说三条修复句 + 三条拒绝句，核对容器日志 `[aitoy local]` 命中与 App 历史。

## 6. 回滚

恢复备份文件即可（单文件、无状态、无数据库写入）。无环境变量变更，重启 voice 后立即生效。

## 7. 交付物

```
patches/aitoy_local_route.py.INCREMENT   增量候选全文（LF）
diff_route_increment.txt                 与部署版的 unified diff（+22/−5）
make_route_increment.py                  生成器（三处改动逐条断言 + 输出 diff）
selftest_local_route_increment.py        增量自测（11/11）
README_INCREMENT.md                      本文件
SHA256SUMS.txt                           包内全部文件 sha256（已含以上新增）
```
