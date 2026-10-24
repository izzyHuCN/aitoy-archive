# MALLOC/trim A/B 实验结果（2026-10-11 12:59–13:53，零付费）

原始证据：`/opt/xiaozhi/logs/mem-ab.log`（逐 15s 曲线）、`mem-ab-trim.log`（36 次 trim 明细）、
`mem-ab-csv.list` + 容器内 `/opt/xiaozhi-esp32-server/data/mem-ab-*.csv`；本地副本见本目录
`92a-mem-ab-curve.log`、`92b-mem-ab-trim.log`、`92c-87-wait.out`。

## 设计

| 臂 | 干预 | 波次 | 说明 |
|---|---|---|---|
| A 对照 | 无（trim 线程已装载、开关关闭） | A1, A2 | 起点 RSS 1,523,204 kB |
| B trim | 同进程内 `touch malloc-trim.enable` → 每 30s `malloc_trim(0)` | B1, B2 | 无重建 → 与 A 因果可比 |
| C 单 arena | 新进程 + `MALLOC_ARENA_MAX=1` | C1, C2 | 起点 RSS 1,523,120 kB（与 A 仅差 84 kB） |

夹具：`mem_repro.py --cycles 12 --gap 6 --hold 2 --total 500 --sample-every 10`（LLM 指向黑洞 192.0.2.1，
每 cycle 一个 305s 挂起外呼）；每波跑完等线程/SYN_SENT 归零后取 settled。

## 结果

| 波 | 臂 | 起点 RSS (kB) | settled RSS (kB) | 本波净增 (kB) | 折算 MB/cycle |
|---|---|---|---|---|---|
| A1 | A | 1,523,204 | 1,600,728 | +77,524 | 6.3 |
| A2 | A | 1,600,728 | 1,641,220 | +40,492 | 3.4 |
| B1 | B | 1,628,704 | 1,655,744 | +27,040 | 2.2 |
| B2 | B | 1,655,744 | 1,669,212 | +13,468 | 1.1 |
| C1 | C | 1,523,120 | 1,593,828 | +70,708 | 5.8 |
| C2 | C | 1,593,828 | 1,629,464 | +35,636 | 2.9 |

两波合计（24 cycle）：**A +118,016 kB（4.92 MB/cycle）｜B +27,992 kB（1.17 MB/cycle）｜C +106,344 kB（4.43 MB/cycle）**。
比值：**B/A = 0.24×**、**C/A = 0.90×**。

每波 running 段 RSS 峰值：A1 1,600,728 → A2 1,641,220；B1 1,668,804 → B2 1,692,588；C1 1,593,828 → C2 1,629,484。

## trim（mallinfo2）明细要点

- 开关瞬间一次 trim 释放 12,520 kB（1,641,220 → 1,628,704）。
- 36 次 trim 累计释放 62.4 MB、平均 1.73 MB/次；**活动期间每次只有 0.1–0.5 MB**（大头是开关时与波次结束两次）。
- 主堆 `inuse` **1,063.8 → 1,113.6 MB（单调增长）**，`freeblk` 全程仅 **26–55 MB**，`heap` 1,092.7 → 1,148.0 MB
  → **约 95% 的堆字节处于「在用」状态，不是空闲碎片**。

## 结论

1. `MALLOC_ARENA_MAX=1` **无效**（0.90×，曲线平行）→ 多 arena 分散假设排除。
2. `malloc_trim(0)` 每 30s 把 settled 增长压到 **0.24×**，但**不能停止增长**（仍 1.17 MB/cycle）。
3. **碎片化假设被削弱**：mallinfo2 显示主堆几乎全在用；对照臂的增长里约 **1/4 是 trim 回收不掉的活内存**，
   约 **3/4 是已释放未归还 OS 的页**（很可能来自非主 arena，mallinfo2 不覆盖）。
4. 生产（无挂起、无 402 的干净窗口 765MB/h）根因**仍未定位**；本实验强度是生产的约 15 倍（4.92 vs 0.33 MB/回合），
   4 倍改善**不能直接外推**到生产。
5. 可选缓解（非修复）：把 trim 常开作为展位期参数（零成本、可回滚、未擅自常开）。

## 实验结束状态（已 revert）

compose 160 行、MTRIM/MALLOC/sitecustomize 匹配 0 行、容器内 sitecustomize 已移除、容器 13:53:23 重建后 healthy、
无夹具/开关残留、healthz=200 / OTA=200；**18:0x 复查 RSS 1,526,580 kB / Threads 12 / Anonymous 1,289,160 kB = 基线、无空闲漂移**。
备份：`/opt/xiaozhi/backup/malloc-ab-20261011-125411`（A）、`…-125506`（C）、`…-133543`（revert）。
成本：**零付费**（当日账本 `tts_chars=1` 未变；`llm_requests=73`/`llm_chars=546,043` 为对黑洞地址的本地预留）。
