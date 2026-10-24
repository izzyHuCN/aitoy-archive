### 2026-09-29T02:20:32.004Z user
<teammate-message teammate_id="team-lead" summary="阅读接口与固件技术文档">
阅读 C:\AITOY\app 下的技术文档和数据文件，提取编写 CLAUDE.md 所需的技术架构信息。搜索广度：medium。

需要阅读的文件：
1. C:\AITOY\app\02_接口清单.md（API 接口清单，最重要）
2. C:\AITOY\app\03_固件改动_BLE配网.md（BLE 配网固件改动）
3. C:\AITOY\app\04_产品目录.md
4. C:\AITOY\app\06_素材与待补清单.md
5. C:\AITOY\app\data\products.json（只看结构和前几条记录，不要全部读完，用 head 或读取前 100 行）
6. C:\AITOY\app\assets\brand\palette.md 和 C:\AITOY\app\assets\brand\图标与启动图规格.md

请提取并返回：
1. 后端 API 的基地址、认证方式、接口分组（例如设备控制、用户、配网等分别有哪些端点）——列出主要端点路径和用途
2. BLE 配网协议细节：服务 UUID、特征值 UUID、数据帧格式、配网流程步骤
3. 产品目录数据结构（products.json 的字段定义）
4. 品牌设计规范：色彩 palette 的具体色值、字体、图标规格
5. 素材清单中提到的资源文件路径约定（assets 目录组织方式）
6. 文档中提到的任何技术约束、协议版本、硬件型号
7. 这些文档与 flutter_app 目录的关系（是同一仓库的文档吗？notes 里提到的路径与 flutter_app/lib 是否对应）

请给出具体路径、UUID、URL、色值等硬数据，这些将用于编写 CLAUDE.md。同时注明每份文档的用途一句话。
</teammate-message>

### 2026-09-29T02:20:32.008Z user
<system-reminder>
Other agents active in this session, addressable via SendMessage({to: name, message}): main, docs-explorer, flutter-explorer.
</system-reminder>

### 2026-09-29T02:20:33.485Z assistant
我将并行读取指定的技术文档和数据文件。

### 2026-09-29T02:20:35.315Z assistant
继续读取 products.json 结构与品牌规范文件。

### 2026-09-29T02:20:37.427Z assistant
补充确认文档与 flutter_app 的目录关系。

### 2026-09-29T02:21:24.372Z assistant
已完成全部指定文档的阅读。以下是提取的硬数据。

---

## 0. 文档与仓库关系（先回答第 7 问）

**是同一套**。`C:\AITOY\app` 是「App 交接包」，结构为：

```
C:\AITOY\app\
├── 00_交接文档_App.md / 01_需求与设计.md / 02_接口清单.md
├── 03_固件改动_BLE配网.md / 04_产品目录.md / 05_给接手的AI_任务清单.md
├── 06_素材与待补清单.md / README.md
├── assets\  (brand\ logo.png + logo_original.png + palette.md + 图标与启动图规格.md；products\ row05..row30.png)
├── data\    (products.json)
└── flutter_app\  ← 实际 Flutter 工程骨架
```

- 根目录 `C:\AITOY\app` **不是 git 仓库**（环境探测已确认）。
- **文档里的路径就是 flutter_app 的路径**。`palette.md` 第 4 节原文写「直接把这张表抄进 `flutter_app/lib/theme/app_theme.dart` 的 `AppColors`」，该文件实际存在：`C:\AITOY\app\flutter_app\lib\theme\app_theme.dart`。
- **assets 与 data 是双份拷贝，必须同步**：`C:\AITOY\app\assets\*` 与 `C:\AITOY\app\flutter_app\assets\*` 文件字节数完全一致（logo.png 均 501223 B），`app\data\products.json` 与 `app\flutter_app\data\products.json` 均为 50297 B。改一处必须改另一处。
- `flutter_app\android\app\src\main\res\` **尚未生成**（本机未装 Flutter，未执行 `flutter create`），图标规格文档已就此写明「res/ 目录骨架里没有预置」。
- lib 骨架已存在：`api\{api_client.dart,models.dart}`、`pages\{about,add_device,login,my_products,product_detail,remote,settings}_page.dart`、`services\{ble_service.dart,storage.dart}`、`theme\app_theme.dart`、`widgets\todo_placeholder.dart`、`main.dart`。
- pubspec 关键值：`name: xingyou_app`、`version: 0.1.0+1`、`sdk: '>=3.0.0 <4.0.0'`、`flutter: '>=3.10.0'`；依赖 `flutter_blue_plus: ^1.32.0`、`flutter_secure_storage: ^9.0.0`、`flutter_lints: ^3.0.0`。
- pubspec 资源声明（第 96-100 行）：`assets/brand/`、`assets/products/`、`data/`。

**每份文档一句话用途**

| 文档 | 用途 |
|---|---|
| `02_接口清单.md` | App↔云端接口全清单：30 条已存在 + 10 条必须新增 + 联调地址 + 上线安全检查单 |
| `03_固件改动_BLE配网.md` | 固件侧 BLE 配网改造方案：现状盘点、文件改动清单、协议约定、29 条验收判据、风险 |
| `04_产品目录.md` | 商品目录权威口径：2 产品线 / 26 型号 / 30 SKU / 90 agent，编号规则与字段说明 |
| `06_素材与待补清单.md` | 缺什么·缺了会怎样·找谁要，按 ★ 优先级排列 |
| `assets\brand\palette.md` | 从 logo 像素实测取色的品牌色板 + WCAG 对比度实测 + Flutter Token 表 |
| `assets\brand\图标与启动图规格.md` | App 图标与启动图导出规格（Android 自适应 / iOS 18 三变体 / Splash） |
| `data\products.json` | 机器可读产品目录，App 离线渲染用 |

---

## 1. 后端 API

### 基地址与端口

| 端口 | 服务 | App 可用性 |
|---|---|---|
| **8002** | 智控台 `xiaozhi-esp32-server-web`（nginx → Java） | ✅ **App 只连这个**，`context-path = /xiaozhi` |
| 8000 | 语音服务 `xiaozhi-esp32-server`（Python） | ❌ 设备 WS 用：`ws://<host>:8000/xiaozhi/v1/` |
| 8003 | Java 内部端口（nginx 上游） | ❌ 直连会绕过限流/鉴权 |
| 3306 / 6379 | MySQL / Redis | ❌ 仅内网 |

```
本地 Docker ： http://<本机IP>:8002/xiaozhi
云服务器    ： http://<公网IP>:8002/xiaozhi
（上线目标）： https://<域名>/xiaozhi
```

平台差异：真机 `http://<局域网IP>:8002/xiaozhi`；Android 模拟器 `http://10.0.2.2:8002/xiaozhi`；iOS 模拟器 `http://127.0.0.1:8002/xiaozhi`。

### 鉴权

- 机制 **Apache Shiro + JWT**；请求头 `Authorization: Bearer <token>`；token 来自 `POST /user/login`。
- 匿名白名单：`/ota/**`、`/user/login`、`/user/register`、`/user/captcha`、`/user/pub-config`、`/user/retrieve-password`、`/user/smsVerification`、`/agent/chat-history/report`、`/agent/chat-history/download/**`、`/agent/play/**`。
- 响应包体：`{ "code": 0, "msg": "success", "data": {...} }`；`0` 成功、`400` 参数错、`401/403` 清 token 回登录页、`500` 重试。**代码里按「非 0 即失败」写，不要写死数字**（上游约定，未逐条实测）。
- 已知事实：设备侧不带 token 表现为连接被拒（客户端只见 **1000 关闭**）——401 是「静默拒绝」风格，**必须显式处理 401，不能只靠超时**。

### 已存在 30 条（前缀统一 `http://<host>:8002/xiaozhi`）

账号 8 条：

| # | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| A1 | `/user/login` | POST | 匿名 | 登录换 token |
| A2 | `/user/register` | POST | 匿名 | 注册 |
| A3 | `/user/captcha` | GET | 匿名 | 图形验证码 |
| A4 | `/user/pub-config` | GET | 匿名 | 公开配置（App 启动先拉） |
| A5 | `/user/info` | GET | token | 当前用户 |
| A6 | `/user/change-password` | POST | token | 改密码 |
| A7 | `/user/retrieve-password` | POST | 匿名 | 找回密码 |
| A8 | `/user/smsVerification` | POST | 匿名 | 发短信验证码 |

智能体 9 条：`/agent/list`(B1)、`/agent/all`(B2，App 选角色)、`/agent/{id}`(B3)、`/agent/{id}/sessions`(B4)、`/agent/{id}/chat-history/{sessionId}`(B5)、`/agent/{id}/chat-history/user`(B6)、`/agent/{id}/chat-history/audio`(B7)、`/agent/saveMemory/{macAddress}`(B8,POST)、`/agent/play/{uuid}`(B9，**匿名**)。

设备 8 条：`/device/bind/{agentId}`(C1,POST)、`/device/bind/{agentId}/{deviceCode}`(C2,POST，**当前唯一能跑通添加设备的路径**)、`/device/unbind`(C3)、`/device/manual-add`(C4)、`/device/update/{id}`(C5)、`/device/address-book/{macAddress}`(C6)、`/device/tools/list/{deviceId}`(C7)、`/device/tools/call/{deviceId}`(C8)。

对话历史 4 条：`/agent/chat-history`(D1)、`/agent/chat-history/report`(D2,匿名,设备用)、`/agent/chat-history/download/{uuid}/current`(D3,匿名)、`/agent/chat-history/download/{uuid}/previous`(D4,匿名)。

OTA 1 条：`/ota/`(E1,GET/POST,匿名)，需 `Device-Id`(MAC) + `Client-Id` 头。响应含 `firmware`、`activation{code(6位数字),message,challenge,timeout_ms}`、`websocket.url`、`server_time`。**App 不得直接调 `/ota/`**。

### 必须新增 10 条

