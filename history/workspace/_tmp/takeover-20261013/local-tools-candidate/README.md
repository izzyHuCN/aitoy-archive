# 纯本地工具候选（calc / datetime_now / countdown）—— 离线，未接入

状态：**离线 candidate**；未部署、未改现役、未写 DB、未改 177 角色与护栏、未调用任何付费 LLM/ASR/TTS。
目录：tools/（三个纯标准库模块）、selftest_local_tools.py（37 项离线验收）、trigger-chain-correction.md（触发链更正 + A/B 接入方案）。

## 1. 三个工具（API 与边界）

### tools/aitoy_calc.py
- 入口：`calc({"expression": "23*17"})` / `calc({"expression":"1","unit_from":"m","unit_to":"in"})` / `calc({"expression":"0","unit_from":"C","unit_to":"F"})`
- 返回：`{"ok","value","unit","error","error_code","source":"local_calc"}`
- 实现：`ast.parse(mode="eval")` + 白名单解释器（无 eval/exec）；只允许 常量 / 一元 ± / 四则与整除取模幂 / 白名单函数 sqrt abs round min max floor ceil；常量 pi、e。
- 硬上限：表达式 ≤64 字符；节点 ≤40；整数 ≤18 位；幂指数须为整数且 |指数| ≤64、底数 ≤1e6；结果须有限且 |结果| < 1e100
  ⇒ 9**9**9 在 0.03 ms 内被拒（不是"算完才发现太大"）。
- 单位：长度/重量/时间/数据走比例换算；温度走仿射（C↔F↔K 先归一到摄氏度）；支持中文别名（米/英寸/公斤/摄氏度…）；量纲不一致 → unit_mismatch。
- 明确不做：网络、文件、环境变量、属性访问、下标、lambda、比较/布尔表达式。

### tools/aitoy_datetime.py
- 入口：`datetime_now({})` / `datetime_now({"tz":"America/New_York"})` / 测试注入 `{"now_epoch": ...}`
- 返回：`{"ok","iso","date","weekday":{"zh","en","es"},"tz","epoch","tz_source","source":"server_clock"}`
- 时区：白名单（Asia/Shanghai、UTC、Asia/Tokyo、America/New_York、America/Los_Angeles、Europe/London、Europe/Paris、Australia/Sydney）+ zoneinfo 合法性校验；非法 → bad_timezone；默认 Asia/Shanghai。
- 正常使用当前时钟；测试用 now_epoch 注入，不碰系统时钟。

### tools/aitoy_countdown.py
- 入口：`countdown({"target":"christmas"})` / `countdown({"target":"2026-12-25","tz":"Asia/Shanghai"})` / 测试注入 `{"today":"2026-10-13"}`
- 返回：`{"ok","days","target_iso","target_label","today","tz","note","source":"local_calc"}`
- 按本地日历日求差（date - date），不用 UTC 秒 / 86400：同一 epoch 在 America/New_York 是 10-13、在 Asia/Shanghai 是 10-14，天数分别 73 / 72。
- 策略：过去日期 → 顺延下一次出现；闰日 2/29 → 顺延到下一个闰年并给 note；今天 = 0；未知别名 → bad_target；birthday（无日期）→ missing_birthday_date（不猜）。
- 不承诺中国放假/调休安排，只报日历天数。

## 2. 离线验收：37 项 37 PASS（Windows 与广州 ECS 各跑一遍，结果一致）

`@
calc_23x17_391                    PASS value=391
calc_1m_to_in                     PASS value=39.3700787402
calc_0C_to_32F                    PASS value=32
calc_100F_to_37.78C               PASS value=37.7777777778
calc_pow_bomb_rejected_fast       PASS code=pow_too_large cost=0.03ms
calc_pow_boundary_ok              PASS value=18446744073709551616（2**64）cost=0.02ms
calc_reject_bad_function___import PASS（open('/etc/passwd') / lambda / [1,2] / 属性访问 全部被拒）
datetime_injected_epoch_shanghai  PASS 2026-10-13 星期二/Tuesday/martes
countdown_christmas_73            PASS days=73 iso='2026-12-25'   ← 固定 2026-10-13 上海 → 圣诞
countdown_leap_today_zero         PASS days=0（2028-02-29 当天）
countdown_leap_rolls_to_next_leap PASS days=365 iso='2028-02-29' note='02-29 只在闰年出现…'
countdown_cross_midnight_local_dates PASS NY=2026-10-13/73 SH=2026-10-14/72
trilingual_same_result            PASS countdown=73/73/73 calc=391/391/391
SUMMARY: 37 checks, 0 FAIL
`@

## 3. 验收层次（本批只完成第 1 层）

| 层 | 状态 |
|---|---|
| ① 离线正确 | 本批完成（37/37，Windows + ECS 各一遍） |
| ② 真实问句能选中该工具 | 未做（接入后实测，见 A/B） |
| ③ 三语简短答复（≤150 字，含来源） | 未做 |
| ④ 板端出声 | 未做 |

不得把 ① 当作端到端通过。
