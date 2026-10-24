# 圣诞小矮人英文板：云端绑定切到 ag_gnome_r10_en（执行记录）

日期：2026-10-15（Asia/Shanghai；执行窗口 02:03–02:05）  目标设备：MAC `d0:cf:13:31:64:4c`（`dev_d0cf1331644c`，原骷髅 r31 台架板，已改烧 gnome_r10/en io14off）

范围：只动这一行设备绑定；未动其它设备/agent、未动音乐模块、未动 compose、未重启任何容器、未碰板侧。

## 1. 改前 / 改后回读（同一 SQL）

```sql
SELECT id, mac_address, agent_id FROM ai_device WHERE mac_address='d0:cf:13:31:64:4c';
```

| | id | mac_address | agent_id |
| --- | --- | --- | --- |
| 改前 | dev_d0cf1331644c | d0:cf:13:31:64:4c | **ag_gnome_r10_en** |
| 改后 | dev_d0cf1331644c | d0:cf:13:31:64:4c | **ag_gnome_r10_en** |

**结论：值在本次操作前就已经是目标值**，UPDATE 是空操作（`ROW_COUNT()=0`，按要求以回读值为准，不是失败）。

## 2. 实际执行的 UPDATE（带 agent 存在性守卫，单行）

```sql
UPDATE ai_device d JOIN ai_agent a ON a.id='ag_gnome_r10_en'
  SET d.agent_id='ag_gnome_r10_en'
  WHERE d.mac_address='d0:cf:13:31:64:4c';
SELECT ROW_COUNT() AS row_count_after_update;   -- 0
```

JOIN `ai_agent` 的作用：agent 不存在时不会写任何行（避免留下悬空绑定）。

## 3. agent 存在性 + 顺带只读值（步骤 5）

| 字段 | 值 |
| --- | --- |
| `ai_agent.id` | `ag_gnome_r10_en`（存在 ✓） |
| `agent_name` | `Christmas Gnome·English`（HEX `4368726973746D617320476E6F6D65C2B7456E676C697368`，中间是 U+00B7 `·`） |
| **`chat_history_conf`** | **0** |
| **`mem_model_id`** | **Memory_nomem** |

## 4. 范围核对（只读）

| 指标 | 值 |
| --- | --- |
| `ai_device` 总行数 | 17 |
| 绑定到 `ag_gnome_r10_en` 的行数 | 1（即本设备） |
| 该 MAC 的行数 / 去重 id 数 | 1 / 1 |

## 5. 缓存：需要失效吗 —— 不需要（附证据）

只读侦察（密码从 `/opt/xiaozhi/.env` 取，未回显）：

- `PING` → `PONG`，`DBSIZE` = **14**。
- 键名含 `device` 的只有两个：`agent:device:lastConnected:ag_gnome_r10_en`、`agent:device:lastConnected:ag_rabbit_r26_zh`。
- `agent:device:lastConnected:ag_gnome_r10_en`：类型 string，值 `["java.util.Date",1792000577344]` = **2026-10-15 01:56:17.344 +08**，TTL ≈ 85907s（≈23.9h）。
- 按本设备 id（`dev_d0cf1331644c`）与 MAC（三种写法）扫描：**0 命中** —— 没有以设备为键的绑定缓存。

判定：这两个键是 Java 侧按 agent 维护的「最后连接时间」派生缓存（源自 `ai_device.last_connected_at`，每次设备签到刷新），既不承载绑定关系、也不以本设备为键；**本设备的最近签到时刻已经落在 gnome agent 的那个键里**（01:56:17.344 与 DB 的 01:56:17 同刻），说明云侧本来就把这块板算在 `ag_gnome_r10_en` 下。语音服务在每次设备建立连接时从库里取绑定，因此**未做任何缓存失效**（删它只会清掉一个会自动恢复的展示值）。

## 6. 板侧签到证据（只读日志）

- `xiaozhi-esp32-server-web` 近 4h 只对该设备有 3 次 `DeviceDao.updateById`：`2026-10-15 01:54:20.143`、`01:56:05.492`、`01:56:17.339`，参数形如 `(last_connected_at, 2.0.5, null, …, dev_d0cf1331644c)` —— 只写连接时间/版本，日志中没有任何改写 `agent_id` 的语句。
- `ai_device` 行快照：`board=esp-spot`、`app_version=2.0.5`、`last_connected_at=2026-10-15 01:56:17`、`create_date=2026-09-22 22:39:47`、`update_date=2026-10-15 01:56:17`（create 时间即原骷髅时期的老注册行，本次操作没有新增行）。

## 7. 边界复核（操作后重算）

| 项 | 值 | 结论 |
| --- | --- | --- |
| 生产音乐模块（宿主） | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0` | 未变（gain 0.25 随之未变） |
| 生产音乐模块（容器内挂载点） | 同上 | 未变 |
| compose `/opt/xiaozhi/docker-compose.cloud.yml` | `6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7` | 未变 |
| 容器 | db `Up 4 days`、redis `Up 4 days`、server `Up 8 hours`、web `Up 31 hours` | 未重启 |

## 8. 附带口径与限制

- MySQL 不保留行级变更历史，**无法证明** `agent_id` 是何时/由谁从旧值改为 `ag_gnome_r10_en` 的；能证明的只有：本次操作前它已经是目标值、操作后依旧是、且操作只可能影响这一行。
- 绑定在「设备下次建立会话」时生效；本设备云侧已按 gnome agent 记签到，故无需重启容器或让板子重连。
- 本次使用的远端脚本（宿主 `/tmp/_mv11/`，本地 `_deploy-20261015/` 同名）：`_gnome_bind_pre.sh`（只读回读）、`_gnome_bind_apply.sh`（守卫 UPDATE + 回读 + 范围核对）、`_gnome_bind_redis.sh`（缓存侦察）、`_gnome_bind_row.sh`（行快照 + 日志聚合）。