| # | 接口 | 优先级 | 要点 |
|---|---|---|---|
| N1 | `GET /device/status?mac=` | P0 | 按 MAC 查绑定状态；返回 `boundToMe` 布尔最关键；绑给别人时不回 `boundUserId`；`mac` 大小写不敏感、兼容 `d0cf1331644c` |
| N2 | `GET /device/bind-code?mac=` | P0 | 取绑定验证码（现在只在设备 OTA 响应里、设备只念一次）；须限流 + 失败 5 次作废 + 不回 `challenge`；设备未签到应返回 404 |
| N3 | `POST /device/bind` | P1 | body 传 mac/deviceCode/agentId，免拼 URL；幂等；成功后立即失效验证码 |
| N4 | 打开 `ai_agent.chat_history_conf` | P0 | 现为 **0（关）**，`ai_agent_chat_history` 表 **0 行** → D1/B4/B5 全返回空。SQL: `UPDATE ai_agent SET chat_history_conf=1 WHERE id LIKE 'ag\_%';`（135 条）；改完须清 Redis 缓存 `server:config`/`sys:params`/`model:data:*` 再重启 `-web` |
| N5 | `GET /agent/{id}/memory/{macAddress}` | P1 | 现网只有写接口 B8，无读接口；Python 侧 `Memory: nomem` **没有记忆模块**。参考实现 `C:\JoPark-AI-toy\cloud\app\memory.py`：画像+滚动摘要+taboo 置顶+相关 Top5，截 800 字（`MAX_BLOCK_CHARS=800`），摘要 100 字，白名单 `birthday/hobby/mood/wish/habit/taboo/other`，触发点 60s 静默/告别词/20 轮/断连 |
| N6 | `DELETE /agent/{id}/chat-history` | P2 | 配合 N4 的删除权 |
| N7 | 开设备鉴权（token） | P0 | `server.auth.enabled` 现为 **false**；设备只声明可猜的 MAC |
| N8 | HTTPS + 反代 | P0 | 8000/8002 现均明文；nginx 443 → `/xiaozhi/`→8002、`/xiaozhi/v1/`→8000（须配 `Upgrade`/`Connection` 头）；OTA 地址改域名（`CONFIG_OTA_URL` 在 `sdkconfig.console:605`） |
| N9 | `/config/**` 收口 | P0 | 现在匿名可访问，给一个 MAC 就能拿到该设备**完整人设 prompt + 模型/音色配置**（含 `TTS_HuoshanApiKey`、`LLM_DeepSeekLLM` 等密钥标识） |
| N10 | 仓库内明文密钥治理 | P1 | `C:\AITOY\xiaozhi-server\seed_agents.sql` 含火山单 Key 与 DeepSeek Key；`deploy\keys\` 有部署密钥。**不外发、不入库** |

### App 侧两条硬约束（写进 CLAUDE.md 很关键）

1. **商品目录用本地 `data/products.json`，不要依赖 `/agent/all`**（原文：「别依赖 `/agent/all` 做商品目录」）。`/agent/all` 只用来**校验绑定结果**。
2. 绑定必须走 **C2 `POST /device/bind/{agentId}/{deviceCode}`**（或新的 N3），验证码来源链路：设备开机 → `GET /ota/` → 云端给 `activation.code`（6 位数字）→ 设备用 `OGG_0`…`OGG_9` 念出来 → 用户填码。

### 联调易踩点

- 仓库里出现的 `192.168.0.103`/`192.168.0.104` 是**历史值，都别当真**，以现场 `ipconfig` 为准。
- 改云端配置/人设后接口仍回旧值 = Redis 缓存，需 `FLUSHALL` + 重启 `-web`。
- 云端迁移后最容易漏的一步：在**智控台【参数管理】**改 `server.websocket` 与 `server.ota`（不在 `.config.yaml`）；漏配 `server.ota` → 设备报「缺少 ota 地址」。

---

## 2. BLE 配网协议（App 侧需实现的全部硬数据）

### GATT / UUID

| 项 | 值 |
|---|---|
| 服务 UUID（16 位） | **`0xFFFF`** |
| 服务 UUID（128 位） | **`0000FFFF-0000-1000-8000-00805F9B34FB`**；广播 AD 里按 LSB-first 16 字节写：`FB 34 9B 5F 80 00 00 80 00 10 00 00 FF FF 00 00` |
| 手机 → 设备（**写**） | **`0xFF01`**（`BLUFI_CHAR_P2E_UUID`） |
| 设备 → 手机（**通知**） | **`0xFF02`**（`BLUFI_CHAR_E2P_UUID`） |
| CCCD | `0x2902`（订阅 0xFF02 必须写） |

搞反的表现是「连上了但发什么都没反应」。

### 广播名

```
AIToy-XXXXXX     XXXXXX = MAC 后 3 字节，大写 hex，6 字符
例：MAC d0:cf:13:31:64:4c → "AIToy-133164"
```
总长 12 字节 ≤ BLE AD 名 31 字节上限。取名用 3 字节而非 SoftAP 现有的 2 字节（2 字节仅 65536 种，同批连号 MAC 会撞名）。

### 厂商自定义数据（AD type 0xFF，16 字节）

```
FF 0E <CID_lo> <CID_hi> <MAC 6B> <line> <stage> <fw> <rsv> <rsv>
```
- `line`：`0x01`=玩偶 `0x02`=机器狗（与 products.json 对齐）
- `stage`：`0x00` 空闲 / `0x01` 广播中 / `0x02` BleConnected / `0x03` 正在连 WiFi / `0x04` 已联网 / `0x05` 失败
- CID 测试期 `0xFFFF`，量产前须换正式 ID
- 目的：**App 不用连上就能拿到完整 MAC**，直接查 `GET /device/status?mac=`
- 风险提示：组件会改写广播参数，此处**尚未实测**

### 帧格式（BluFi 线格式）

```c
struct blufi_hdr { uint8_t type; uint8_t fc; uint8_t seq; uint8_t data_len; uint8_t data[0]; };
struct blufi_frag_hdr { uint8_t type; uint8_t fc; uint8_t seq; uint8_t data_len; uint16_t total_len; uint8_t content[0]; };
#define BLUFI_BUILD_TYPE(type, subtype) (((type) & 0x03) | ((subtype) << 2))
```
`fc = 0x10` 表示分片帧（`BLUFI_FC_FRAG`）。子类型左移 2 位。

type 字节表（部分关键项）：

| 主类型 | 子类型 | type 字节 |
|---|---|---|
| CTRL | ACK `0x00` | `0x00` |
| CTRL | SET_SEC_MODE `0x01` | `0x04` |
| CTRL | **CONN_TO_AP `0x03`** | **`0x0C`** |
| CTRL | GET_WIFI_STATUS `0x05` | `0x14` |
| DATA | NEG（协商）`0x00` | `0x01` |
| DATA | STA_BSSID `0x01` | `0x05` |
| DATA | **STA_SSID `0x02`** | **`0x09`** |
| DATA | **STA_PASSWD `0x03`** | **`0x0D`** |
| DATA | WIFI_REP `0x0f` | `0x3D` |
| DATA | **CUSTOM_DATA `0x13`** | **`0x4D`** |
| DATA | STA_CONN_END_REASON `0x15` | `0x55` |
| DATA | STA_CONN_RSSI `0x16` | `0x59` |

上限：`BLUFI_MAX_DATA_LEN = 255`（单帧）；`BLUFI_PREPAIR_BUF_MAX_SIZE = 1024`；自定义数据建议单包 ≤ 512 字节。**App 侧必须自己重组分片**（`fc` 的 0x10 位判分片，`total_len` 判总长）。

### 自定义应用层（跑在 `CUSTOM_DATA 0x4D` 上，UTF-8 JSON）

设备 → App：
```jsonc
{"t":"hello","mac":"d0:cf:13:31:64:4c","code":"133164","board":"esp-spot","fw":"1.2.0","line":"doll","prov":"ble"}
{"t":"state","s":"connecting","ssid":"REDACTED"}   // 也有 s="dhcp"
{"t":"done","ssid":"REDACTED","ip":"192.168.0.55","rssi":-52}
{"t":"fail","reason":"auth","ssid":"REDACTED","code":202,"retry":2}   // reason: auth|notfound|timeout|dhcp|unknown
{"t":"bye","action":"reboot","in_ms":2000}
```
App → 设备：`{"t":"hello"}`、`{"t":"stop"}`（限流 1 次/10s）、`{"t":"scan"}`（P2 再实现）。

约定：字段名全小写，`t` 是唯一必填；**未知 `t` 要忽略**（前向兼容）不断连；**加密协商完成前设备不接受任何 CUSTOM_DATA**（防明文注入）。

### 配网流程（用户视角 9 步）

1. 上电/长按复位 → 2. 设备语音播报「请打开 App 帮我连 WiFi」→ 3. App 扫 BLE 见到 `AIToy-133164` → 4. 连接 + DH 协商 + AES 加密链路（< 1s）→ 5. App 读 MAC → 调 `GET /device/status?mac=` → 6. 用户输 WiFi 密码 → 分两帧发 SSID / PASSWD → 7. `state:connecting` → `done` → 8. 设备播 OGG_SUCCESS、停广播、关蓝牙省电 → 9. App 走绑定流程（取验证码 → 绑 agent）。

**关键：配网 ≠ 绑定**。App 顺序必须是「先配网 → 等设备 OTA 签到 → 再取验证码绑定」。

### 超时（App 侧 UI 要按同一套做）

| 项 | 值 |
|---|---|
| DH 协商 | 30 s |
| 广播时长（无连接） | 10 min |
| 收到 SSID 后等 PASSWD | 30 s |
| STA 连接 | 30 s |
| DHCP | 15 s |
| 单次配网总时长 | 120 s（到点必给终态） |
| 同 SSID 失败后重试间隔 | 60 s |

退避参数：`WIFI_RETRY_MAX = 5`、`WIFI_BACKOFF_INIT_MS = 30000`，逐次翻倍、上限 240 s。

### 安全底线

DH 密钥协商 + **AES-128-CFB**，WiFi 密码不明文过空口。原文措辞：「这是整个 BLE 改动的安全底线，**不许先明文跑通再说**」。

### 固件侧（供 CLAUDE.md 交代上下文，App 不直接改）

- 板型 `esp-spot`，主控 **ESP32-S3**，**esp-idf-5.5**，Octal PSRAM @80MHz，16 MB flash。
- 新增 `main\ble_prov.cc/.h`（约 400~600 行），改 `main\CMakeLists.txt`（**显式列源文件，漏加会静默不编译**）、`main\boards\common\wifi_board.cc:35`、`wifi_configuration_ap.cc`、三个 sdkconfig。
- sdkconfig 要开：`CONFIG_BT_ENABLED=y` + `CONFIG_BT_BLUEDROID_ENABLED=y` + `CONFIG_BT_BLE_ENABLED=y` + **`CONFIG_BT_CLASSIC_ENABLED=n`（必开，省 ~100KB+）**；`BLE_42` 与 `BLE_50` **只开一个**。
- Flash 实测：`ota_0` = `0x3f0000` = 4,128,768 B；`build-console-en` 已占 **2,922,016 B = 70.8%**，仅剩 1.15 MB。Bluedroid+BluFi 预计 600~800 KB（**待实测**）。分区已到顶（assets 结束地址正好 `0x1000000`），**扩分区只能从 assets 8 MB 里割**。
- 并存策略建议 **方案 B：先只开 BLE，超时或用户要求才开 SoftAP**（SoftAP 是唯一被实机验证过的路径，**别删**）。
- 参考实现：`C:\JoPark-AI-toy\ai-plush-toy\firmware\main\blufi_prov.c`（15975 字节，已跑通）。
- **不要动 `Client-Id` 派生方式**：它是 NVS 首次开机随机 UUIDv4（`main\ota.cc:59` + `boards\common\board.cc:17-22`），App 无法预知、无法从 MAC 推出。改成 MAC 派生会让已出货设备云端关联全断。
- 实施分 3 阶段：P0（开 BT + 自定义广播名 + DH/AES + 写 NVS + 四类消息 + 联网关蓝牙，验收 V1~V15）、P1（厂商数据 + 退避 + 超时 + 并存，验收 V16~V29）、P2（`scan` WiFi 列表 + 配网确认码 + 产线预绑定）。
- 现有测试设备：`dev_d0cf1331644c` / MAC `d0:cf:13:31:64:4c`，当前绑 `ag_gnome_r10_en`。

---

## 3. products.json 数据结构

```jsonc
{
  "_generated": { "date":"2026-09-28", "generator":"one-shot script, kept in %TEMP% (not in repo)",
                  "sources":[...], "hierarchy":"productLine -> model -> sku", "agentsRule":"ag_<slug>_<lang>", "imageNote":"..." },
  "productLines": [
    { "id":"doll", "name":"AI 毛绒玩偶", "description":"...",
      "models": [ {
        "modelId": "doll-row05",
        "code": "a-1-2",              // 编号（主 SKU = skus[0]）
        "name": "圣诞老人·立式摆件",
        "wake": "sheng dan lao ren",  // 识别串/拼音
        "wakeDisplay": "圣诞老人",
        "wakes": { "zh":"圣诞老人", "en":"Santa Claus", "es":"Papá Noel" },
        "agents": { "zh":"ag_santa_r05_zh", "en":"ag_santa_r05_en", "es":"ag_santa_r05_es" },
        "image": "assets/products/row05.png",
        "desc": "本款是六只一组的立式圣诞老人摆件，…",   // persona.txt【本款说明】原文
        "category": "大玩偶/摆件",
        "partNo": "EE3-11-16",
        "size": "63×22×18CM",
        "appearance": "6 只立式圣诞老人摆件（…）",
        "skuCount": 1,
        "skus": [ { "code","slug","roleType","name","wake","wakeDisplay","wakes","agents","desc" } ]
      } ] },
    { "id":"dog", "status":"pending-engineering-and-protocol", "models": [] }
  ]
}
```

App 接入约定：
- `productLines[doll].models.length == 26`（已满足）；`dog.models` 是**空数组**，要能渲染「敬请期待」，不能假设非空。
- 每个 model 的 `agents` 一定有 `zh`/`en`/`es` 三键，可直接当「语言 → 云端 agent」映射。
- `desc` 含 `×`、`CM`、`kg`、全角括号，是中文原文，**不要当富文本解析**。
- `skus[]` 长度 1~2（4 个型号「一图两做」：row18/row19/row20/row29，A 版=`skus[0]`）。
- 层级与数量：产品线 2 / 型号 26 / SKU 30 / agent 90。编号规则 `组字母-产品号-变体号`（`a`=圣诞组，`b`=万圣组）。

---

## 4. 品牌设计规范

### 色板（`palette.md`，均从 `logo.png` 像素实测/派生）

| Token | Hex | 来源 | 用途 |
|---|---|---|---|
| `primary` | **`#0161DE`** | 实测 | 主蓝：主按钮/选中态/链接/AppBar |
| `primaryDark` | `#013E8E` | 派生 | 按下态/深色底（白字 10.09:1） |
| `primaryLight` | `#2AC1FC` | 实测 | 渐变浅端/装饰 |
| `primaryTint` | `#EEF6FC` | 实测 | 极浅蓝底（选中行、Badge 底） |
| `accent` | **`#FC9F1A`** | 实测 | 点睛橙：星芒/强调徽标/进度高亮 |
| `accentDeep` | `#FE8F0B` | 实测 | 橙色实心小图标 |
| `surface` | `#FFFFFF` | 实测 | 卡片/页面主背景 |
| `background` | `#F7F7F8` | 派生 | 页面分组底 |
| `divider` | `#ECEDEE` | 派生 | 分割线 |
| `border` | `#D9DBDD` | 派生 | 输入框/卡片边框 |
| `ink` | `#1B2028` | 派生 | 主文字（H214 S20% L13%，比 gray/900 多些蓝） |
| `inkSecondary` | `#656A72` | 派生 | 次级文字 |
| `disabled` | `#989DA4` | 派生 | 禁用文字（**仅装饰，禁做正文**） |
| `danger` | **待定** | — | **logo 里没有红色**，需产品确认 |

