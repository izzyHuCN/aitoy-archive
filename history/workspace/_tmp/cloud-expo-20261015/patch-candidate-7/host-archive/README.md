# 候选 7：get_weather 天气插件凭据注入（B1）

> 状态：**已部署并生效（2026-10-13 15:37，宿主挂载件 v10 + PID 1 启动期注入）**；本归档为部署后留档。
> 批准依据：用户 2026-10-13 独立复核（diff 端点 git blob 对账 fd0153f→79793aa；纯 Python 逐 hunk 应用 == v10 逐字节 29144 B；三方哈希与 README 一致；代码审读 append-only / 双路径 / fail-open / 脱敏）后**批准部署**；窗口 = 即批即办（云端空闲、压测轮未开）。

## 目的

上游 app 的插件配置来自 manager API：`config/config_loader.get_config_from_api_async` **只保留** `manager-api`/`server`/`prompt_template`，本地 `config.yaml` 的 `plugins` 段被整体丢弃；manager 侧 payload 由 **Redis 缓存 + 硬编码键集合**构建，故往 `sys_params` 插 `plugins.get_weather.*` 也进不了 payload（接口 HTTP 200 但 `has_plugins=False`，已实测插入→回滚复原）。结果 get_weather 只能落到上游内置演示凭证：容器内实测 **HTTP 401 Authentication failed**，天气播报失败。

本补丁在**不改容器、不改上游代码、不重建镜像**的前提下，让云端 app 用上自有和风账号：
在既有 `sitecustomize.py`（v9 → v10）末尾追加一段「PID 1 启动期注入」代码，配一个宿主可写的凭证 json（`/opt/xiaozhi/data/aitoy_weather.json`，compose 中该挂载 rw=true）。

## 改动（v9 → v10，2 hunks，+103 −1，纯 LF）

- **Hunk 1（`@@ -15,9 +15,17 @@`，docstring）**：第 19 行「不 import 任何业务模块」补上 v10 例外（仅当凭证文件存在时，PID 1 启动期 import `plugins_func`）；追加 v10 说明段（根因 / 做法 / 开关 / 回滚）。
- **Hunk 2（`@@ -483,4 +491,115 @@`，文件末尾新增）**：v9 原有行为**零改动**，只新增
  - 常量 `_AITOY_WEATHER_FILE = "/opt/xiaozhi-esp32-server/data/aitoy_weather.json"`、`_AITOY_WEATHER_KEYS = ("api_host", "api_key", "default_location")`
  - `_aitoy_weather_read(path)`：顶层须 dict、逐键 strip、缺 api_host/api_key 抛 `ValueError("api_host 与 api_key 必须是非空字符串")`、未知字段忽略
  - `_aitoy_weather_install()`：注入**两条调用路径**
    ① `plugins_func.functions.get_weather.get_weather` 模块属性（依据：`core/utils/prompt_manager.py:178` 在函数体内 `from plugins_func.functions.get_weather import get_weather`）
    ② `plugins_func.register.all_function_registry['get_weather'].func`（依据：`register_function` 存入的是同一个 `FunctionItem` 对象引用）
  - 包装器 `async def get_weather(conn, location=None, lang="zh_CN")` → `return await _orig(conn, location, lang)`；每次调用前用 `setdefault` 把 `plugins.get_weather` 兜底写进 `conn.config`（**不覆盖已有值**，且 `isinstance(conn.config, dict)` 守卫）；幂等判据 `getattr(_orig, "_aitoy_weather_wrapped", False)`
  - 调用点 `if os.getpid() == 1:` + `try/except`（**fail-open**：最坏情况 = 与今天完全一样，只多一行日志）；日志脱敏（只打 host 与 key 长度，不打 key）
  - **开关**：`AITOY_WEATHER_CONFIG=0` 关闭本项（默认开）；`AITOY_WEATHER_FILE` 换凭证路径（干跑即靠它指向 /tmp）
  - **回滚**：删掉 json 即回落插件内置默认（**无需回滚代码**）；彻底回滚 = 恢复 v9 文件 + 重启容器（`deploy/_b7_rollback.sh full`）

## 哈希（大写十六进制）

| 文件 | 说明 | sha256 |
|---|---|---|
| `after/sitecustomize.py`（= `sitecustomize.v10.py`） | 部署件（29,144 B / 606 行 / 纯 LF） | `1893891C3D239CDCE4A94CB737D78A0CDC4043A13E1D1797EE1EFCE4D3C450D8` |
| `before/sitecustomize.py`（= `sitecustomize.v9.py`） | 部署前基线（22,887 B） | `4AF80682575F858F75F7F73134CDDEA8AE31BD4A5A63CB7FC3A9E86F7FD9EF2A` |
| `0001-weather-credential-injection.diff` | v9 → v10 diff（7,526 B / 2 hunks） | `9E3CDC7B8DE8B528A401F3D09285A18D5011BF05DF020B11DFD8CCE535E97EE1` |
| `/opt/xiaozhi/data/aitoy_weather.json` | 部署期写入的凭证（90 B / root:root / 600） | `547AA286427AC32C89C12C8EFCD57780D8A027CAF19DDE0767FB3D770C42D917`（**真实 key 不入本归档**，归档内只有 `.example` 占位） |

