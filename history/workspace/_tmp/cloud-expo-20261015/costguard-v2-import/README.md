# cost_guard v2 回灌包（云端 → 本地）

**一句话**：本目录里 `aitoy_cost_guard.py` 是从云端**逐字节**取回的、**正在生产运行**的成本护栏 v2（sha256 `12e2468e3650173348b79dbab3da86720b2a3ac98b09aa4b92348a3a4425b321`，4,220 B / 113 行）。
按用户裁定（m01458 第 3 条）：**本包只做「落到 `C:\AITOY\_tmp\cloud-expo-20261015\costguard-v2-import\`」这件事；本地入位与容器重建由用户侧执行**——`C:\AITOY\xiaozhi-server\patches\` 是开发真源，我不写。
本包生成过程中**没有改动云端任何文件**（只读导出），也**没有重建任何容器**。

---

## 1. 来源与取证（2026-10-13）

| 项 | 值 |
|---|---|
| 云端主机文件 | `/opt/xiaozhi/patches/aitoy_cost_guard.py`（ecs-user，4,220 B，mtime 2026-10-11 12:33） |
| 云端主机 sha256 | `12e2468e3650173348b79dbab3da86720b2a3ac98b09aa4b92348a3a4425b321` |
| 容器内文件 | `/opt/xiaozhi-esp32-server/patches/aitoy_cost_guard.py`，**同哈希** |
| 挂载关系 | `docker-compose.cloud.yml:57`：`./patches/aitoy_cost_guard.py:/opt/xiaozhi-esp32-server/patches/aitoy_cost_guard.py:ro`（只读） |
| 取值方式 | ssh 只读 → `sudo cp` 到 `/tmp/cg2.py` → `scp` 落地本目录 → 本地重算 sha256 |
| 落地后本地 sha256 | `12e2468e…425b321`（与云端主机、容器三方一致 ⇒ 逐字节相同） |

主机与容器同哈希即证明：**线上 Python 运行时 import 的就是这一份文件**（bind-mount 只读，容器内无第二份副本）。

## 2. 本地现状与 delta

- 本地 `C:\AITOY\xiaozhi-server\patches\aitoy_cost_guard.py` = **v1**：2,819 B，sha256 `37fbc13c58a946c330aa5668bd82eb95e16037b016e6542573807a5465bca9e7`。
- **该文件未纳入 git 跟踪**（`git status --porcelain` = `?? xiaozhi-server/patches/aitoy_cost_guard.py`，`git log` 无记录）⇒ **回滚只能靠手工备份，不能靠 `git checkout`**。
- 内容 delta（v1 → v2，4 hunks，`+40 −6`，见 `aitoy_cost_guard.v1-to-v2.diff`，3,205 B / 82 行）：
  - 新增三个 kind：`llm_requests`（次数）/ `llm_chars`（提示词字符数）/ `qwen_asr_ms`（Qwen3Flash ASR 音频毫秒）——即把 LLM（Type=openai，本部署为 DeepSeek）与 dashscope 两条付费路径纳入计量；
  - `reserve()` 改为 `BEGIN IMMEDIATE` 事务 + 任何异常一律 `raise CostLimitError('usage ledger unavailable; paid request blocked')`（**fail-closed**：账本不可用就拦付费请求）；
  - 新增凭据脱敏 `redact()` 与 `RedactedHeaders`（日志/异常文本里的 `sk-…`、`api_key|access_token|authorization|appid|bearer` 键值、32 位以上十六进制一律打码）；
  - 新增熔断 `circuit_open()` / `block_circuit(kind, seconds=60)` 与 `async close_client(conn, reason)`（以 1013 关闭并截断 reason 到 100 字符）；
  - `ledger()` 的 env 名与默认值：`AITOY_COST_LEDGER`（默认 `/opt/xiaozhi-esp32-server/data/cost-usage.sqlite3`）、`AITOY_TTS_DAILY_CHAR_CAP`（20000）、`AITOY_ASR_DAILY_MS_CAP`（3600000）、`AITOY_LLM_DAILY_REQUEST_CAP`（300）、`AITOY_LLM_DAILY_CHAR_CAP`（3000000）、`AITOY_QWEN_ASR_DAILY_MS_CAP`（3600000）——线上实际值由 `.env` 的档位决定，与本档无关；
  - 上限拦截文案：`{kind} daily cap reached ({used}/{cap})`；`cap <= 0` 时报 `invalid finite usage cap`；`amount <= 0` 直接返回不记账；日界按 UTC+8 计算。

## 3. 本机可复算的验证（全离线、零成本、不联网、不碰生产库）

在本目录执行：

```powershell
python smoke_test.py      # 期望 RESULT: ALL PASS（17 项，exit 0）
python verify_diff.py     # 期望 forward / reverse 双向逐字节 PASS（exit 0）
```

- `smoke_test.py`（用临时目录里的私有 sqlite 账本，临时目录由脚本自建自用）：五类 kind 的上限拦截与文案、边界放行（100+150=250 恰好等于 cap 允许）、落账行核对、**fail-closed**（账本路径不可用时必须拦下）、`redact()` 三条规则、`RedactedHeaders`、熔断开关、`close_client` 的 1013 与 reason 截断。
- `verify_diff.py`：不依赖 git/patch，自带 hunk 解析与双向应用 —— **正向 v1 + diff == v2**、**反向 v2 − diff == v1**，比较逐字节。
- 本次实跑结果已留档：`smoke_test.log`（`RESULT: ALL PASS`，exit 0）、`verify_diff.py` 输出 `RESULT: ALL PASS`（exit 0）。

## 4. 本地入位步骤（**用户侧执行**，此处只写建议流程，本包不含任何自动化脚本）

1. **备份**（因文件未被 git 跟踪）：`Copy-Item patches\aitoy_cost_guard.py patches\aitoy_cost_guard.py.bak-<日期>`。
2. 用本目录的 `aitoy_cost_guard.py` 覆盖 `C:\AITOY\xiaozhi-server\patches\aitoy_cost_guard.py`。
3. **重建/重启容器**让只读挂载重新解析：`docker restart xiaozhi-esp32-server`（与候选 5 补丁同一套流程，本会话已验证可行）。
4. 入位验收四条：
   - 容器内 `sha256sum /opt/xiaozhi-esp32-server/patches/aitoy_cost_guard.py` == `12e2468e…425b321`；
   - 启动日志 `预导入完成 8/8`、无 `partially initialized`、无 `-ERROR-`；
   - 单台预热 2 回合确认有音（现场纪律：先 1 台预热再全开）；
   - `.env` 档位未变（展位期保持 expo 档；压测/验收轮再切 acceptance 档）。
5. 回滚：用第 1 步的 `.bak` 覆盖回去 + 重启容器；或直接用本目录 `aitoy_cost_guard.v1-to-v2.diff` 反向还原（`verify_diff.py` 已证明该 diff 可双向逐字节还原）。

## 5. 目录清单

| 文件 | 大小 | 说明 |
|---|---|---|
| `aitoy_cost_guard.py` | 4,220 B | **云端 v2 原件**（本包主交付物，sha256 `12e2468e…`） |
| `aitoy_cost_guard.v1-to-v2.diff` | 3,205 B | v1→v2 unified diff（n=4，4 hunks，+40 −6），可 `git apply -p1` 或由 `verify_diff.py` 应用 |
| `smoke_test.py` | — | 离线冒烟自检（17 项，含 fail-closed） |
| `smoke_test.log` | — | 上述冒烟实跑输出（ALL PASS） |
| `verify_diff.py` | — | diff 双向保真校验（纯 Python，不依赖 git） |
| `SHA256SUMS.txt` | — | 上列文件 + 本 README + MANIFEST 的 sha256 |
| `MANIFEST.json` | — | 机器可读来源/哈希/取证/边界声明 |

## 6. 边界声明

- 本包**不写** `C:\AITOY\xiaozhi-server\patches\`（开发真源，入位由用户侧执行）。
- 本包**未改云端任何文件**：只读导出 `/opt/xiaozhi/patches/aitoy_cost_guard.py`，并在 `/tmp` 放了一份中转副本（`/tmp/cg2.py`，非挂载路径、不影响运行）。
- 收尾时若需清理中转副本：`rm -f /tmp/cg2.py`（可选）。
