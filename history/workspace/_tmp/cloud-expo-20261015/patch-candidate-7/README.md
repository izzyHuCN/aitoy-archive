# 候选 7：get_weather 天气插件凭据注入（B1）—— 待批 diff 与 json 格式

> 状态：**已获用户批准（2026-10-13），已按 4 项收口改造部署脚本，进入部署执行。**
> 依据：用户批复「天气：选 B1」+ 独立复核通过后的「批准部署」；窗口 = 即批即办（云端空闲、压测轮未开）。

## 0. 制品与校验（大写十六进制，写法对齐 /opt/xiaozhi/patches/SHA256SUMS.v2.txt）

| 文件 | 说明 | sha256 |
|---|---|---|
| `sitecustomize.v10.py` | 待部署文件（29,144 B / 606 行 / 纯 LF） | `1893891C3D239CDCE4A94CB737D78A0CDC4043A13E1D1797EE1EFCE4D3C450D8` |
| `sitecustomize.v9.py` | 现网基线（与宿主 `/opt/xiaozhi/patches/sitecustomize.py` 逐字节相同） | `4AF80682575F858F75F7F73134CDDEA8AE31BD4A5A63CB7FC3A9E86F7FD9EF2A` |
| `0001-weather-credential-injection.diff` | 待批 diff（v9 → v10，7,526 B / 纯 LF / 2 hunks / +103 −1） | `9E3CDC7B8DE8B528A401F3D09285A18D5011BF05DF020B11DFD8CCE535E97EE1` |
| `aitoy_weather.json.example` | 凭证文件格式示例（**不含真实 key**） | 见 `SHA256SUMS.txt` |
| `_offline_test/offline_verify_weather.py` + `verify.log` | 离线验证器与 27/27 全绿日志 | 见 `SHA256SUMS.txt` |
| `deploy/_b7_deploy.sh` `_b7_verify.sh` `_b7_rollback.sh` | 批准后使用的部署 / 验证 / 回滚脚本 | 见 `SHA256SUMS.txt` |

## 1. 一句话

在**不改容器、不改上游代码、不重建镜像**的前提下，让云端 app 的 get_weather 插件用上你自己的和风账号：
在既有 `sitecustomize.py`（v9 → v10）末尾追加一段「PID 1 启动期注入」代码，配一个宿主可写的凭证 json。

## 2. 为什么必须这么做（根因，均为实测）

1. 云端 app 的配置来自 manager API：`config/config_loader.get_config_from_api_async` **只保留** `manager-api` / `server` / `prompt_template`，本地 `config.yaml` 的 `plugins` 段被整体丢弃。
2. manager 侧 payload 由 **Redis 缓存 + 硬编码键集合**构建 ⇒ 往 `sys_params` 插 `plugins.get_weather.*` 也进不了 payload —— 这正是上一轮「插两行又回滚」的原因：接口 HTTP 200，但 payload `has_plugins=False`（已做基线比对，回滚后与插入前一致）。
3. 因此插件只能落到上游内置的演示凭证：容器内实测 **HTTP 401 Authentication failed**，天气播报失败。

## 3. 补丁改了什么（v9 → v10，只有 2 个 hunk）

- **Hunk 1（docstring）**：第 19 行「不 import 任何业务模块」补上 v10 例外（仅当凭证文件存在时，PID 1 启动期 import `plugins_func`）；追加 v10 说明段（根因 / 做法 / 开关 / 回滚）。
- **Hunk 2（文件末尾新增）**：v9 原有行为**零改动**，只新增
  - 常量 `_AITOY_WEATHER_FILE = /opt/xiaozhi-esp32-server/data/aitoy_weather.json`
    （= 宿主 `/opt/xiaozhi/data/aitoy_weather.json`，compose 中该挂载 **rw=true**，持久可写）
  - `_aitoy_weather_read(path)`：读 + 校验（顶层须 JSON 对象；`api_host`/`api_key` 必须是非空字符串；未知字段忽略）
  - `_aitoy_weather_install()`：PID 1 启动期执行，注入**两条调用路径**
    ① `plugins_func.functions.get_weather.get_weather` 模块属性
       （依据：`core/utils/prompt_manager.py:178` 在函数体内 `from plugins_func.functions.get_weather import get_weather`）
    ② `plugins_func.register.all_function_registry['get_weather'].func`
       （依据：`register_function` 存入的是同一个 `FunctionItem` 对象引用 ⇒ 改 `.func` 对已建注册表同样生效）
  - 包装器每次调用前用 `setdefault` 把 `plugins.get_weather` 兜底写进 `conn.config`（**不覆盖已有值**），因此「全局配置」与「按设备取回的 agent 配置」两条来源都能生效
  - 调用点 `if os.getpid() == 1:` + `try/except`（**fail-open**：最坏情况 = 与今天完全一样，只多一行日志）
  - 日志脱敏：只打印 host 与 key 长度，**不打印 key**