## 部署命令（已执行 2026-10-13 15:37，全程一次通过）

1. 上传件 → 宿主 `/tmp`：`scp -i <key> sitecustomize.v10.py aitoy_weather.json ecs-user@8.138.210.26:/tmp/`
2. `sudo bash /tmp/_b7_deploy.sh`（本地 `deploy/_b7_deploy.sh`，5,035 B，8 段）
3. 实测要点：现网 v9 sha 校验 OK → 备份 `/opt/xiaozhi/backup/sitecustomize-v9-20261013-153752/sitecustomize.py` = v9 → `install -m 644 root:root` 后 = v10 → 凭证 `install -m 600 root:root` 90 B → `docker restart xiaozhi-esp32-server` 后 running (healthy) → 启动日志出现注入行 → 容器内探针 `PROBE … module_hooked=True registry_hooked=True` → 重启前后 `AITOY_*` 环境逐字一致 → `/tmp` 已清。**未触发 force-recreate 分支**（日志与探针一次通过）。
4. 部署后按现场 SOP：**先 1 台预热确认有音，再全开**（间隔 ≥10 s）。

> 执行件留档：`deploy/_b7_deploy.sh`（5,035 B / sha256 `6a2227285b45d554cf25da05d6d62ae6129ac5a050f34c2ef725f8ee179f4bf0`）、`deploy/_b7_verify.sh`（2,324 B / `df738416…`）、`deploy/_b7_rollback.sh`（923 B / `f30b19ab…`）为**上传后执行的本地副本**（host `/tmp` 副本已由脚本第 8 段清理），随提交包（本地 `patch-candidate-7/`）保存，哈希见 `before-SHA256SUMS.txt`。

**三项硬断言（脚本内，失败打印 `VERIFY_FAIL` 并 exit 1）**：上传件/现网基线/备份/安装后四处 sha256 自动比对；换 inode 分支（历史坑 #3）写成自动转 `docker compose -f /opt/xiaozhi/docker-compose.cloud.yml up -d --force-recreate xiaozhi-esp32-server` 再验；`AITOY_*` 档位环境前后比对防 caps 漂移。

## 生效证据（本归档 evidence/）

- `evidence/post-deploy-20261013-155105.txt`：宿主 `/opt/xiaozhi/patches/sitecustomize.py` = v10、**容器内**同路径同哈希、备份 = v9、凭证 stat+sha、容器 `status=running health=healthy restarts=0 oom=false`、PID 1 启动日志行、
  容器内探针 `PROBE pid=420 host=REDACTEDatherapi.com key_len=32 install_rv=True module_hooked=True registry_hooked=True iscoroutine=True`、
  完整 `AITOY_*` 环境清单、**重启后 40 分钟窗口计数 `weather_info_fail=0` / `get_weather_error=0` / `auth_failed=0` / `traceback=0`**。
- `evidence/three-lang-weather-check-20261013.txt`：部署后三语天气抽查（zh/en/es 各一问，覆盖 prompt 构建与 LLM function-call **两条路径**），全部出答、无 401。
- 提交包侧（本地 `patch-candidate-7/`，不在本归档）：离线单测 **27/27 全绿**（`_offline_test/verify.log`）；diff 双向字节校验（`git apply --check -p1` 通过、apply 后与 v10 逐字节相等、reverse 后与 v9 逐字节相等）；凭证真伪实测 `HTTP=200 code=200 name=广州 id=101280101`。

## 回滚

1. **只停用（保留代码）**：`sudo mv /opt/xiaozhi/data/aitoy_weather.json /opt/xiaozhi/data/aitoy_weather.json.disabled-<ts> && sudo docker restart xiaozhi-esp32-server` → 回落上游内置凭证（= 部署前行为）。等价于 `deploy/_b7_rollback.sh`（默认模式）。
2. **完整回滚**：`deploy/_b7_rollback.sh full` = 取最近一份 `/opt/xiaozhi/backup/sitecustomize-v9-*` 覆盖 `/opt/xiaozhi/patches/sitecustomize.py`（校验 sha 回到 `4af80682…`）后重启；若容器仍持旧 inode 再走 force-recreate。
3. 本归档含真实 key 的文件为 **0 个**（凭证只在宿主 600 文件里；证据文本只出现 host 与 key 长度）。

## 归档校验

`cd /opt/xiaozhi/archive/patch-candidate-7-20261013 && sha256sum -c SHA256SUMS.txt`（相对路径清单）。
`before-SHA256SUMS.txt` = **提交包**（本地 `patch-candidate-7/`）文件清单，用于回溯，非本目录内容；其中 `README.md`（`afcae30c…`）是**部署后补注了「实测注入行 / 探针」一句**的版本 —— 部署件本身（`sitecustomize.v10.py` `1893891c…`、v9 `4af80682…`、diff `9e3cdc7b…`）与批准时逐字节一致，未作任何改动。