灰阶（H214 S6%）：`gray/50 #F7F7F8`、`gray/100 #ECEDEE`、`gray/200 #D9DBDD`、`gray/300 #B9BCC1`、`gray/500 #989DA4`、`gray/600 #656A72`、`gray/700 #484C51`、`gray/900 #1F2123`（深色底候选）。

渐变（凤鸟蓝，5 个实测色标，角度建议 135°）：`#005BDB` → `#0060DB` → `#0489EE` → `#13A6F4` → `#2AC1FC`。

**对比度硬规则（必须写进 ThemeData 注释）**：
1. 白字 on `#0161DE` = **5.58:1**（AA ✅，主按钮可放心用白字）。
2. 点睛橙 `#FC9F1A` on 白 = **2.08:1** → **只做图形/徽标/进度条，永远不做文字色、不做大面积按钮底**（除非配 `ink` 深色字，此时 7.88:1 ✅）。
3. `#2AC1FC` 上**必须配深色字**；白字只有 **2.07:1，禁止**。

未覆盖：深色模式整套色（logo 白底无法推导）、语义色（成功/警告/错误，logo 无红绿）、品牌渐变的具体角度。

### 字体

**无自定义字体**，全用系统默认（pubspec 第 102-108 行：`BrandSans` 段落已注释掉；理由「极简风格下系统字最稳、包体最小」）。

### Logo 与图标

- `logo.png`：**828×769 px RGBA**，纯白底（四角 `#FFFFFF`/`#FEFEFE`），内容包围盒 **806×705**，长宽比 **1.1433:1**，右侧/下侧几乎贴边（左 20 / 右 2 / 上 46 / 下 18）。
- **Android 自适应图标**：画布 108dp，安全圆 ⌀66dp，可见 72dp；交付主尺寸 **xxxhdpi 432×432**。**方案 A（推荐）**：内容缩到 **198.7 × 173.8** 居中（任意遮罩不切）；方案 B：264.0 × 230.9（圆形遮罩会切翼尖，需设计确认）。
- 各密度传统图标：mdpi 48 / hdpi 72 / xhdpi 96 / xxhdpi 144 / xxxhdpi 192。
- **iOS**：交付 **1024×1024**，PNG/JPEG sRGB，**不能带透明通道**（App Store 会报 Invalid Image - contains transparency），圆角不自己切；内容建议 **901×788**（四周留白 61px）。
- **iOS 18 起需三套**：`Any`（可用现有白底）、`Dark`（**必须另出深色版**，底建议 `#1F2123`）、`Tinted`（**需单色剪影**）。
- **Android monochrome**（Android 13+ 主题图标）也需**新建**单色剪影素材，白底渐变图转不出来。
- **Splash**：用 `flutter_native_splash` 包生成（写进 pubspec dev_dependencies），背景 `#FFFFFF`（与 logo 白底同色不闪），居中图形**必须是透明底前景**（白底图当启动图会与背景融成一片），宽度约屏宽 40%，深色模式 `#1F2123` + 反白 logo。
- **产物目录**：`app/assets/brand/generated/`，命名清单文档已给定（`icon_ios_1024_light/dark/mono.png`、`ic_launcher_foreground/background/monochrome.png`、`splash_logo.png`）。**本次未生成任何二进制素材**（骨架阶段故意不产出，避免与后续设计稿冲突）。

---

## 5. 素材路径约定

```
C:\AITOY\app\assets\brand\      logo.png(501223 B) / logo_original.png / palette.md / 图标与启动图规格.md
                                generated\  ← 计划中的图标产物目录（尚未创建）
C:\AITOY\app\assets\products\   row05.png … row30.png（26 张，300×224 占位图）+ README_图片说明.md
C:\AITOY\app\data\              products.json
C:\AITOY\app\flutter_app\       同名副本（assets\brand\、assets\products\、data\）
```
- pubspec 声明的是工程内相对路径：`assets/brand/`、`assets/products/`、`data/`；products.json 里的 `image` 字段值 `assets/products/row05.png` 与之对应。
- 素材验收标准（收到替换图时）：每型号 ≥1 张、**长边 ≥1200px**、白底或统一背景、**文件名为型号 slug**（如 `santa_r05.png`）便于与 products.json 对齐。
- 现状：26 张产品图**仅占位**（含部分电商轮播截图/营销图），正式上架前须换成品白底图；**App 侧按「可能缺图/可能换图」设计，不要写死**。

---

## 6. 技术约束、协议版本、硬件型号汇总

| 项 | 值 |
|---|---|
| 板型 / 主控 | `esp-spot` / **ESP32-S3** |
| 固件框架 | **esp-idf-5.5**（BLE 参考实现为 IDF v5.2 + Bluedroid + 内置 `esp_blufi`） |
| Flash | 16 MB，分区表 `partitions\v2\16m.csv`；`ota_0` = `0x3f0000`；assets 8 MB |
| Bluetooth | Bluedroid（**非 NimBLE**），BLE-only，`BT_CLASSIC_ENABLED=n` |
| 配网协议 | **EspBlufi 协议**（DH 密钥协商 + AES-128-CFB，协商包类型 `SEC_TYPE_DH_PARAM_LEN/PARAM_DATA/P/G/PUBLIC = 0x00/0x01/0x02/0x03/0x04` 不得改动） |
| 设备身份 | `Device-Id` = 8MAC；`Client-Id` = NVS 首次开机随机 UUIDv4 |
| 设备 WS | `ws://<host>:8000/xiaozhi/v1/` |
| 云端规模 | **135 个 agent**、45 个角色（15 基础 + 30 SKU）、3 语言 |
| 现网测试设备 | `dev_d0cf1331644c` / MAC `d0:cf:13:31:64:4c`（当前绑 `ag_gnome_r10_en`） |
| 智控台账号 | `IzzyHu`（密码 bcrypt 不可逆，忘了只能重置） |
| 已知阻断项 | `chat_history_conf=0`、`server.auth.enabled=false`、`Memory: nomem`（无记忆模块）、无 HTTPS、`/config/**` 匿名可访问 |
| 待确认 | 对话轮数硬截 10 轮 vs 20 轮（`MAX_ROUNDS=20`）——**App 侧不许硬编码**；App 界面语言先只做中文；先安卓、iOS 排二期；不做注册页/文字对话/商城下单/推送（V1 只做下拉刷新） |

---

## 7. 交付给编写 CLAUDE.md 的 5 条最高价值提示