- **开关**：`AITOY_WEATHER_CONFIG=0` 关闭本项（默认开）；`AITOY_WEATHER_FILE` 换凭证路径（干跑即靠它指向 /tmp）。
- **回滚**：删掉 json 即回落插件内置默认（**无需回滚代码**）；彻底回滚 = 恢复 v9 文件 + 重启容器（脚本 `deploy/_b7_rollback.sh`）。

## 4. 凭证文件格式（部署位置：宿主 `/opt/xiaozhi/data/aitoy_weather.json`，权限 600 root）

```json
{
  "api_host": "REDACTEDatherapi.com",
  "api_key": "REDACTED"
}
```

- **必填**：`api_host`、`api_key`（非空字符串，前后空白自动 trim）。
- **只写两键**（收口要求）：不写 `default_location`，定位交给插件内置默认「广州」兜底；部署脚本会硬断言
  JSON 顶层恰好两个键、且不含 `default_location`。
- 未知字段忽略；文件缺失 / 顶层非对象 / 缺必填字段 ⇒ **不注入**并打印一行说明（fail-open），服务照常启动。
- 真实 key 只存在于本次部署的临时上传件中，**不进本制品包、不入库**（包内 `.example` 是占位示例）。

## 5. 部署（批准后、随重启窗口一次做，排压测轮之外）

`deploy/_b7_deploy.sh` 已写好，流程 = ① 校验上传件与现网文件 sha256 ② 备份现网 v9 到
`/opt/xiaozhi/backup/sitecustomize-v9-<时间戳>/` ③ `install -m 644 root:root` 覆盖 v10 ④ 写凭证
`install -m 600 root:root` ⑤ `docker restart xiaozhi-esp32-server` ⑥ 从启动日志核对注入行 ⑦ 容器内探针
⑧ 核对档位环境未漂移 ⑨ 清理 /tmp。部署后**先 1 台预热确认有音再全开**（现场 SOP，间隔 ≥10 s）。

**三项硬断言（失败即打印 `VERIFY_FAIL` 并 exit 1，不在半途继续）**
1. 上传件 sha256 == v10 `1893891c…450d8`；现网 `/opt/xiaozhi/patches/sitecustomize.py` sha256 == v9 `4af80682…f9ef2a`
   （不符即停，防带漂移部署）。
2. 备份文件 sha256 == v9；安装后文件 sha256 == v10（逐处比对，不是只打印）。
3. 凭证 JSON：顶层恰好 2 键、含 `api_host`/`api_key`、不含 `default_location`。

**换 inode 分支（历史坑 #3）**：`sitecustomize.py` 是**文件级只读 bind mount**，`install` 覆盖宿主文件会换 inode，
容器若仍持有旧 inode 则重启后不生效（表现：无 `[aitoy-weather]` 注入行、容器内探针报 v9 行为）。
此时**不再反复硬重启**，脚本自动改走
`sudo docker compose -f /opt/xiaozhi/docker-compose.cloud.yml up -d --force-recreate xiaozhi-esp32-server`
（project=`xiaozhi`，working_dir=`/opt/xiaozhi`），重建后再跑一次探针，仍不生效才判失败。

**档位保护**：重启/重建前后各取一次 `docker inspect` 的 `AITOY_*` 环境，比对不一致即判失败
（防止重建时档位 caps 被静默换掉）。

## 6. 生效验证（`deploy/_b7_verify.sh`，只读可重复）

- **注意**：`docker exec` 起的新进程 pid≠1，启动期注入**不会**自动执行，所以验证脚本内的探针**显式调用**
  `sitecustomize._aitoy_weather_install()` 再读钩子状态；PID 1 是否真的注入以**启动日志行**为准。
- 启动日志应出现：
  `[aitoy-weather] 已注入 host=<你的域名> key=<已设置 32 字符> 字段=api_host,api_key,default_location 钩子=module+registry`
- 出现 `未注入：<路径> 不存在` ⇒ 凭证文件没就位（服务不受影响）。
- 出现 `注入整体失败（fail-open）` ⇒ 看其后一行原因；服务仍按 v9 行为运行。
- 现场验证：1 台设备问「今天天气怎么样」→ 有正确播报即通过 → 再全开。
- **部署后实测（2026-10-13 15:37）**：实际注入行 = `[aitoy-weather] 已注入 host=REDACTEDatherapi.com key=<已设置 32 字符> 字段=api_host,api_key 钩子=module+registry`（两键收口后字段列表为两项，定位交给插件内置「广州」兜底）；容器内探针 `PROBE pid=420 … module_hooked=True registry_hooked=True iscoroutine=True`；宿主归档与证据见 `/opt/xiaozhi/archive/patch-candidate-7-20261013/`。

