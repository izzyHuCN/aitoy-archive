# 预导入 v9 归档（冷启动 import 竞态根治）

**一句话**：本目录归档的是云端 `sitecustomize.py` 里那段「启动期预导入 provider 模块」补丁（**v9**，sha256 `4af80682575f858f75f7f73134cddea8ae31bd4a5a63cb7fc3a9e86f7fd9ef2a`，22,887 B）及其工具与证据。
它修掉的是 **2026-10-13 00:04 轮 1 的冷启动竞态**：换档重建容器后 10 台设备同秒接入，**9 台全程无声**。

---

## 1. 症状（轮 1 实测，2026-10-13 00:04:13–00:34）

- 夹具侧：10 台中 **9 台零有音、ws_closed=9**；唯一抢到 import 的 zh-03 正常（103 回合 103/103 有音、e2e P50 1,694 ms）。
- 服务端 00:04:15 出现 9 条：
  ```
  core.connection-ERROR-实例化组件失败 / 初始化组件失败:
  partially initialized module 'core.providers.tts.REDACTED' has no attribute 'TTSProvider'
  (most likely due to a circular import)
  ```
- 机理：多台设备同秒接入触发各 provider 模块的**首次惰性 import**，并发导入窗口里模块处于半初始化状态被取用 ⇒ 该会话拿不到 TTS/ASR 类 ⇒ 全程无声。
- 排除项：配额拦截=0、熔断=0、close_client=0、DeepSeek 余额正常（17.26）。

## 2. 修复（`sitecustomize.py` 第 432–486 行 `_aitoy_preimport()`）

- **触发条件**：`os.getpid() == 1` 且 `AITOY_PREIMPORT != '0'` —— 只在本进程启动的**单线程早期**执行，早于任何连接。
- ① `sys.path` 兜底插入 `/opt/xiaozhi-esp32-server` 与 `os.getcwd()`：sitecustomize 运行在解释器启动早期，此时 `sys.path` 里没有应用根目录，直接 `__import__('core...')` 会报 `No module named 'core'`（v7 实测 0/8）。
- ② **显式预导入 8 个模块**：`core.providers.asr.base` / `core.providers.asr.REDACTED` / `core.providers.asr.qwen3_asr_flash` / `core.providers.tts.base` / `core.providers.tts.REDACTED` / `core.providers.tts.edge` / `core.providers.llm.openai` / `core.providers.llm.openai.openai`。
- ③ **v9 追加**：`pkgutil.walk_packages(core.providers.__path__, prefix='core.providers.')` 全量遍历并逐个 import（失败者忽略）——v8 只覆盖 asr/tts/llm，漏了 `core.providers.memory.nomem`，实测仍有 3 台 `partially initialized`。
- ④ **回退开关**：`AITOY_PREIMPORT=0` 即回到修复前行为。
- ⑤ 任何单模块失败只打印跳过、不抛异常，整段外层再包一层 try（启动永不被它拖死）。

## 3. 验证证据

| 证据 | 结果 |
|---|---|
| 冷启动不预热、10 路同秒接入 150s（v9 上线验证） | `partially initialized=0`、组件失败=0、**10 台全部有音**（修复前同条件 9/10 哑）→ 见验收报告 §6.12B |
| 生产冷启动日志（容器 StartedAt 2026-10-13T03:29:53Z = 11:29:53+08） | `从API读取配置` → `[aitoy] 预导入额外遍历 24 个 provider 模块（失败者忽略）` → `[aitoy] 预导入完成 8/8（AITOY_PREIMPORT=0 可关闭）` → `261013 11:29:54 …启动全局GC管理器` |
| 整段容器日志计数（22,428 行） | `partially initialized` = **0** 行；`初始化组件失败|实例化组件失败` = **0** 行；`预导入完成` = 2 次（01:21 / 11:29 两次启动） |
| 之后的现场验收（轮 2，2026-10-13 11:39–12:09，10 路 30 分钟） | 硬门 `Timed out waiting for the next audio` = 0、哑回合 3/1,055 = 0.28%，无一条导入竞态 |

原始摘录见 `evidence/startup-log-20261013-112954.txt`。

## 4. 哈希与回滚阶梯

| 版本 | 位置 | sha256 |
|---|---|---|
| v6（干净版） | `/opt/xiaozhi/backup/preimport-20261013-011323/sitecustomize.py.before` | `6b7d2cca354f7ec077be51346cf2792080924cd65e4d82346fd854c542b12915` |
| v7 | `/opt/xiaozhi/backup/preimport-20261013-011419/sitecustomize.py.before` | `fadb85e5a28e13f46f2664eebe5888355aff9a02fba2ff6a05ea23a37a6ad401` |
| v8 | `/opt/xiaozhi/backup/preimport-20261013-012129/sitecustomize.py.before` | `2dcc905c4be5ff37c755e68cda77aab556ad74811f378e28ca3700a5fd523f60` |
| **v9（现行）** | `/opt/xiaozhi/patches/sitecustomize.py`（= 本目录 `sitecustomize.py`，只读挂载到容器内 `/usr/local/lib/python3.10/site-packages/sitecustomize.py`） | `4af80682575f858f75f7f73134cddea8ae31bd4a5a63cb7fc3a9e86f7fd9ef2a` |

**回滚**：用上表任一 `*.before` 覆盖 `/opt/xiaozhi/patches/sitecustomize.py` 后重建/重启容器；或直接设 `AITOY_PREIMPORT=0` 关闭该功能（无需改文件）。
工具：`tools/9am-apply-preimport.sh`（`--check/--dry-run/--apply/--rollback`，含「最近 3 分钟无夹具接入」守卫、自动备份、容器内 AST/sha256/启动日志校验）、`tools/9an-race-verify.sh`（窗口内 `partially initialized=0` 且合成句>0 ⇒ PASS）。

## 5. 目录清单

| 文件 | 说明 |
|---|---|
| `sitecustomize.py` | v9 原件（生产运行时挂载的就是这一份，同哈希） |
| `tools/9am-apply-preimport.sh` | 预导入补丁的安装/回滚工具（云端 `/opt/xiaozhi/scripts/` 同名） |
| `tools/9an-race-verify.sh` | 竞态验证盒断言脚本（只读，`sudo bash …` 运行） |
| `evidence/startup-log-20261013-112954.txt` | 生产冷启动证据摘录 + 全日志计数 |
| `SHA256SUMS.txt` | 上列文件哈希 |
| `README.md` | 本文件 |

## 6. 边界声明

- 本目录是**只读归档**：运行时生效的文件是 `/opt/xiaozhi/patches/sitecustomize.py`，本目录不参与挂载。
- 归档动作**未重建容器、未修改任何运行文件**（仅 `cp` 出副本）。
- 与「大同步批次 A」的关系：预导入 v9 随批次 A 归档（用户 m01458 第 3 条）；本地仓库侧记录见 `docs/迁移交接与验收报告_20261010.md` §6.12B 与 §8 第 31 条。