1. **App 只连 8002**，前缀 `http://<host>:8002/xiaozhi`，Shiro+JWT Bearer；401 必须显式处理。地址别信仓库里历史 IP。
2. **商品目录读本地 `data/products.json`**，不调 `/agent/all`（后者只做绑定校验）；不写死 26/30/90 这些数字之外的假设，`dog.models` 可能为空数组。
3. **BLE 配网的三组不可变常量**：服务 `0000FFFF-0000-1000-8000-00805F9B34FB`、写 `0xFF01` / 通知 `0xFF02`（+CCCD `0x2902`）、广播名 `AIToy-<MAC 后 3 字节大写 hex>`；自定义消息跑在 `CUSTOM_DATA=0x4D` 的 JSON 上，`t` 字段唯一必填。
4. **配网 ≠ 绑定，顺序不能颠倒**：先 BLE 配网 → 等设备 OTA 签到 → 再取验证码绑定。
5. **颜色只用 `#0161DE` + `#FC9F1A` + 灰阶**，橙只做装饰；字体用系统默认；深色模式与 danger 色**当前无品牌依据**，不要自行推导。

**未读文件提示**（不在本次任务范围，供 docs-explorer 交叉核对）：`C:\AITOY\app\00_交接文档_App.md`、`C:\AITOY\app\01_需求与设计.md`、`C:\AITOY\app\05_给接手的AI_任务清单.md`、`C:\AITOY\app\README.md`、`C:\AITOY\app\flutter_app\README.md`。

### 2026-09-29T02:22:16.618Z user
<teammate-message teammate_id="team-lead" summary="请求接口与固件文档结论">
请把你对 02_接口清单.md / 03_固件改动_BLE配网.md / 04_产品目录.md / 06_素材与待补清单.md / data/products.json / assets/brand/*.md 的阅读结论完整汇报出来（我这边尚未收到你的最终报告）。按以下结构输出：

1. 后端 API：基地址、认证方式、接口编号体系（A*/B*/C*/N* 等分别代表什么）、主要端点路径+用途+状态（已开通/待新增）
2. BLE 配网：服务/特征 UUID、广播厂商数据格式、协议帧格式、配网流程步骤、失败码与原因映射
3. products.json 数据结构与规模（产品线/型号/SKU 数量，字段名）
4. 品牌视觉规范：具体色值（HEX）、字体、图标/启动图规格要点
5. assets 与 data 目录组织约定
6. 技术约束（硬件型号、协议版本、明文 HTTP 等）
7. 每份文档一句话用途

请给出具体 UUID、URL 路径、色值等硬数据，标注来源文件与章节号。
</teammate-message>

### 2026-09-29T02:23:06.223Z assistant
以下为完整阅读结论汇报，硬数据均标注来源文件与章节号。

---

# 1. 后端 API

来源：`C:\AITOY\app\02_接口清单.md` §0、§1、§2、§4

## 1.1 基地址与端口（§0.1、§0.2）

| 端口 | 服务 | App 可用性 |
|---|---|---|
| **8002** | 智控台 `xiaozhi-esp32-server-web`（nginx → Java） | ✅ **App 只连这个**，`context-path = /xiaozhi` |
| 8000 | 语音服务 `xiaozhi-esp32-server`（Python） | ❌ 设备 WS 用：`ws://<host>:8000/xiaozhi/v1/` |
| 8003 | Java 内部端口（nginx 上游） | ❌ 直连会**绕过限流/鉴权** |
| 3306 / 6379 | MySQL / Redis | ❌ 仅内网，任何情况不对外 |

```
本地 Docker ： http://<本机IP>:8002/xiaozhi
云服务器    ： http://<公网IP>:8002/xiaozhi
（上线目标）： https://<域名>/xiaozhi     ← 需先加反代+证书，见 §2-N8
```

平台差异（§3.1）：真机 `http://<局域网IP>:8002/xiaozhi`；Android 模拟器 `http://10.0.2.2:8002/xiaozhi`；iOS 模拟器 `http://127.0.0.1:8002/xiaozhi`。

## 1.2 认证方式（§0.3、§0.4）

- 机制：**Apache Shiro + JWT**；请求头 `Authorization: Bearer <token>`；token 来自 `POST /user/login`。
- 匿名白名单：`/ota/**`、`/user/login`、`/user/register`、`/user/captcha`、`/user/pub-config`、`/user/retrieve-password`、`/user/smsVerification`、`/agent/chat-history/report`、`/agent/chat-history/download/**`、`/agent/play/**`。
- 响应包体（⚠️ 上游约定，未逐条实测）：`{ "code": 0, "msg": "success", "data": {...} }`
  - `0` 成功 → 取 `data`；`400` 参数错 → 不重试；`401/403` → **清 token 回登录页**；`500` → 稍后重试。
  - 代码里按「**非 0 即失败**」写，**不要写死具体数字**。
- 已知事实：设备不带 token 表现为连接被拒（客户端只见 **1000 关闭**）→ 401 是「静默拒绝」风格，**App 必须显式处理 401，不能只靠超时**。

## 1.3 接口编号体系

| 编号段 | 含义 | 条数 | 章节 |
|---|---|---|---|
| **A1~A8** | 账号 | 8 | §1.1 |
| **B1~B9** | 智能体 | 9 | §1.2 |
| **C1~C8** | 设备 | 8 | §1.3 |
| **D1~D4** | 对话历史 | 4 | §1.4 |
| **E1** | OTA | 1 | §1.5 |
| **N1~N10** | **必须新增**（N1~N6 是接口，N7~N10 是配置/基础设施） | 10 | §2 |

已存在合计 30 条（§1 开头计数：账号 8 + 智能体 9 + 设备 8 + 对话历史 4 + OTA 1）。

## 1.4 已开通端点（30 条，前缀统一 `http://<host>:8002/xiaozhi`）

**账号 A1~A8（§1.1）**

| 编号 | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| A1 | `/user/login` | POST | 匿名 | 登录换 token |
| A2 | `/user/register` | POST | 匿名 | 注册 |
| A3 | `/user/captcha` | GET | 匿名 | 图形验证码（同 `uuid` 通常要一起带回） |
| A4 | `/user/pub-config` | GET | 匿名 | **公开配置**（App 启动先拉：服务地址/注册开关/版本门槛） |
| A5 | `/user/info` | GET | 需 token | 当前用户信息 |
| A6 | `/user/change-password` | POST | 需 token | 改密码 |
| A7 | `/user/retrieve-password` | POST | 匿名 | 找回密码 |
| A8 | `/user/smsVerification` | POST | 匿名 | 发短信验证码 |

**智能体 B1~B9（§1.2）**

| 编号 | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| B1 | `/agent/list` | GET | token | 我的智能体（分页） |
| B2 | `/agent/all` | GET | token | 智能体全量列表（App 选角色；**只用于校验绑定，不做商品目录**） |
| B3 | `/agent/{id}` | GET | token | 单个智能体详情 |
| B4 | `/agent/{id}/sessions` | GET | token | 该智能体的会话列表 |
| B5 | `/agent/{id}/chat-history/{sessionId}` | GET | token | 某会话对话明细 |
| B6 | `/agent/{id}/chat-history/user` | GET | token | 按用户维度取对话（⚠️ 是否需 `macAddress` 待核） |
| B7 | `/agent/{id}/chat-history/audio` | GET | token | 取对话音频 |
| B8 | `/agent/saveMemory/{macAddress}` | POST | token | 写记忆（⚠️ 语义待核：覆盖还是追加） |
| B9 | `/agent/play/{uuid}` | GET | **匿名** | 按 uuid 直接播/取音频 |

**设备 C1~C8（§1.3）**

| 编号 | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| C1 | `/device/bind/{agentId}` | POST | token | 绑定（⚠️ 设备由哪个参数指定待核） |
| C2 | `/device/bind/{agentId}/{deviceCode}` | POST | token | **用验证码完成绑定 —— 当前唯一能跑通「添加设备」的路径** |
| C3 | `/device/unbind` | POST | token | 解绑 |
| C4 | `/device/manual-add` | POST | token | 手工录入设备 |
| C5 | `/device/update/{id}` | PUT/POST | token | 改设备（备注/别名/绑定智能体） |
| C6 | `/device/address-book/{macAddress}` | GET | token | 设备通讯录 |
| C7 | `/device/tools/list/{deviceId}` | GET | token | 设备侧 MCP 工具清单 |
| C8 | `/device/tools/call/{deviceId}` | POST | token | 调设备侧 MCP 工具 |

**对话历史 D1~D4（§1.4）**

| 编号 | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| D1 | `/agent/chat-history` | GET | token | 对话历史总入口/分页 |
| D2 | `/agent/chat-history/report` | POST | **匿名** | 设备上报一轮对话（**App 不需要调**） |
| D3 | `/agent/chat-history/download/{uuid}/current` | GET | **匿名** | 下载当前音频 |
| D4 | `/agent/chat-history/download/{uuid}/previous` | GET | **匿名** | 下载上一段音频 |

**OTA E1（§1.5）**

| 编号 | 路径 | 方法 | 鉴权 | 用途 |
|---|---|---|---|---|
| E1 | `/ota/` | GET/POST | **匿名** | 设备签到：固件版本、WS 地址、激活码、服务器时间 |

需 `Device-Id: <MAC>` + `Client-Id` 头。已实测响应结构（来自固件解析逻辑）：

```jsonc
{
  "firmware":   { "version": "1.0.0", "url": "http://..." },
  "activation": { "code": "123456", "message": "...", "challenge": "...", "timeout_ms": 300000 },
  "mqtt":       { },
  "websocket":  { "url": "ws://<host>:8000/xiaozhi/v1/" },
  "server_time":{ "timestamp": 1759..., "timezone_offset": 480 }
}
```
**App 不得直接调 `/ota/`**：`Client-Id` 是设备 NVS 首次开机随机 UUIDv4，App 无法预知。

## 1.5 必须新增（10 条，§2）

**新增接口 6 条**