## 7. 本包已完成的验证（证据）

1. **离线单测 27/27 全绿**（`_offline_test/verify.log`）：以非 PID 1 加载 v10 + **真实上游 `register.py`**，覆盖
   S0 文档/结构静态断言、S1 导入期不 import 业务模块、S2 文件缺失、S3 开关关闭、S4 注入+双钩子+日志脱敏、
   S5 空 conn 注入、S6 已有值不被覆盖、S7 `conn.config` 为 None / 非 dict 两类边界、S8 幂等、S9 default_location 可选、
   S10 缺 api_key、S11 坏 JSON、S12 顶层非对象、S13 全流程 stdout 无密钥明文。
2. **diff 双向字节校验**：`git apply --check -p1` 通过；apply 后与 v10 **逐字节相等**；在 v10 上 reverse 后与 v9 **逐字节相等**；在 v9 上 reverse-check 如期拒绝。
3. **容器内真实干跑（未重启、未改动服务、未触碰运行中的进程）**——在**真实上游代码**上：
   ```
   [1] 候选模块已加载 pid=1140 ... 环境覆盖=/tmp/aitoy_weather.dryrun.json
   [aitoy-weather] 已注入 host=REDACTEDatherapi.com key=<已设置 32 字符> 字段=api_host,api_key,default_location 钩子=module+registry
   [2] install_rv=True module_hooked=True registry_hooked=True iscoroutine=True sig=(conn: 'ConnectionHandler', location: str = None, lang: str = 'zh_CN')
   [3] 注册表项 name='get_weather' type='SYSTEM_CTL' desc_len=2 registry_size=1 keys=['get_weather']
   [4] 凭证解析 keys=['api_host', 'api_key', 'default_location'] host=REDACTEDatherapi.com key_len=32
   ```
4. **凭据有效性**：容器内用同一份凭证真实调用和风 geo 接口 → `HTTP=200 code=200 name=广州 id=101280101`
   （对照：上游演示凭证为 HTTP 401 Authentication failed）。
5. 干跑用的临时件（容器 /tmp 与宿主 /tmp）**已全部清除**，容器未重启。

## 8. 风险与边界

- 生效前提是**容器重启**（sitecustomize 只在进程启动时被 `site` 导入），因此必须放进重启窗口；替换的是只读挂载源文件，需要 sudo。
- 若日后 manager 侧开始下发 `plugins` 段：包装器用 `setdefault`，**不覆盖**下发值；若上游改函数名/签名，包装器仍以位置参数调用原函数，签名未变即安全。
- key 明文落盘于宿主 `/opt/xiaozhi/data/aitoy_weather.json`（600 root），与其它线上凭证同级；日志与制品包均不含 key。
- 和风免费额度对本用途充足（插件自带 `CacheType.WEATHER` 缓存）。

## 9. 批准与 4 项收口落点

批准记录：用户 2026-10-13 独立复核（diff 端点 git blob 对账、逐 hunk 应用逐字节相等、三方哈希一致、代码审读）后
**批准部署**，窗口 = 即批即办。4 项收口落点：

| 收口 | 落点 |
|---|---|
| ① 硬断言 | `deploy/_b7_deploy.sh` 第 0/1/2 段：上传件、现网基线、备份、安装后四处 sha256 全部自动比对，失败 `VERIFY_FAIL` + `exit 1` |
| ② 换 inode 分支 | `deploy/_b7_deploy.sh` 第 6 段：探针/日志不过 → `docker compose up -d --force-recreate` → 再次探针；README 第 5 节记录成因 |
| ③ 镜像漂移回灌 | 本地镜像 `cloud-deploy/docker-compose.cloud.yml` 补 `./patches/sitecustomize.py:/usr/local/lib/python3.10/site-packages/sitecustomize.py:ro`，并把 `./data` 挂载显式标 `:rw`（凭证与账本落点）；台账同步 |
| ④ 两键 json | 凭证只写 `api_host`/`api_key`；脚本硬断言键数与键名 |

---
附：`gitrepo/` 与 `gitrepo2/` 是本次做 diff 双向校验用的临时 git 仓库（`gitrepo` 是行尾陷阱的失败副本），不属于交付物，可随时删除。