| 编号 | 端点 | 优先级 | 为什么需要 / 关键约束 |
|---|---|---|---|
| N1 | `GET /device/status?mac=` | **P0** | 现无任何接口能回答「在线吗/绑过吗/绑给谁/固件版本」。响应需含 `boundToMe` 布尔；绑给别人时**只回 `bound:true` + `boundToMe:false`，不回 `boundUserId` 具体值**；`mac` 大小写不敏感、接受 `d0:cf:13:31:64:4c` 与 `d0cf1331644c`；支持 `?clientId=<uuid>` 替代查询键 |
| N2 | `GET /device/bind-code?mac=` | **P0** | 验证码现只存在于设备 OTA 响应的 `activation.code`，且设备**只念一次**。要求：限流（同 MAC 60s/次、每用户每小时≤10、每 IP 每分钟≤10）；已绑给别人的设备**直接拒绝**；**同一 MAC 连败 5 次作废**（`attemptsLeft`）；**不回 `challenge`**；设备未签到应返回 **404/空**而不是自造码 |
| N3 | `POST /device/bind` | P1 | body 传 `{mac, deviceCode, agentId}`（`agentId` 可空）；幂等；成功后**立即失效验证码**；已绑他人返回明确错误码（如 `409`/`code:1003`）；若走此接口，**C1 就不要再被 App 使用** |
| N4 | 打开 `ai_agent.chat_history_conf` | **P0** | 不是新接口，是**现在关着的开关**：实测 `chat_history_conf = 0`、`ai_agent_chat_history` 表 **0 行** → B4/B5/D1 **全返回空**。SQL：逐 agent 或 `UPDATE ai_agent SET chat_history_conf = 1 WHERE id LIKE 'ag\_%';`（135 个）。改的是**云端 MySQL**，改完**清 Redis 缓存**（`server:config`/`sys:params`/`model:data:*`）再重启 `-web`。可选配套 `PUT /agent/{id}/chat-history-conf` |
| N5 | `GET /agent/{id}/memory/{macAddress}` | P1 | 现网只有**写**接口 B8，**无读接口**；Python 侧 `Memory: nomem`（**没有记忆模块**）。参考实现 `C:\JoPark-AI-toy\cloud\app\memory.py`：画像 + 滚动摘要 + taboo 置顶 + 相关 Top5，整体截 **800 字**（`MAX_BLOCK_CHARS=800`）；滚动摘要 **100 字**（`post_pipeline.py:50-54`）；白名单 `birthday/hobby/mood/wish/habit/taboo/other`；触发点 60s 静默/告别词/20 轮/断连。**必须有配套 `DELETE`** |
| N6 | `DELETE /agent/{id}/chat-history?macAddress=` | P2 | N4 打开后必须有删除能力（用户换人/退货/合规）。现网 4 个历史接口**只读不删**；只允许删自己名下设备，删后同步清音频文件 |

**配置/基础设施 4 条**

| 编号 | 项 | 优先级 | 现状（已实测） |
|---|---|---|---|
| N7 | 打开设备鉴权（设备 token） | **P0** | `server.auth.enabled = **false**`；设备身份凭据**无**，只声明 `Device-Id`(=MAC，可猜/可枚举) + `Client-Id`。做法：开 `auth.enabled=true` → OTA 或 WS 下发 token 存 NVS → 改 `main\ota.cc:53-66` 的 `SetupHttp()` 与 WS 握手 → 过渡期用白名单 `allowed_devices` 兜住存量设备 |
| N8 | HTTPS 与反向代理 | **P0** | 8000/8002 **均明文 HTTP 直连，无 TLS 无反代**。目标：`Internet ──443(TLS)──> nginx ──┬── /xiaozhi/ → 8002; ├── /xiaozhi/v1/ (WS) → 8000; └── /xiaozhi/ota/ → 8002`。WS 反代**必须配** `Upgrade`/`Connection` 头透传，否则设备连不上。OTA 地址改域名（`CONFIG_OTA_URL` 在 `sdkconfig.console:605`）。上 443 后防火墙只开 443（+22 限自己 IP） |
| N9 | `/config/**` 匿名访问收口 | **P0** | `POST /config/agent-models`（带 `device-id`）会返回该设备的**完整人设 prompt + 模型与音色配置**，而 `/config/**` 在匿名可访问范围内。等于「给一个 MAC 就拿到这套娃娃的完整人设和模型密钥标识」（`TTS_HuoshanApiKey`、`LLM_DeepSeekLLM`）。处理：公网 nginx **不暴露 `/config/`**；**不需改固件，优先做** |
| N10 | 仓库内明文密钥治理 | P1 | `C:\AITOY\xiaozhi-server\seed_agents.sql` 含**火山单 Key 与 DeepSeek Key**（135 套人设种子数据）；`deploy\keys\` 有部署密钥。要求：联调只发脱敏接口文档、**不发 seed_agents.sql**；加入 `.gitignore`/`.zcodeignore`；App 侧仓库**不得出现**这些 Key |

**P0/P1/P2 汇总（§2 末尾）**：P0 = N1、N2、N4、N7、N8、N9；P1 = N3、N5、N10；P2 = N6。

## 1.6 两条 App 侧硬约束（§1.2 的 💡 建议）

1. **商品目录用本地 `data/products.json`（离线可用、含图片与中文名），不要依赖 `/agent/all`**；`/agent/all` 只用来**校验绑定结果**。
2. 绑定顺序：**先配网 → 等设备 OTA 签到 → 再取验证码绑定**。

## 1.7 联调易踩点（§3）

- 仓库里出现的 `192.168.0.103`/`192.168.0.104` 是**历史值，都别当真**，以现场 `ipconfig` 为准。
- 改云端配置/人设后接口仍回旧值 = Redis 缓存：`docker exec xiaozhi-esp32-server-redis redis-cli FLUSHALL` + `docker restart xiaozhi-esp32-server-web`。
- 云端迁移最容易漏一步：在**智控台【参数管理】**改 `server.websocket` 与 `server.ota`（**不在 `.config.yaml` 里**）；漏配 `server.ota` → 设备报「缺少 ota 地址」。
- 完整版模式下 OTA 由**智控台**提供，Python 侧**没有 OTA 路由**（`curl :8003/xiaozhi/ota/` 会 404，是上游设计）。
- `baseUrl` 是**登录前**就要用的，覆盖入口不能依赖登录态。

---

# 2. BLE 配网

来源：`C:\AITOY\app\03_固件改动_BLE配网.md` §0、§2、§5、§6、§8、§9

## 2.1 服务/特征 UUID（§5.1）

| 项 | 值 | 来源行 |
|---|---|---|
| 服务 UUID（16 位） | **`0xFFFF`** | `esp-idf-5.5\...\btc_blufi_prf.h:34` `BLUFI_SERVICE_UUID` |
| 服务 UUID（128 位） | **`0000FFFF-0000-1000-8000-00805F9B34FB`** | 广播 AD 里 LSB-first 16 字节：`FB 34 9B 5F 80 00 00 80 00 10 00 00 FF FF 00 00` |
| 手机 → 设备（**写**） | **`0xFF01`** = `BLUFI_CHAR_P2E_UUID`（P2E = Phone to ESP） | `btc_blufi_prf.h:47` |
| 设备 → 手机（**通知**） | **`0xFF02`** = `BLUFI_CHAR_E2P_UUID`（E2P = ESP to Phone） | `btc_blufi_prf.h:48` |
| CCCD | **`0x2902`**（订阅 0xFF02 必须写） | `BLUFI_DESCR_E2P_UUID` |

⚠️ **0xFF01/0xFF02 角色别搞反**：手机**写 0xFF01**、**订阅收 0xFF02**。搞反表现是「连上了但发什么都没反应」。

**广播名格式（§5.2、§3.3）**
```
AIToy-XXXXXX
  │      └── 设备短码 = MAC 的后 3 字节，大写 hex，6 字符
  └── 品牌前缀（6 字符）
例：MAC d0:cf:13:31:64:4c → 后 3 字节 13 31 64 → "AIToy-133164"
```
总长 **12 字节** ≤ BLE AD 名限制（31 字节）。取 3 字节而非 SoftAP 现有 2 字节（2 字节仅 65536 种、同批连号 MAC 会撞名）。**同名不以「名字」为唯一键**，App 必须用厂商数据里的完整 MAC 做主键。

## 2.2 广播厂商数据格式（§5.3）

AD type `0xFF`，共 **16 字节**：
```
FF 0E   <CID_lo> <CID_hi>   <MAC 6B>   <line> <stage> <fw> <rsv> <rsv>
│  │    │                   │           │      │       │
│  │    │                   │           │      │       └ 固件主版本 (1B)
│  │    │                   │           │      └ 配网阶段 (1B)
│  │    │                   │           └ 产品线 (1B: 0x01=玩偶 0x02=机器狗)
│  │    │                   └ 设备 MAC（6 字节，与 Device-Id 同源）
│  │    └ 公司 ID（2 字节，小端；测试期 0xFFFF，量产前须换正式 ID）
│  └ AD 长度 = 14 (0x0E)
└ AD 类型 0xFF
```
**配网阶段 stage**：`0x00`=空闲 `0x01`=广播中 `0x02`=BleConnected `0x03`=正在连WiFi `0x04`=已联网（即将停止广播）`0x05`=失败（仍在广播）

目的：**App 不用连上就能拿到完整 MAC 与产品线**，直接调 `GET /device/status?mac=`。⚠️ 默认 `esp_blufi_adv_start()` 不带厂商数据；组件会改写广播参数（名字被强制设为 `BLUFI_DEVICE` 已证明），**须先写最小 demo 验证**。

## 2.3 协议帧格式（§5.4，BluFi 线格式）

```c
struct blufi_hdr { uint8_t type; uint8_t fc; uint8_t seq; uint8_t data_len; uint8_t data[0]; };
struct blufi_frag_hdr { uint8_t type; uint8_t fc; uint8_t seq; uint8_t data_len; uint16_t total_len; uint8_t content[0]; };

#define BLUFI_TYPE_MASK     0x03
#define BLUFI_SUBTYPE_MASK  0xFC
#define BLUFI_BUILD_TYPE(type, subtype) (((type) & 0x03) | ((subtype) << 2))
```
- `fc`：**`0x10` = 分片帧（`BLUFI_FC_FRAG`）**；App 侧必须自己重组（`0x10` 位判分片、`total_len` 判总长）。
- 主类型/子类型 → type 字节（节选关键项）：

| 主类型 | 值 | 子类型 | 值 | **type 字节** |
|---|---|---|---|---|
| CTRL | `0x0` | ACK | `0x00` | `0x00` |
| CTRL | `0x0` | SET_SEC_MODE | `0x01` | `0x04` |
| CTRL | `0x0` | SET_WIFI_OPMODE | `0x02` | `0x08` |
| CTRL | `0x0` | **CONN_TO_AP** | `0x03` | **`0x0C`** |
| CTRL | `0x0` | DISCONN_FROM_AP | `0x04` | `0x10` |
| CTRL | `0x0` | GET_WIFI_STATUS | `0x05` | `0x14` |
| CTRL | `0x0` | GET_VERSION | `0x07` | `0x1C` |
| CTRL | `0x0` | DISCONNECT_BLE | `0x08` | `0x20` |
| DATA | `0x1` | NEG（协商） | `0x00` | `0x01` |
| DATA | `0x1` | STA_BSSID | `0x01` | `0x05` |
| DATA | `0x1` | **STA_SSID** | `0x02` | **`0x09`** |
| DATA | `0x1` | **STA_PASSWD** | `0x03` | **`0x0D`** |
| DATA | `0x1` | WIFI_REP | `0x0f` | `0x3D` |
| DATA | `0x1` | **CUSTOM_DATA** | `0x13` | **`0x4D`** |
| DATA | `0x1` | STA_CONN_END_REASON | `0x15` | `0x55` |
| DATA | `0x1` | STA_CONN_RSSI | `0x16` | `0x59` |

- 上限：`BLUFI_MAX_DATA_LEN = 255`（单帧）；缓冲区 `BLUFI_PREPAIR_BUF_MAX_SIZE = 1024` → **自定义数据单包 ≤ 1024 字节**。

**自定义应用层（§5.5，跑在 `CUSTOM_DATA=0x4D` 上，UTF-8 JSON，建议单包 ≤ 512 字节）**

设备 → App：
```jsonc
{"t":"hello","mac":"d0:cf:13:31:64:4c","code":"133164","board":"esp-spot","fw":"1.2.0","line":"doll","prov":"ble"}
{"t":"state","s":"connecting","ssid":"REDACTED"}
{"t":"state","s":"dhcp"}
{"t":"done","ssid":"REDACTED","ip":"192.168.0.55","rssi":-52}
{"t":"fail","reason":"auth","ssid":"REDACTED","code":202,"retry":2}
{"t":"bye","action":"reboot","in_ms":2000}
```
App → 设备：
```jsonc
{"t":"hello"}   // 可选：App 主动握手（设备重发一次 hello）
{"t":"stop"}    // 用户放弃配网 → 设备停止该次广播（限流：1 次/10s）
{"t":"scan"}    // P2 再实现：要设备上报周边 WiFi 列表
```
约定：字段名全小写、`t` 是唯一必填；**未知 `t` 要忽略**（前向兼容）不断连；**加密协商完成前设备不接受任何 `CUSTOM_DATA`**（防明文注入）。

## 2.4 配网流程步骤（§4）

```
① 用户给娃娃上电（首次开机 / 长按复位）
② 娃娃语音播报"请打开 App 帮我连 WiFi"（复用现有 OGG 提示音体系）
③ 用户打开 App → App 扫 BLE → 列表里出现「AIToy-133164 · 圣诞老人」
④ 点一下 → 建立 GATT 连接 → DH 协商 → AES 加密链路就绪（< 1s）
⑤ App 读设备信息：拿到 MAC = d0:cf:13:31:64:4c
   → 调云端 GET /device/status?mac=d0:cf:13:31:64:4c
   → 显示"这台还没绑定"
⑥ App 让用户输 WiFi 密码（SSID 手输或从系统 API 拿）→ 分两帧发 SSID / PASSWD
⑦ 设备连路由器：App 收到 {"t":"state","s":"connecting"} → {"t":"done","ip":"192.168.0.55"}
⑧ 设备语音"联网成功"（OGG_SUCCESS）→ 停止广播 → 关蓝牙省电
⑨ App 接着走绑定流程（按 MAC 取验证码 → 绑定 agent）
```

**固件侧要点（§3.4、§3.5、§3.6）**
- **DH 密钥协商 + AES-128-CFB 是安全底线**，「不许先明文跑通再说」。四个回调缺一不可（`event_cb` / `negotiate_data_handler` / `encrypt_func` / `decrypt_func` / `checksum_func`），只注册 `event_cb` 会让手机端停在「正在协商安全模式」。依赖 `mbedtls/aes.h`、`dhm.h`、`md5.h`（IDF 自带）。
- 协商阶段自定义包类型（与 EspBlufi 手机端协议一致，**不得改动**）：`SEC_TYPE_DH_PARAM_LEN=0x00`、`PARAM_DATA=0x01`、`DH_P=0x02`、`DH_G=0x03`、`DH_PUBLIC=0x04`。
- **`RECV_STA_SSID` 与 `_PASSWD` 分两帧到达**，必须用 `s_sta_config` 累积，**不能收到 SSID 就写 NVS**。
- 联网成功后**逐级判状态关蓝牙省电**（`blufid_prov_stop` → `esp_bluedroid_disable` → `deinit` → controller），**防重复关闭**，错误状态调用会 `ESP_ERROR_CHECK` 崩溃。

## 2.5 失败码与原因映射（§5.5、§5.6）

`fail` 消息的 `reason` 枚举：**`auth`（密码错）/ `notfound`（没这个 SSID）/ `timeout` / `dhcp` / `unknown`**

| 项 | 建议值 | 行为 |
|---|---|---|
| DH 协商 | **30 s** | 超时 → 断开该 BLE 连接，继续广播 |
| 广播时长（无连接） | **10 min** | 到点 → 停止广播 + 关蓝牙（省电） |
| 收到 SSID 后等 PASSWD | **30 s** | 超时 → `{"t":"fail","reason":"timeout"}`，清空 `s_sta_config`（防半份配置） |
| STA 连接 | **30 s** | 超时 → `{"t":"fail","reason":"timeout"}` |
| DHCP | **15 s** | 超时 → `{"t":"fail","reason":"dhcp"}` |
| 单次配网总时长 | **120 s** | 到点必给一个终态（`done` 或 `fail`） |
| 同 SSID 失败后重试间隔 | **60 s** | 防用户在 App 里连点「重试」打爆路由器 |

**退避参数（§5.7）**：`WIFI_RETRY_MAX = 5`、`WIFI_BACKOFF_INIT_MS = 30000`，逐次翻倍、**上限 240 s**（30s→60s→120s→240s）。

## 2.6 其他关键约束

- **配网 ≠ 绑定（§6.1）**：App 顺序必须是「先配网 → 等设备 OTA 签到 → 再取验证码绑定」。固件侧不需要为绑定做额外事，但要保证联网后立刻做一次 OTA 签到（现有逻辑已会做）。
- **App 拿 MAC 两条路都要用（§6.2）**：BLE 厂商数据（不用连上，列表页就能查）+ 连上后 `hello` 兜底（有的系统会过滤/截断厂商数据）。
- **第一版不做 WiFi 列表扫描（§3.7、§6.3）**：范本里 `ESP_BLUFI_EVENT_GET_WIFI_LIST` 是空的，让用户手输 SSID。
- **固件不得改 `Client-Id` 派生（§6.5）**：它是 NVS 首次开机随机 UUIDv4（`main\ota.cc:59`、`main\boards\common\board.cc:17-22`），改成 MAC 派生会让**所有已出货设备换 ID、云端 `ai_device` 关联断**。
- **必须知道的坑（§0）**：`main\boards\common\wifi_board.cc:67-71` 配网分支末尾是**死循环**（`while(true){ vTaskDelay(10000); }`）→ 配网页/BLE 必须跑在自己的 task 里，启动逻辑不能写成阻塞。
- **Flash 实测（§8.1）**：`ota_0` = `0x3f0000` = 4,128,768 B；`build-console-en` 已占 **2,922,016 B = 70.8%**，仅剩 **1,206,752 B（1.15 MB）**；Bluedroid+BluFi 典型开销 **600~800 KB（⚠️ 待实测）**。分区已到顶（assets 结束地址正好 `0x1000000`），扩 app 分区只能从 assets 8 MB 里割 → **优先省，不要先想扩**。省 Flash 第一优先 `CONFIG_BT_CLASSIC_ENABLED=n`。
- **并存策略推荐方案 B（§8.3）**：先只开 BLE，广播超时或用户明确要求时才开 SoftAP。**SoftAP 是唯一被实机验证过的路径，别删**。
- **产线贴码建议（§8.4）**：吊牌印 `AIToy-133164` 或 MAC；二维码内容 = **MAC**（唯一真源）；可选产线按 MAC 预绑定。
- **实施 3 阶段（§9）**：P0（开 BT + 自定义广播名 + DH/AES + 写 NVS + 四类消息 + 联网关蓝牙，验收 V1~V15）→ P1（厂商数据 + 退避 + 超时 + 并存，验收 V16~V29）→ P2（`scan` WiFi 列表 + 配网确认码 + 产线预绑定）。
- **参考实现**：`C:\JoPark-AI-toy\ai-plush-toy\firmware\main\blufi_prov.c`（15975 字节，IDF v5.2 + Bluedroid + 内置 `esp_blufi`，已跑通可直接抄）。`esp_blufi` 是 IDF **内置**，`idf_component.yml` **不用加**任何组件。
- **开工前必须先量 2 件事（§10）**：① 在 `build-console-en` 上实开 BT 编译量体积；② 确认厂商自定义数据能否与 BluFi 组件广播参数共存。没量之前不要承诺排期。

---

# 3. products.json 数据结构与规模

来源：`C:\AITOY\app\data\products.json` 行 1-90、`C:\AITOY\app\04_产品目录.md` §2~§5、§8

## 3.1 规模（§1、§2、§3、§4）

| 层 | 数量 | 对应现实 |
|---|---|---|
| 产品线 productLine | **2**（`doll` 玩偶 / `dog` 机器狗） | 两条产品线 |
| 型号 model | **26**（玩偶线） | 选品图 `row05.png` … `row30.png` |
| 人设/SKU sku | **30**（玩偶线） | `voices.json` 的 `*_rNN` slug |
| 云端 agent | **90** = 30 SKU × 3 语（zh/en/es） | 全库共 135 个 agent（含 15 个基础角色） |

- 26 型号里有 **4 个「一图两做」**（A/B 双 SKU，§4）：**row18 / row19 / row20 / row29**；`model.code`/`model.agents` 取 **A 版（`skus[0]`）**，B 版在 `model.skus[1]`。
- `dog.models` 是**空数组**，`status: "pending-engineering-and-protocol"`（§7：机器狗无命名/SKU/唤醒词/人设/agent/动作能力，四样一个都没有）。
- 编号规则（§5）：`编号 = 组字母-产品号-变体号`；`a`=圣诞组（40 个）、`b`=万圣组（5 个）；例 `a-1-1`=santa、`a-1-2`=santa_r05、`a-1-3`=santa_r27、`a-1-4`=santa_r30。

## 3.2 字段定义（§8 + products.json 行 1-66）

```jsonc
{
  "_generated": { "date":"2026-09-28", "generator":"one-shot script, kept in %TEMP% (not in repo)",
                  "sources":[5 项], "hierarchy":"productLine -> model -> sku", 
                  "agentsRule":"ag_<slug>_<lang>", "imageNote":"..." },
  "productLines": [
    { "id": "doll", "name": "AI 毛绒玩偶", "description": "...",
      "models": [
        {
          "modelId": "doll-row05",            // 型号 id（= 选品图行号）
          "code": "a-1-2",                    // 编号（主 SKU = skus[0]）
          "name": "圣诞老人·立式摆件",          // 中文名（voices.json 的 zh.name）
          "wake": "sheng dan lao ren",        // 中文唤醒词（识别串/拼音）
          "wakeDisplay": "圣诞老人",           // 中文唤醒词（显示串）
          "wakes": { "zh":"圣诞老人", "en":"Santa Claus", "es":"Papá Noel" },
          "agents": { "zh":"ag_santa_r05_zh", "en":"ag_santa_r05_en", "es":"ag_santa_r05_es" },
          "image": "assets/products/row05.png",   // 占位图
          "desc": "本款是六只一组的立式圣诞老人摆件，…",  // persona.txt【本款说明】原文
          "category": "大玩偶/摆件",           // 选品表 品类
          "partNo": "EE3-11-16",              // 选品表 货号
          "size": "63×22×18CM",               // 选品表 规格尺寸
          "appearance": "6 只立式圣诞老人摆件（…）",     // 选品表 造型判定
          "skuCount": 1,
          "skus": [ { "code","slug","roleType","name","wake","wakeDisplay",
                      "wakes","agents","desc" } ]    // 1~2 个人设/角色
        }
      ] },
    { "id": "dog", "status": "pending-engineering-and-protocol", "models": [] }
  ]
}
```

**App 接入约定（§8）**
- `productLines[doll].models.length == 26`（已满足）。
- 每个型号的 `agents` **一定有 `zh`/`en`/`es` 三个键**，可直接当「语言 → 云端 agent」映射用。
- `dog.models` 是空数组 → App 要能渲染「敬请期待」，**不能假设非空**。
- `desc` 含 `×`、`CM`、`kg`、全角括号，都是**中文原文**，不要当富文本解析。
- agent 命名规则（§3）：`ag_<slug>_<lang>`，例 `ag_santa_r05_zh / _en / _es`。
- 唤醒词（§3）是**设备本地识别**的（写在资源包 `index.json`），App 侧只拿它做显示（「对我说：圣诞老人」）。

**品类分组（§2 末，可直接用于 App 首页分类）**：大玩偶/摆件 5（row05-09）、中玩偶/摆件 6（row10-15）、小玩偶/挂件 7（row16-22）、抱枕/扁平类 4（row23-26）、发光/音乐类 4（row27-30）。万圣组只有 row23/row24，用编号前缀 `b-` 判定。

**图片现状（§6）**：26 张全是**占位图**，300×224，来源 `C:\AITOY\_archive\sku-imgs\row05.png`…，部分还是电商轮播截图/营销图。**App 侧请按「可能缺图/可能换图」设计，不要写死。**

**数据来源（§10，可复核）**：`C:\AITOY\doll-voice\voices.json`（中文名/唤醒词/语言）、`tools\list-roles.ps1 -Numbered`（编号）、`C:\AITOY\选品-人设对照表_30套_20260928.csv`（型号↔图行/品类/货号/规格）、`doll-voice\<slug>\zh\persona.txt` 的【本款说明】、`christmas-assets\cloud-sweep-sku90-{zh,en,es}.csv`（agent id）、`_archive\sku-imgs\`（图片占位）。

---

# 4. 品牌视觉规范

来源：`C:\AITOY\app\assets\brand\palette.md` §0~§6、`C:\AITOY\app\assets\brand\图标与启动图规格.md` §1~§6

## 4.1 色值（palette.md §1~§4，交付 Flutter 的最终令牌表）

| 语义 Token | HEX | 来源 | 用途 |
|---|---|---|---|
| `primary` | **`#0161DE`** | 实测 | 主蓝：主按钮、选中态、链接、AppBar |
| `primaryDark` | `#013E8E` | 派生 | 按下态 / 深色底（白字对比 10.09:1） |
| `primaryLight` | `#2AC1FC` | 实测 | 渐变浅端、装饰、图形高光 |
| `primaryTint` | `#EEF6FC` | 实测 | 极浅蓝底（选中行、Badge 底） |
| `accent` | **`#FC9F1A`** | 实测 | 点睛橙：星芒、强调徽标、进度高亮 |
| `accentDeep` | `#FE8F0B` | 实测 | 橙色实心小图标（比 accent 更饱和） |
| `surface` | `#FFFFFF` | 实测 | 卡片/页面主背景（= logo 底色） |
| `background` | `#F7F7F8` | 派生 | 页面分组底 |
| `divider` | `#ECEDEE` | 派生 | 分割线 |
| `border` | `#D9DBDD` | 派生 | 输入框/卡片边框 |
| `ink` | `#1B2028` | 派生 | 主文字（H214 S20% L13%） |
| `inkSecondary` | `#656A72` | 派生 | 次级文字 |
| `disabled` | `#989DA4` | 派生 | 禁用文字（**非正文**） |
| `danger` | **待定** | — | **logo 里没有红色**，未从品牌推导，需产品另行确认 |

**灰阶**（palette.md §3.2，H214 S6%）：`gray/50 #F7F7F8`、`gray/100 #ECEDEE`、`gray/200 #D9DBDD`、`gray/300 #B9BCC1`、`gray/500 #989DA4`、`gray/600 #656A72`、`gray/700 #484C51`、`gray/900 #1F2123`（深色模式底色候选）。

**品牌渐变（凤鸟蓝，5 个实测色标，§1）**：`#005BDB`(p03) → `#0060DB`(p20) → `#0489EE`(p50) → `#13A6F4`(p80) → `#2AC1FC`(p97)；角度建议 **135°**（左上→右下）。

**测量依据（§0）**：`logo.png` 828×769 RGBA，总像素 636,732，前景 190,182（29.9%）；色相分布蓝 90.27% / 橙 9.11% / 中性 0.61%。取色脚本见附录 A（Python + Pillow，本机可复现，无需联网）。

**对比度硬规则（§5，WCAG 2.1，实测非估算）**
1. 白字 on `#0161DE` = **5.58:1**（正文级 AA ✅）→ 主按钮可放心用白字；`#0161DE` on 白同为 5.58:1。
2. 点睛橙 `#FC9F1A` on 白 = **2.08:1** → **只做图形/徽标/进度条，永远不做文字色、不做大面积按钮底**（除非配 `ink` 深色字，此时 7.88:1 ✅）。
3. `#2AC1FC` 上**必须配深色字**，白字仅 **2.07:1 ❌ 禁止**。
4. `inkSecondary #656A72` on 白 = 5.44:1 ✅；`disabled #989DA4` on 白 = 2.73:1 ⚠️ 仅装饰；`gray/300 #B9BCC1` on 白 = 1.90:1 ⚠️ 仅边框。

**未覆盖（§6，别让接手的人猜）**：深色模式整套色（logo 白底无法推导，候选起点底 `#1F2123` / 卡片 `#262A2E`）、语义色（成功/警告/错误，logo 无红绿，按 Material 3 默认起步）、品牌渐变的具体角度。

## 4.2 字体

**无自定义字体，全用系统默认**（`C:\AITOY\app\flutter_app\pubspec.yaml` 第 102-108 行：`BrandSans` 字体段已注释掉；理由「极简风格下系统字最稳、包体最小」；若要启用需把字体放 `assets/fonts/`）。

## 4.3 图标/启动图规格要点

来源：`图标与启动图规格.md` §1~§6

- **源文件事实（§1）**：`logo.png` 828×769 RGBA；内容包围盒 **806×705**（x:[20,825] y:[46,750]）；内容长宽比 **1.1433:1**；四周留白 左20/右2/上46/下18（**本身就不居中，右、下几乎贴边**）；底纯白 `#FFFFFF`（非透明）。
  → 两个结论：**不能直接把 828×769 整张当图标**；**要按内容包围盒居中**（按画布居中会偏 ~9px）。
- **Android 自适应图标（§2）**：画布 108dp，安全圆 ⌀66dp，遮罩可见 72dp，外围 18dp 出血。
  - 密度导出：mdpi 108 / hdpi 162 / xhdpi 216 / xxhdpi 324 / **xxxhdpi 432（交付主尺寸）**；安全区分别为 66/99/132/198/264。
  - **方案 A（推荐，圆形遮罩绝对安全）**：432 画布上内容缩到 **198.7 × 173.8**，居中（左上角约 `(116.6, 129.1)`）。
  - **方案 B（视觉更满，接受裁切）**：内容 **264.0 × 230.9**，半对角线 175.4 > 132 → **圆形遮罩会切掉凤鸟左右翼尖**，需设计确认。
  - 三层：`ic_launcher_foreground.png`(432，可透明，只有凤鸟+星芒，星芒用 `#FE8F0B`)、`ic_launcher_background.png`(432，**Alpha 必须 255**，纯白 `#FFFFFF`)、`ic_launcher_monochrome.png`(432，**必须新建单色剪影**，白底渐变图转不出来)。
  - 传统图标：mdpi 48 / hdpi 72 / xhdpi 96 / xxhdpi 144 / xxxhdpi 192。
  - 放置路径：`app/flutter_app/android/app/src/main/res/mipmap-*/ic_launcher.png`、`mipmap-anydpi-v26/ic_launcher.xml`、`drawable-*/ic_launcher_foreground.png`、`values/colors.xml`。**res/ 目录骨架里没有预置**（本机没装 Flutter，无法 `flutter create`）；**不要手写 AAPT 资源 xml**。
- **iOS（§3）**：交付 **1024×1024** PNG/JPEG **sRGB**；**不能带透明通道**（App Store Connect 会报 `Invalid Image - contains transparency`）；**不要自己切圆角**；只需给 1024，Asset Catalog 自动下采样。内容摆放：等比完整放入 → **1024 × 896**（上下各留 64px），或 **901 × 788**（四周留 61px ≈ 6%）。
  **iOS 18 起要三套**：`Any`（可用白底 logo）、`Dark`（**必须另出深色版**，底建议 `#1F2123`）、`Tinted`（**需单色剪影**，可与 Android monochrome 复用）。
- **Splash（§4）**：Flutter 启动图 = **原生侧配置**（Android `launch_background.xml` / iOS `LaunchScreen.storyboard`），**不是 Dart 页面**；**推荐用 `flutter_native_splash` 包生成**（写进 pubspec dev_dependencies），不建议手写两端原生资源。背景色 `#FFFFFF`（与 logo 白底同色，启动图到首帧不闪）；居中图形**必须是透明底前景**（白底图当启动图会与背景融成一片，等于没有 logo）；图形宽度约屏宽 **40%**（Android 12+ 安全圆 ⌀192dp，具体值请对照当时官方 SplashScreen 文档核对）；深色模式背景 `#1F2123` + 反白 logo。
- **白底 logo 的 6 个后果（§5）**：① 深色模式必然违和（纯白方块像手电筒）→ 必须另出反白版；② 透明底版**只能在深色或浅蓝底上用**（橙星在浅底对比 2.08:1 几乎看不见）；③ Android 自适应背景层给白、前景层**只能放抠出来的图形**（否则视差缩放漏白边）；④ 主题图标转不出来；⑤ iOS 提交会被校验透明通道，导出时**取消 Alpha**；⑥ **同一份 logo 在浅/深/单色/透明底 4 种场合需要 4 个文件**。
- **产物命名（§5 末，放 `app/assets/brand/generated/`）**：`icon_ios_1024_light.png`（可脚本生成）、`icon_ios_1024_dark.png`【需设计】、`icon_ios_1024_mono.png`【需设计】、`ic_launcher_foreground.png`(432，可脚本生成)、`ic_launcher_background.png`(432，纯 `#FFFFFF`)、`ic_launcher_monochrome.png`(432)【需设计】、`splash_logo.png`（复用 foreground）。**本次未生成任何二进制素材**（骨架阶段故意不产出，避免与后续设计稿冲突）。

---

# 5. assets 与 data 目录组织约定

来源：`06_素材与待补清单.md` §4、`04_产品目录.md` §6、`palette.md` 附录 B、`图标与启动图规格.md` §2.3/§5、`pubspec.yaml` 第 96-100 行

```
C:\AITOY\app\
├── assets\brand\        logo.png / logo_original.png / palette.md / 图标与启动图规格.md
│                        generated\  ← 图标产物目标目录（文档定为 app/assets/brand/generated/）
├── assets\products\     row05.png … row30.png（26 张，300×224 占位图）+ README_图片说明.md
├── data\                products.json
└── flutter_app\         assets\brand\、assets\products\、data\  ← 同名副本（字节数完全一致）
```

- **双份拷贝**：`C:\AITOY\app\assets\*` 与 `C:\AITOY\app\flutter_app\assets\*` 文件字节数完全一致（logo.png 均 501223 B）；`app\data\products.json` 与 `app\flutter_app\data\products.json` 均为 50297 B。**改一处必须改另一处。**
- **pubspec 资源声明**（`pubspec.yaml` 第 96-100 行，工程内相对路径）：
  ```
  assets:
    - assets/brand/        # logo.png / logo_original.png（palette.md 等说明文件也会被打包，体积可忽略）
    - assets/products/     # row05.png ~ row30.png：26 张占位图（禁止用于详情页）
    - data/                # products.json：离线产品目录（2 条产品线 / 26 个型号）
  ```
  products.json 里 `image` 字段值 `assets/products/row05.png` 与此对应。
- **素材验收标准（06 §6）**：产品图每型号 ≥1 张、**长边 ≥1200px**、白底或统一背景、**文件名为型号 slug**（如 `santa_r05.png`）便于与 products.json 对齐。机器狗照片至少 1 张正面 + 1 张使用场景。
- **已在包里、不用再要（06 §4）**：公司 logo（白底，来自桌面 `app-logo.png`）、26 张占位产品图、products.json、玩偶侧完整资料（`C:\AITOY\ESP-Spot玩偶_交接文档_20260926.md`，**含密钥禁止外发**）、上一代参考实现 `C:\JoPark-AI-toy\`（`blufi_prov.c` / `memory.py` / `post_pipeline.py`，**不是本项目代码**）。
- logo 只做**复制**，未裁剪/重绘/压缩；若要「反白版」「透明底版」应**另存新文件**（如 `logo_dark.png`），**不要覆盖** `logo.png` / `logo_original.png`。

---

# 6. 技术约束汇总

来源：`03 §0/§2.1/§8`、`02 §0.1/§3`、`04 §7`、`06 §3`

| 类别 | 值 | 来源 |
|---|---|---|
| 板型 | **`esp-spot`** | 03 §0 / 04 §7 |
| 主控 | **ESP32-S3** | 04 §7 |
| 固件框架 | **esp-idf-5.5**（BLE 参考实现为 IDF v5.2 + Bluedroid + 内置 `esp_blufi`） | 03 §2.1 / §3 |
| 内存 | Octal PSRAM @80MHz（`sdkconfig:1400-1416` `CONFIG_SPIRAM=y` / `MODE_OCT`）；`CONFIG_SOC_SUPPORT_COEXISTENCE=y`（`sdkconfig:46`） | 03 §8.2 |
| Bluetooth 配置 | Bluedroid（非 NimBLE）+ BLE-only；**`CONFIG_BT_CLASSIC_ENABLED=n` 必须**；`BLE_42` 与 `BLE_50` **只开一个** | 03 §2.1 |
| 当前 BT 状态 | `sdkconfig:833` = `# CONFIG_BT_ENABLED is not set`，`# Bluetooth` 整段为空；全库 grep `blufi|esp_ble|nimble` **无命中** | 03 §0 |
| Flash | 16 MB；分区表 `partitions\v2\16m.csv`；`ota_0` = `0x3f0000` = 4,128,768 B；assets 8 MB（`0x800000`，结束地址正好 `0x1000000`，**到顶**）。三份构建占用：build 56.4% / build-console 55.7% / **build-console-en 70.8%（最紧，仅剩 1.15 MB）** | 03 §8.1 |
| 声波配网 | 有代码（`main\boards\common\afsk_demod.cc`）但 `sdkconfig:663` `CONFIG_USE_ACOUSTIC_WIFI_PROVISIONING is not set`，**本次不动** | 03 §0 |
| 设备身份 | `Device-Id` = **MAC**（`main\ota.cc:58`）；`Client-Id` = **NVS 首次开机随机 UUIDv4**（`main\ota.cc:59` + `main\boards\common\board.cc:17-22`）→ **App 无法预知、无法从 MAC 推出** | 03 §0/§6.5、02 §4.4 |
| OTA 地址 | **编译期写死**：`sdkconfig.console:605` / `sdkconfig.console-en:605` = `http://192.168.0.104:8002/xiaozhi/ota/`（局域网 IP，量产必须换域名） | 03 §0、02 §3.4 |
| 设备 WS | `ws://<host>:8000/xiaozhi/v1/` | 02 §0.1 |
| **明文 HTTP** | **8000 / 8002 均无 TLS、无反代**（P0 上架卡口，应用商店会直接拒；局域网内 token 与语音内容可嗅探） | 02 §4.1、06 §3 |
| 云端规模 | **135 个 agent**、45 个角色（15 基础 + 30 SKU）、3 语言 | 04 §1/§5 |
| 现役测试设备 | `dev_d0cf1331644c` / MAC `d0:cf:13:31:64:4c`；当前绑 `ag_gnome_r10_en`（**是玩偶的 agent**，借用来跑通用对话）；板上是 **`10/16 clips` 的默认资源包**，测对话前要先补烧（**由玩偶线做，App 侧别自己烧**） | 04 §7、06 §1.3 |
| 智控台账号 | `IzzyHu`（**密码 bcrypt 不可逆，忘了只能重置**） | 06 §1.3 |
| 本地栈 | Docker 4 容器：`xiaozhi-esp32-server`(8000) + `-web`(8002) + `-db` + `-redis` | 02 §3.1 |
| 已知阻断项 | `ai_agent.chat_history_conf = 0`、`server.auth.enabled = false`、`Memory: nomem`（无记忆模块）、无 HTTPS、`/config/**` 匿名可访问 | 02 §2/N4、N7、N5、N8、N9 |
| 待确认 | 对话轮数硬截 10 轮 vs 20 轮（JoPark 现役 `MAX_ROUNDS = 20`）→ **App 侧不许硬编码**；App 界面语言先只做中文；先安卓、iOS 排二期；不做注册页/文字对话/商城下单；V1 只做下拉刷新不做推送 | 06 §5 |
| 危险操作 | 烧固件会**覆盖资源分区** → 烧完必须再烧角色资源包：`C:\AITOY\build-console.bat cn flash` 然后 `C:\AITOY\flash-assets.bat <角色> <语言>` | 02 §3.4 |
| 安全红线 | `seed_agents.sql`（含火山单 Key + DeepSeek Key）、`deploy\keys\` **禁止外发、禁止入库**（`.gitignore`/`.zcodeignore`） | 02 §4.6/§N10、06 §4 |

---

# 7. 每份文档一句话用途

| 文档（绝对路径） | 一句话用途 |
|---|---|
| `C:\AITOY\app\02_接口清单.md` | App↔云端接口全清单：30 条已存在 + 10 条必须新增（含字段建议与安全要求）+ 联调地址与切换 + 上线前安全底线与检查单 |
| `C:\AITOY\app\03_固件改动_BLE配网.md` | 固件侧 BLE 配网改造方案：现状盘点、5 项新增内容、逐文件改动清单、完整协议约定、29 条验收判据 V1~V29、Flash/内存/共存风险 |
| `C:\AITOY\app\04_产品目录.md` | App 商品目录的权威口径：2 产品线 / 26 型号 / 30 SKU / 90 agent 的三层结构、编号规则、A/B 双 SKU 裁决、products.json 字段说明 |
| `C:\AITOY\app\06_素材与待补清单.md` | 给 owner 的素材缺口清单：按 ★ 优先级列「缺什么·缺了会怎样·找谁要·影响哪个里程碑」，含 12 条待确认事项与素材验收标准 |
| `C:\AITOY\app\data\products.json` | 机器可读的离线产品目录（App 渲染商品首页的数据源，**不依赖 `/agent/all`**），由 voices.json + 选品表 + 编号表派生 |
| `C:\AITOY\app\assets\brand\palette.md` | 从 logo 像素实测的品牌色板（主蓝/点睛橙/灰阶/渐变）+ WCAG 对比度实测 + 可直接抄进 `app_theme.dart` 的 Flutter 令牌表 |
| `C:\AITOY\app\assets\brand\图标与启动图规格.md` | App 图标与启动图导出规格：Android 自适应图标几何/密度、iOS 18 三变体、Splash 参数、白底 logo 的 6 个注意点与交付勾选表 |

---

# 8. 给写 CLAUDE.md 的 5 条最高价值提示

1. **App 只连 8002**，前缀 `http://<host>:8002/xiaozhi`，Shiro + JWT Bearer；401 必须显式处理；仓库里的 `192.168.0.103/104` 是历史值不可当真（02 §0、§3.1）。
2. **商品目录读本地 `data/products.json`，不调 `/agent/all`**（后者只做绑定校验）；不假设 `dog.models` 非空（02 §1.2、04 §8）。
3. **BLE 配网三组不可变常量**：服务 `0000FFFF-0000-1000-8000-00805F9B34FB`；写 `0xFF01` / 通知 `0xFF02`（+CCCD `0x2902`，别搞反）；广播名 `AIToy-<MAC 后 3 字节大写 hex>`；自定义消息跑在 `CUSTOM_DATA = 0x4D` 的 JSON 上，`t` 唯一必填（03 §5.1~§5.5）。
4. **配网 ≠ 绑定，顺序不能颠倒**：先 BLE 配网 → 等设备 OTA 签到 → 再取验证码绑定（03 §6.1）。
5. **视觉只用 `#0161DE` + `#FC9F1A` + 灰阶**，橙**只做装饰**（白底上 2.08:1）、`#2AC1FC` 上禁止白字（2.07:1）；字体用系统默认；**深色模式与 danger 色当前无品牌依据，不要自行推导**（palette.md §4~§6）。

**未读文件提示**（不在本次任务范围，供交叉核对）：`C:\AITOY\app\00_交接文档_App.md`、`C:\AITOY\app\01_需求与设计.md`、`C:\AITOY\app\05_给接手的AI_任务清单.md`、`C:\AITOY\app\README.md`、`C:\AITOY\app\flutter_app\README.md`。