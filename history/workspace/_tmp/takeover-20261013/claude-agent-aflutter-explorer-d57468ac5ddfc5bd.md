### 2026-09-29T02:20:29.934Z user
<teammate-message teammate_id="team-lead" summary="探索 Flutter 应用代码结构">
探索 C:\AITOY\app\flutter_app 这个 Flutter 应用的代码结构和实现细节。搜索广度：very thorough。

我需要了解（用于编写 CLAUDE.md 项目说明文档）：
1. pubspec.yaml 的全部内容：应用名、依赖包（特别是 BLE/蓝牙、HTTP、状态管理、路由相关）、Flutter SDK 版本约束、assets 声明
2. lib/ 下的完整文件清单和每个文件的职责（main.dart, api/, pages/, services/, theme/, widgets/ 下所有 dart 文件）
3. 核心架构模式：状态管理方式（Provider/Riverpod/setState/Bloc?）、导航方式（Navigator/routes?）、API 层封装方式、BLE 服务实现方式、本地存储方式（SharedPreferences?）
4. 应用入口 main.dart 的启动流程、路由表定义
5. 各页面（pages/）的清单及对应功能（从文件名和顶部注释推断）
6. 是否存在测试目录 test/、analysis_options.yaml、构建脚本、CI 配置
7. 该 Flutter 项目当前完成度（哪些页面有真实实现，哪些是占位/todo）
8. 是否有任何代码内注释语言约定（中文还是英文）

请返回：文件树 + 每个关键文件的路径与职责摘要 + 关键代码片段（如 pubspec 依赖列表、main.dart 路由、状态管理方式的具体代码）。不要只给结论，要给具体文件路径和行号以便我后续引用。
</teammate-message>

### 2026-09-29T02:20:30.874Z assistant
我来系统性探索这个 Flutter 项目。先获取文件树全貌。

### 2026-09-29T02:20:32.907Z assistant
项目体量不大（lib/ 仅 14 个 dart 文件），我将全量读取而非抽样。并行读取配置文件与核心代码。

### 2026-09-29T02:20:34.676Z assistant
并行读取数据模型、服务层与主题文件。

### 2026-09-29T02:20:36.608Z assistant
读取全部页面文件。

### 2026-09-29T02:20:38.141Z assistant
读取剩余页面与项目说明文档。

### 2026-09-29T02:20:39.914Z assistant
读取 README 与数据文件，同时做完成度与测试/CI 的交叉验证。

### 2026-09-29T02:20:43.343Z assistant
补充验证：父目录结构（仓库文档）、产品数量统计、联接状态。

### 2026-09-29T02:20:51.520Z assistant
`dir /AL` 无输出但遍历正常，需确认联接是否真实存在。用 inode 对比验证。

### 2026-09-29T02:20:54.999Z assistant
fsutil 报 4390（非重解析点）。直接对比内容确认是否为独立副本。

### 2026-09-29T02:21:24.300Z assistant
探索完成。以下是完整结果。

# 一、项目根目录结构

`C:\AITOY\app\flutter_app\` — **不是 git 仓库**（`git rev-parse` 失败，父目录 `C:\AITOY\app` 同样不是）。平台目录 `android/` `ios/` **尚未生成**（手写骨架工程，见 README.md:6-8）。

```
C:\AITOY\app\flutter_app\
├── pubspec.yaml                    126 行，依赖清单（每条依赖带用途注释）
├── analysis_options.yaml           25 行，flutter_lints 规则集
├── README.md                       221 行，工程说明书（含运行步骤/目录/差异/取舍）
├── .gitignore                      94 行，Flutter 官方模板 + BLE/签名文件补充
├── assets\                         brand\ + products\（26 张占位图 row05~row30.png）
├── data\                           products.json（50,297 字节）
└── lib\                            14 个 dart 文件，3482 行
    ├── main.dart                   99 行   入口 + 路由表
    ├── api\api_client.dart         734 行  HTTP 客户端
    ├── api\models.dart             951 行  数据模型
    ├── services\ble_service.dart   709 行  BLE 配网
    ├── services\storage.dart       215 行  本地存储
    ├── theme\app_theme.dart        330 行  设计令牌 + 主题
    ├── widgets\todo_placeholder.dart 82 行 空壳占位组件
    └── pages\*.dart                7 个页面，45~60 行/个
```

# 二、pubspec.yaml 关键内容（`C:\AITOY\app\flutter_app\pubspec.yaml`）

```yaml
name: xingyou_app              # :13
version: 0.1.0+1               # :18
environment:
  sdk: '>=3.0.0 <4.0.0'        # :21
  flutter: '>=3.10.0'          # :22
dependencies:
  cupertino_icons: ^1.0.6
  http: ^1.2.0                 # :35  网络
  flutter_blue_plus: ^1.32.0   # :41  BLE
  provider: ^6.1.1             # :47  状态管理
  flutter_secure_storage: ^9.0.0  # :54  token
  shared_preferences: ^2.2.2   # :55  非敏感偏好
  intl: ^0.19.0                # :60  时间格式化
```

`pubspec.yaml:4-11` 有一段**重要声明**：所有版本约束都是「建议值」而非锁定值，搭骨架的机器**没装 Flutter**，未执行过 `flutter pub get` 验证版本存在性。

assets 声明（`pubspec.yaml:96-100`）：
```yaml
assets:
  - assets/brand/        # logo.png / logo_original.png
  - assets/products/     # row05.png ~ row30.png，26 张占位图
  - data/                # products.json 离线产品目录
```

被注释掉的备选依赖（`pubspec.yaml:63-71, 81-84`）：`dio`（需要拦截器/重试/OTA 上传进度时启用）、`cached_network_image`（商品图走云端后）、`flutter_launcher_icons` / `flutter_native_splash`（图标与启动图生成）。

# 三、核心架构模式

## 状态管理：Provider（已声明但**实际为空**）

`lib/main.dart:38-44` 是唯一使用点，providers 列表**故意为空**：

```dart
runApp(
  MultiProvider(
    // 空列表：不写类型参数，交给参数类型推断
    providers: const [],
    child: const XingyouApp(),
  ),
);
```

`lib/main.dart:25-37` 的注释给出了正式实现时的注册范例（`AuthState` / `DeviceState` / `BleState` 三个 `ChangeNotifierProvider`）。**当前页面全部是无状态 `StatelessWidget`，没有任何 setState/ChangeNotifier 的实际使用。**

## 导航：命名路由表

`lib/main.dart:48-58` 定义 `AppRoutes` 常量类（`AppRoutes._()` 私有构造，防止实例化），`lib/main.dart:64-72` 定义 `_routes` 静态路由表。`lib/main.dart:6-10` 明确约定：**跨页跳转统一用路由名，不要在页面里 new MaterialPageRoute**（为将来二维码深链预留）。`lib/main.dart:93-96` 有 `onUnknownRoute` 兜底到 AboutPage。

每个页面文件内有个自校验常量，如 `lib/pages/login_page.dart:28` `static const String routeName = '/login';`。

## API 层：单出口封装

`lib/api/api_client.dart` 是**所有**云智控台通信的唯一出口（`api_client.dart:3` 注释「页面不直接发 HTTP」）。三个关键设计：

- `ApiConfig`（`:40-59`）：`localDockerBaseUrl = 'http://127.0.0.1:8002/xiaozhi'`（`:49`）、`cloudBaseUrl = 'http://REPLACE_WITH_SERVER_HOST:8002/xiaozhi'`（`:52`，**上线前必须替换**）、统一超时 15s / 长超时 60s。
- `ApiPaths`（`:65-107`）：**所有接口路径集中于此**，每条标注 02 文档编号（A1/B2/C2/N1…）。
- `_request`（`:560-611`）：唯一出口，统一超时/错误/解包；方法签名带 `pendingImplementation` 标记「02 文档里要求新增但服务端尚未实现」的接口，404 时转成 `ApiException.isMissing` → UI 提示「这个功能正在开通中」而非报失败。

`ApiException`（`:112-163`）有 5 个语义化 getter：`isUnauthorized` / `isNetworkError` / `isServerError` / `isMissing` / `friendlyMessage`（把后端错误转人话，`api_client.dart:121-123` 明确要求**禁止把 Shiro/后端原始报错给用户**）。

**关键坑已处理**：`api_client.dart:633` 手动 `utf8.decode(response.bodyBytes)` 而非 `response.body`——http 包在响应头无 charset 时按 latin1 解，中文会乱码。

**两个反直觉约定**（`api_client.dart:14-20`）：
1. 商品目录**不走服务端**，用本地打包 `data/products.json`；`/agent/all` 只用于校验绑定结果。
2. 设备主键是 **MAC**，不是 deviceId。

## BLE 服务：协议常量 + 状态机，纯逻辑已实现

`lib/services/ble_service.dart` 是**最有实质内容**的文件（709 行）。`ble_service.dart:18-24` 明确说明：本文件**故意不 import flutter_blue_plus**，以便在 `flutter pub get` 前也能通过静态检查。

**已实现的纯逻辑**（可直接用、可直接写单测）：
- `AitoyAdvData.tryParse`（`:408-435`）厂商自定义数据解析 → MAC/产品线/阶段/固件版本，兼容 14 字节含 CID 前缀与 11 字节不含两种格式
- `AitoyAdvData.shortCodeFromAdvName`（`:397-401`）、`shortCodeFromMac`（`:385-389`）广播名短码
- `BleAppMessage.tryParse`（`:236-252`）应用层 UTF-8 JSON 解析，非法帧返回 null 不断连
- `BleAppMessage.failureFromReason`（`:220-233`）设备失败码 → `BleFailure` 枚举
- `BleService.onAdvertisement`（`:570-597`）扫描结果聚合 + RSSI 排序
- `BleService.onNotification`（`:684-708`）通知 → 状态机迁移

**协议常量** `BlufiProtocol`（`:39-101`）：服务 UUID `FFFF`、写特征 `FF01`(P2E)、通知特征 `FF02`(E2P)、CCCD `2902`、广播名前缀 `AIToy-`、BluFi 帧 type 字节表、6 个超时常量、90s UI 倒计时。

**状态机** `BleFlowState`（`:106-136`）10 个状态：idle → preflight → scanning → connecting → connected → provisioning → deviceOnline → binding → bound / failed。
**失败枚举** `BleFailure`（`:140-176`）12 个取值，对齐 01 文档 §4.4 的 10 种场景。

**10 个方法体是 `UnimplementedError` + TODO**（`:531, 540, 550, 560, 609, 622, 637, 649, 656, 662`）：`ensureReady` / `isBluetoothOn` / `startScan` / `stopScan` / `connect` / `writeWifiCredentials` / `waitForDeviceOnline` / `readMacAddress` / `requestStopProvisioning` / `disconnect`。

## 本地存储：两层分离（安全要求）

`lib/services/storage.dart` — 分两层（`storage.dart:5-6`，来自 05 文档 M1 的硬要求）：

| 层 | 实现类 | 说明 |
|---|---|---|
| 敏感 | `SecureTokenStore`（`:54-81`） | 只放 token，**flutter_secure_storage**（Keychain/Android Keystore）。3 个方法全是 `UnimplementedError` |
| 非敏感 | `InMemoryPrefsStore`（`:96-128`） | **已实现，可直接用**（内存版，让 UI 先跑起来） |

`StorageKeys`（`:20-43`）集中定义 7 个键名常量（`auth_token` / `base_url` / `use_custom_base_url` / `last_username` / `theme_mode` / `allow_memory` / `provisioning_checkpoint`）。`storage.dart:130-145` 的注释里给出了 `SharedPrefsStore` 的完整正式实现代码（待 M1 补入）。

`AppStorage`（`:189-215`）是汇总入口，`bootstrap()`（`:210-214`）未实现。

## 主题：设计令牌集中

`lib/theme/app_theme.dart` — `app_theme.dart:3-4` 明确「本文件是**唯一**允许写死颜色/间距/字号的地方」。5 个令牌类：`AppInfo`（品牌信息常量，`:21-38`）、`AppColors`（`:43-116`）、`AppSpacing`（`:121-136`，8 的倍数）、`AppRadius`（`:141-151`）、`AppSizes`（`:156-176`）、`AppTextStyles`（`:181-222`）。色值来自 logo 像素实测：主蓝 `#0161DE`、点睛橙 `#FC9F1A`。

`app_theme.dart:274-279` 有个刻意的版本兼容取舍：只设置 API 长期稳定的主题字段，**不设 `cardTheme`/`appBarTheme`**，因为 Flutter 近期把这些字段类型从 `XxxTheme` 改成了 `XxxThemeData`。

# 四、main.dart 启动流程

`lib/main.dart:24-45`：无任何初始化（不 await、不初始化存储），直接 `runApp` → `MultiProvider(providers: [], child: XingyouApp())`。

`lib/main.dart:76-97` 的 MaterialApp：
- `title: AppInfo.appName`（即 `'星优境鸿科技'`）
- `theme: AppTheme.light` / `darkTheme: AppTheme.dark` / `themeMode: ThemeMode.system`
- **`initialRoute: AppRoutes.myProducts`**（`:89`）—— 骨架阶段先进「我的产品」看结构，接好登录后应改成 `AppRoutes.login` 并用 `ApiClient.hasToken` 决定落点
- `onUnknownRoute` 兜底到 AboutPage

# 五、页面清单（**7 个页面全部是空壳**）

每个页面结构完全一致：`Scaffold` + `AppBar` + `TodoPlaceholder`，带详细的中文注释说明「要做的事/依赖/注意」：

| 文件 | 行数 | 路由 | 功能与里程碑 | 关键约束（注释内） |
|---|---|---|---|---|
| `lib/pages/login_page.dart` | 45 | `/login` | 登录：logo + 账号 + 密码 + 大按钮；有 token 时无感进入（M1） | 错误态必须说人话 |
| `lib/pages/my_products_page.dart` | 51 | `/products` | 首页：卡片列表 + 大按钮「添加产品」（M1） | 数据 = 本地 products.json × 云端绑定状态；错误态保留缓存 |
| `lib/pages/add_device_page.dart` | 58 | `/add-device` | 4 步配网向导 + 10 种失败态（M2） | BLE 核心差异；ESP32-S3 只支持 2.4GHz |
| `lib/pages/product_detail_page.dart` | 60 | `/product-detail` | 玩偶：对话历史 Tab + 记忆 Tab（M3/M4） | 归属键是 **agentId + macAddress**；必须区分「功能开通中」与「还没聊过」两种空态 |
| `lib/pages/remote_page.dart` | 53 | `/remote` | 遥控器（机器狗）：D-Pad + 动作按钮（M5 之后） | **红线 3**：动作码 `0x00~0x0B` 映射未知、手机不支持 ESP-NOW，**不接真实下发** |
| `lib/pages/settings_page.dart` | 49 | `/settings` | 设备/隐私/账号/服务器地址切换 + 测试连接（M5） | 解绑必须二次确认且等云端确认 |
| `lib/pages/about_page.dart` | 46 | `/about` | logo + 版本 + 两份协议 + 生成式 AI 说明（M5/M6） | AI 备案周期 2~3 个月，要提前启动 |

两个页面接受路由参数：`ProductDetailPage({this.modelId, this.mac})`（`product_detail_page.dart:32`）、`RemotePage({this.mac})`（`remote_page.dart:30`）。

`lib/widgets/todo_placeholder.dart` 是统一占位组件，显示「待实现」橙底标签 + 页面说明 + 对应文档 + 里程碑 + `AppInfo.stage`。`todo_placeholder.dart:5` 注明：业务实现完成后本文件即可删除。

# 六、测试 / lint / 构建 / CI 现状

| 项 | 状态 |
|---|---|
| `test/` 目录 | **不存在**（`ls test/` → No such file or directory） |
| `flutter_test` | 已声明于 `pubspec.yaml:74-75` dev_dependencies，但无测试文件 |
| `analysis_options.yaml` | 存在（25 行），`include: package:flutter_lints/flutter_lints.yaml`（`:11`），exclude `.g.dart`/`.freezed.dart`/`android/**`/`ios/**`（`:14-20`） |
| CI 配置 | **不存在**（无 `.github/`、无 `.gitlab-ci.yml`） |
| 构建脚本 | **不存在**（无 Makefile/脚本目录） |
| git 仓库 | **不是** git 仓库 |

`analysis_options.yaml:22-24` 有个刻意取舍：**故意不开启** `strict-casts` / `strict-raw-types`，因为云智控台返回体字段类型不稳定（id 有时 int 有时 String），安全解析函数需要宽松转换。

# 七、完成度评估

**总体：M0 骨架已完成，0 业务逻辑。** 3482 行代码中，可执行的真实逻辑集中在 4 处，其余全是注释与签名。

**有真实实现的**：
1. `lib/api/models.dart`（951 行，**唯一完整实现的文件**）— 9 个数据模型（`User` / `Sku` / `Model` / `ProductLine` / `DeviceCatalog` / `Agent` / `DeviceStatus` / `BindCode` / `Device` / `ChatMessage` / `MemorySummary` / `Paged<T>`），全部 `fromJson` 容错解析（`:11-15` 注明：类型不符/字段缺失退化成默认值，**绝不抛异常**，且同时接受 camelCase 与 snake_case）
2. `lib/api/api_client.dart`（734 行）— 完整的 HTTP 客户端，20+ 个接口方法**签名与实现都在**，但均未对接真实服务端验证（多处标注「报文待核」）
3. `lib/services/ble_service.dart` 的纯逻辑解析部分（约 1/3）
4. `lib/theme/app_theme.dart` + `lib/services/storage.dart` 的 `InMemoryPrefsStore`

**占位/未实现的**：
- 7 个页面全部是 `TodoPlaceholder`（**0 个页面有真实 UI**）
- `ble_service.dart` 10 个方法 `UnimplementedError`（`:531-664`）
- `storage.dart` 3 个 token 方法 + `bootstrap()` `UnimplementedError`（`:68-214`）
- `main.dart` providers 列表为空
- `lib/services/catalog.dart` **尚未创建**（README.md:163 明确标注属于 M1 的活；`DeviceCatalog.fromJson` 已可用）
- grep 统计：`UnimplementedError` / `TODO(` 共 22 处，仅分布在 `storage.dart`（8 处）与 `ble_service.dart`（14 处）

**依赖实际使用审计**（grep `package:<pkg>` 命中的 lib 文件数）：

| 依赖 | 被 import 的文件数 |
|---|---|
| `provider` | 1（`main.dart`） |
| `http` | 1（`api_client.dart`） |
| `flutter_blue_plus` | **0** |
| `flutter_secure_storage` | **0** |
| `shared_preferences` | **0** |
| `intl` | **0** |
| `cupertino_icons` | **0** |

# 八、代码注释语言约定

**全部为简体中文**，且带有独特的高信息量风格。特征：
- 每个文件顶部有「星优境鸿科技 App —— XXX」标题 + 目录定位 + 「要做的事」/「依赖」/「⚠️ 注意事项」段落
- 大量使用 `⚠️` / `⛔` / `✅` 标记关键约束与红线
- **注释里引用仓库文档与章节号**，形如 `01_需求与设计.md §2.1`、`02_接口清单.md §1.2`、`03_固件改动_BLE配网.md §5.3`、`05_给接手的AI_任务清单.md M1`
- 接口方法注释带 02 文档编号标签：`/// [A1] 登录`、`/// [N1] 按 MAC 查设备与绑定状态 ⭐P0`
- 解释「为什么这样做」而非「做了什么」，例如 `pubspec.yaml:44-46` 解释为何选 provider 而非 riverpod

# 九、需要向 team-lead 提示的重要发现

**1. `assets\` 与 `data\` 不是目录联接（junction），是实体副本 —— 与 README.md 描述不符**

`README.md:107-132` 详细说明这两者是「目录联接（junction）」，并给出重建命令。实测结论相反：

```
$ fsutil reparsepoint query C:\AITOY\app\flutter_app\assets
错误 4390: 该文件或目录不是一个重解析点。

$ diff -rq C:/AITOY/app/assets C:/AITOY/app/flutter_app/assets   # 无输出，内容完全一致
$ diff -rq C:/AITOY/app/data   C:/AITOY/app/flutter_app/data     # 无输出，内容完全一致
```

（`dir /AL` 亦无输出；`stat -c %i` 显示两侧 inode 不同。）

**影响**：当前内容一致（已同步），但**修改 `C:\AITOY\app\assets\` 或 `C:\AITOY\app\data\` 不会自动同步到 flutter_app 内**，会造成素材漂移。写 CLAUDE.md 时**不能照抄 README 的「联接」说法**，建议提示：要么重建联接，要么明确记录「复制副本、改素材需两处同步」。（注：`dir /AL` 在 Git Bash 下通过 `cmd` 调用可能受代码页影响，但 `fsutil` 的 4390 是明确的「非重解析点」结论。）

**2. 父目录 `C:\AITOY\app\` 才是文档所在地（CLAUDE.md 应引用的上下文）**

```
C:\AITOY\app\
├── 00_交接文档_App.md           27,860 字节
├── 01_需求与设计.md             25,171 字节  ← 代码注释高频引用
├── 02_接口清单.md               34,913 字节  ← 接口编号 A1/N1/C2 的来源
├── 03_固件改动_BLE配网.md       40,900 字节  ← BLE 协议 UUID/帧格式来源
├── 04_产品目录.md               16,937 字节
├── 05_给接手的AI_任务清单.md    19,950 字节  ← 里程碑 M0~M6 来源
├── 06_素材与待补清单.md         12,184 字节
├── README.md                    10,468 字节
├── assets\  data\              素材与产品目录的真实位置
└── flutter_app\                本 Flutter 工程
```

代码注释大量引用这些文档的章节号，**CLAUDE.md 必须说明这个文档体系的位置与引用约定**，否则接手者看到 `§4.4` 会找不到出处。

**3. `flutter_app/README.md` 已经是一份 221 行的完整工程说明书**，与 CLAUDE.md 高度重叠（含运行步骤、目录说明、页面清单、刻意取舍、版本适配表、开工顺序 8 节）。写 CLAUDE.md 时应**引用而非重复**，避免两处漂移。

**4. 产品目录数据实测统计**（`data/products.json`，50,297 字节）：
- `doll`（AI 毛绒玩偶）：26 个型号 / 30 个 SKU，分类分布为大玩偶 `5` / 中玩偶 `6` / 小玩偶 `7` / 抱枕扁平 `4` / 发光音乐 `4`
- `dog`（AI 机器狗）：**0 个型号**，`status: "pending-engineering-and-protocol"`，带 `pendingReason` 字段
- 型号 id 形如 `doll-row05`，与 `assets/products/rowNN.png` 一一对应；SKU 编号形如 `a-1-2`，agent id 形如 `ag_santa_r05_zh`（规则 `ag_<slug>_<lang>`）
- 根节点还有 `_generated` 元数据块（生成日期 2026-09-28、数据来源清单）

**5. 三处「红线」约束**（代码注释反复强调，CLAUDE.md 应固化）：
- 红线 1：云端 `chat_history_conf` 未打开时对话历史永远返回空 → UI 必须区分「未开通」与「还没聊过」（`api_client.dart:430-431`）
- 红线 3：机器狗动作码映射未知 + 手机不支持 ESP-NOW，**不接真实下发**（`remote_page.dart:13-19`）
- 安全要求：WiFi 凭据**不写日志、不落盘、不记住密码**，传完立即从内存丢弃（`ble_service.dart:452-455`）；token 必须落 secure storage 而非 SharedPreferences（`storage.dart:5-6`）

**6. 两个已声明但完全未使用的依赖**：`intl`（`pubspec.yaml:59` 注明「骨架阶段暂未调用，等对话历史页实现时启用」）与 `cupertino_icons`（iOS 图标回退，当前所有图标都用 Material `Icons.*`）。

### 2026-09-29T02:22:12.476Z user
<teammate-message teammate_id="team-lead" summary="请求 Flutter 探索结论汇总">
请把你对 C:\AITOY\app\flutter_app 的探索结论完整汇报出来（我这边尚未收到你的最终报告）。按以下结构输出，尽量密集、带具体路径与关键代码片段：

1. pubspec.yaml：name、sdk 约束、dependencies 全列表（含每个包用途注释）、assets 声明段
2. lib/ 各文件职责一行说明（main.dart / api/api_client.dart / api/models.dart / services/ble_service.dart / services/storage.dart / theme/app_theme.dart / pages/*.dart / widgets/todo_placeholder.dart）
3. 架构模式：状态管理（main.dart 里 MultiProvider 的现状）、路由（AppRoutes 定义与 initialRoute）、API 层封装（ApiConfig.baseUrl、ApiPaths、错误类型 ApiException）、BLE 服务（协议常量、状态机、哪些是已实现的纯逻辑 vs UnimplementedError）、存储层（SecureTokenStore / InMemoryPrefsStore）
4. models.dart 里定义的类清单
5. ble_service.dart 里 已实现的纯逻辑函数签名（AitoyAdvData.tryParse 等）
6. 代码注释语言、完成度评估（哪些是真实现、哪些是占位）
7. 是否有 test/ 目录或其他测试文件

不要省略具体标识符名称，这些将写入 CLAUDE.md。
</teammate-message>

### 2026-09-29T02:22:51.662Z assistant
# 一、pubspec.yaml 完整信息

`C:\AITOY\app\flutter_app\pubspec.yaml`（126 行）

```yaml
name: xingyou_app                  # :13
description: 星优境鸿科技 App —— AI 智能机器狗 + AI 毛绒玩偶的 C 端客户端 # :14-16
publish_to: 'none'                 # :17
version: 0.1.0+1                   # :18  骨架版本

environment:
  sdk: '>=3.0.0 <4.0.0'            # :21  需要 Dart 3
  flutter: '>=3.10.0'              # :22  Material 3 默认开启
```

**dependencies 全列表**（每包用途注释已内联在 `pubspec.yaml`）：

| 行号 | 包 | 约束 | 用途（引原文注释） |
|---|---|---|---|
| :26-27 | `flutter` | sdk | — |
| :29 | `cupertino_icons` | `^1.0.6` | 图标字体，iOS 风格图标回退 |
| :35 | `http` | `^1.2.0` | 调云智控台 REST：登录、拉产品线/型号、对话历史、记忆压缩、下发指令。选它理由：「API 面小、零传递依赖、`.timeout()` 直接可用」→ `lib/api/api_client.dart` |
| :41 | `flutter_blue_plus` | `^1.32.0` | BLE 蓝牙直连配网（核心体验：开箱即连，不用手输 WiFi）。扫描→连接→写 WiFi 凭据→等设备上报上线 → `lib/services/ble_service.dart`；协议见 `03_固件改动_BLE配网.md` |
| :47 | `provider` | `^6.1.1` | 状态管理。选它而非 riverpod 的理由（`:44-46`）：「极简 UI + 少量全局状态（登录态/设备列表），provider 无需代码生成、上手门槛最低，团队交接成本最小」→ `main.dart` 的 MultiProvider 注入点 |
| :54 | `flutter_secure_storage` | `^9.0.0` | **只放 token**（Keychain / Android Keystore 加密）。05 文档 M1 明确要求 token 不要塞进普通 SharedPreferences |
| :55 | `shared_preferences` | `^2.2.2` | 非敏感偏好：上次选的 baseUrl、主题模式、语言 |
| :60 | `intl` | `^0.19.0` | 时间格式化（「今天 10:23 / 昨天 / 07-12」）。**骨架阶段暂未调用**，等对话历史页实现时启用 |

**dev_dependencies**（:73-86）：`flutter_test`（sdk）、`flutter_lints: ^3.0.0`（注释：官方 lint 规则集，「空壳阶段的语法正确靠它兜底」）。

**被注释掉的备选依赖**（有意思的设计决策，CLAUDE.md 值得记录）：
- `:63-66` `dio: ^5.4.0` — 「什么时候换成它：需要全局拦截器（自动刷新 token）、请求重试、上传进度（固件 OTA）、更细的连接/读写分离超时。换的时候只需改 `lib/api/api_client.dart` 内部实现，对外方法签名不用动」
- `:69-71` `cached_network_image: ^3.3.1` — 商品图确定走云端之后启用
- `:81-86` `flutter_launcher_icons: ^0.13.1` / `flutter_native_splash: ^2.4.0` — 启用后加配置段再 `dart run`，规格见 `assets/brand/图标与启动图规格.md`

**assets 声明段**（:88-100）：

```yaml
flutter:
  uses-material-design: true
  assets:
    - assets/brand/        # logo.png / logo_original.png（palette.md 等说明文件也会被打包）
    - assets/products/     # row05.png ~ row30.png：26 张占位图（禁止用于详情页）
    - data/                # products.json：离线产品目录（2 条产品线 / 26 个型号）
```

配套注释（`:92-95`）声明 `assets` 与 `data` 是指向 `app/` 下同名目录的**目录联接（junction）**—— ⚠️ 此说法经我实测**不成立**，见第 8 节。

品牌字体段（`:102-108`）目前是被注释的，全用系统默认字体，「极简风格下系统字最稳、包体最小」。

另有 `flutter_launcher_icons`（`:111-117`）与 `flutter_native_splash`（`:120-126`）配置段，均被注释掉，配置已写好（深色模式 `#1F2123` 等）。

`pubspec.yaml:4-11` 有一段重要警告：**所有版本约束都是「建议值」非锁定值**，搭骨架的机器**没装 Flutter**，未执行过 `flutter pub get` 验证版本存在性；报 `does not have a version matching` 时删掉 `^x.y.z` 或改提示版本。

# 二、lib/ 各文件职责（14 个 dart 文件，3482 行）

| 文件 | 行数 | 职责 |
|---|---|---|
| `lib\main.dart` | 99 | 入口：`main()` 里 `MultiProvider` 挂载点（空列表）+ `AppRoutes` 路由名常量类 + `XingyouApp` 的 MaterialApp（主题注入 + `_routes` 路由表 + `onUnknownRoute` 兜底） |
| `lib\api\api_client.dart` | 734 | HTTP 客户端。**所有**云智控台通信的唯一出口（页面不直接发 HTTP）。含 `ApiEnvironment` 枚举、`ApiConfig`、`ApiPaths`、`ApiException`、`ApiClient`（20+ 接口方法 + `_request` 单出口） |
| `lib\api\models.dart` | 951 | 数据模型（**唯一完整实现的文件**）。字段逐项对齐 `data/products.json` 与 `02_接口清单.md` 的 N1/N2/N5 |
| `lib\services\ble_service.dart` | 709 | BLE 配网：`BlufiProtocol` 协议常量、`BleFlowState` / `BleFailure` 状态机、`AitoyAdvData` / `BleAppMessage` 解析（纯逻辑已实现）、`BleService`（插件相关方法为 UnimplementedError） |
| `lib\services\storage.dart` | 215 | 本地存储两层封装：`SecureTokenStore`（token，secure storage）+ `InMemoryPrefsStore`（非敏感偏好）；含 `StorageKeys` 键名常量、`ProvisioningCheckpoint` 配网断点、`AppStorage` 汇总入口 |
| `lib\theme\app_theme.dart` | 330 | 设计令牌 + 主题。`app_theme.dart:3` 声明「本文件是**唯一**允许写死颜色/间距/字号的地方」 |
| `lib\pages\login_page.dart` | 45 | 启动/登录页（空壳）→ 01 §2.1 / M1 |
| `lib\pages\my_products_page.dart` | 51 | 首页「我的产品」卡片列表（空壳）→ 01 §2.2 / M1。**注**：05 文档里叫 `home_page.dart`，同一页面 |
| `lib\pages\add_device_page.dart` | 58 | 添加产品 4 步配网向导（空壳）→ 01 §2.3+§4 / 03 §4+§5 / M2 |
| `lib\pages\product_detail_page.dart` | 60 | 玩偶详情：对话历史 + 记忆两个 Tab（空壳）→ 01 §2.4 / M3+M4 |
| `lib\pages\remote_page.dart` | 53 | 遥控器（机器狗专用，空壳/占位）→ 01 §2.5 红线 3 / M5 之后 |
| `lib\pages\settings_page.dart` | 49 | 设置（空壳）→ 01 §2.6 / M5 |
| `lib\pages\about_page.dart` | 46 | 关于（空壳）→ 01 §2.7 / M5+M6 |
| `lib\widgets\todo_placeholder.dart` | 82 | 空壳页面统一占位组件，显示「待实现 + 对应文档 + 里程碑」。`todo_placeholder.dart:5` 注明：业务实现完成后本文件即可删除 |

**分层约定**（README.md:102-103）：「页面只依赖 `api/` 与 `services/`，不直接发 HTTP、不直接碰 BLE 插件；颜色/间距只从 `theme/app_theme.dart` 取，页面里不要出现 `Color(0xFF...)` 与魔法数字」。

# 三、架构模式

## 3.1 状态管理：Provider（已声明，实际为空）

`lib/main.dart:38-44` —— **唯一的 provider 使用点**：

```dart
runApp(
  MultiProvider(
    // 空列表：不写类型参数，交给参数类型推断（避免直接引用 SingleChildWidget）
    providers: const [],
    child: const XingyouApp(),
  ),
);
```

`lib/main.dart:27-37` 的注释说明「骨架阶段 providers 为空是**故意的**」，并给出正式实现时的注册范例：

```dart
MultiProvider(
  providers: <SingleChildWidget>[
    ChangeNotifierProvider<AuthState>(create: (_) => AuthState(ApiClient())),
    ChangeNotifierProvider<DeviceState>(create: (_) => DeviceState(ApiClient())),
    ChangeNotifierProvider<BleState>(create: (_) => BleState(BleService())),
  ],
  child: const XingyouApp(),
)
```

**现状**：7 个页面全部是无状态 `StatelessWidget`，无任何 `setState` / `ChangeNotifier` 实际使用。`provider` 仅被 `main.dart` 一个文件 import。

## 3.2 路由：命名路由表

`lib/main.dart:48-58` —— `AppRoutes` 常量类（私有构造防实例化）：

```dart
class AppRoutes {
  const AppRoutes._();
  static const String login = '/login';
  static const String myProducts = '/products';
  static const String productDetail = '/product-detail';
  static const String addDevice = '/add-device';
  static const String remote = '/remote';
  static const String settings = '/settings';
  static const String about = '/about';
}
```

`lib/main.dart:64-72` —— `_routes` 静态路由表（`static final Map<String, WidgetBuilder>`），7 条全映射到对应页面。注释：「新增页面只改这一处（同时改 AppRoutes）」。

`lib/main.dart:89` —— **`initialRoute: AppRoutes.myProducts`**。注释：骨架阶段先进「我的产品」看整体结构；接好登录后改成 `AppRoutes.login`，并用「有无 token」决定落点（见 `ApiClient.hasToken`）。

`lib/main.dart:93-96` —— `onUnknownRoute` 兜底到 `AboutPage`（「显示关于页而不是崩溃/红屏」）。

**导航约定**（`lib/main.dart:6-10`）：
- 跨页跳转统一用路由名（`AppRoutes.*`），**不要在页面里 new MaterialPageRoute** —— 这样以后接深链（设备二维码扫码进来直接到某台设备）不用改页面
- 带参数页面（产品详情/遥控）用 `arguments` 传 Model/Device，别传裸字符串 id

每个页面文件内还有自校验常量，如 `login_page.dart:28` `static const String routeName = '/login';`（注释：「与 lib/main.dart 的 AppRoutes.login 必须一致」）。

## 3.3 API 层封装

**三个环境/常量类**：

`ApiEnvironment` 枚举（`api_client.dart:32-38`）：`localDocker`（本地 Docker 云智控台）、`cloud`（云服务器正式环境）。

`ApiConfig`（`:40-59`）：
```dart
static const String localDockerBaseUrl = 'http://127.0.0.1:8002/xiaozhi';   // :49
static const String cloudBaseUrl = 'http://REPLACE_WITH_SERVER_HOST:8002/xiaozhi'; // :52 上线前必须替换
static const Duration timeout = Duration(seconds: 15);      // :55
static const Duration longTimeout = Duration(seconds: 60);  // :58 音频/固件 OTA
```
注释（`:45-48`）提醒真机调试时 127.0.0.1 指向手机自己，要换成内网 IP；Android 模拟器用 `10.0.2.2`。

`ApiPaths`（`:65-107`）—— **所有接口路径集中于此**，每条标注 02 文档编号。分 5 组：账号（A1-A8，`:69-76`）、智能体（B1-B9，`:79-87`）、设备（C1-C8，`:90-96`）、对话历史（D1，`:99`）、新增接口（N1/N2/N3/N5/N6，`:102-106`，注释「**尚未实现**，调用会 404 → 客户端必须能降级」）。

`ApiClient.baseUrl` getter（`:189-198`）：自定义地址优先于环境枚举：
```dart
String get baseUrl {
  final String? custom = customBaseUrl;
  if (custom != null && custom.isNotEmpty) return _stripTrailingSlash(custom);
  switch (environment) {
    case ApiEnvironment.localDocker: return ApiConfig.localDockerBaseUrl;
    case ApiEnvironment.cloud:       return ApiConfig.cloudBaseUrl;
  }
}
```
注释（`:188`）：「05 M0 判据 4：`grep -r "http://" lib/` 只应命中 ApiConfig 这一个地方」。

**ApiException**（`:112-163`）5 个语义化 getter：
```dart
bool get isUnauthorized => statusCode == 401 || statusCode == 403;   // :139 清 token → 回登录页
bool get isNetworkError => statusCode == null;                       // :142
bool get isServerError  => statusCode != null && statusCode! >= 500; // :145
bool get isMissing      => notImplementedYet || statusCode == 404 || statusCode == 501; // :148
String get friendlyMessage { ... }                                   // :152-158
```
字段：`message` / `statusCode` / `code` / `path` / `notImplementedYet`。
`friendlyMessage` 映射：网络→「连不上服务器，检查一下网络」、401/403→「登录状态过期了，请重新登录」、5xx→「服务器开小差了，稍后再试」、missing→「这个功能正在开通中」。
`api_client.dart:121-123` 明确要求：**禁止把 Shiro/后端原始报错直接给用户**，页面层要用 friendlyMessage 转人话。

**`_request` 单出口**（`:560-611`）：统一超时、统一错误、统一解包。签名含 `auth`（默认 true）、`timeout`、`pendingImplementation` 三个开关。`_decode`（`:628-671`）里有个**必踩的坑已处理**：手动 `utf8.decode(response.bodyBytes, allowMalformed: true)` 而非 `response.body` —— http 包在响应头没写 charset 时按 latin1 解，中文会乱码。`_isSuccessCode`（`:674-678`）兼容 `0` / `200` / `"ok"` / `"success"`。

`ApiClient` 公开方法清单：`login` [A1] `:227`、`fetchCaptcha` [A3] `:258`、`fetchPublicConfig` [A4] `:265`、`fetchCurrentUser` [A5] `:271`、`logout` `:281`、`fetchAllAgents` [B2] `:291`、`fetchMyAgents` [B1] `:299`、`fetchAgent` [B3] `:312`、`fetchDeviceStatus` [N1] `:326`、`fetchBindCode` [N2] `:337`、`bindDeviceByMac` [N3] `:351`、`bindDeviceWithCode` [C2] `:371`、`unbindDevice` [C3] `:382`、`updateDevice` [C5] `:391`、`callDeviceTool` [C8] `:411`、`fetchChatHistory` [D1] `:432`、`fetchSessionMessages` [B5] `:455`、`deleteChatHistory` [N6] `:472`、`fetchMemory` [N5] `:485`、`saveMemory` [B8] `:498`、`checkConnection` `:517`（返回记录类型 `({bool ok, String message})`）、静态 `normalizeMac` `:542`、`setToken` `:209`、`hasToken` `:202`、`dispose` `:214`。

**两个反直觉约定**（`api_client.dart:14-20`，来自 02 文档）：
1. **商品目录不走服务端**：用本地打包的 `data/products.json`（离线可用、含中文名与图）；`/agent/all`（B2）只用来**校验绑定结果**，别拿它当商品目录。
2. **设备主键是 MAC，不是 deviceId**：`GET /device/status?mac=`、`GET /device/bind-code?mac=`、`POST /device/bind`（body 传 mac）。`Client-Id` 是设备 NVS 里首次开机随机生成的 UUIDv4，**App 无法预知也无法从 MAC 推导**。

## 3.4 BLE 服务（`lib/services/ble_service.dart`）

**关键设计声明**（`ble_service.dart:18-24`）：本文件**故意不 import flutter_blue_plus**，只定义「客户端要用到的接口形状」。目的：① UI 可以先对着签名把页面搭完；② 在 `flutter pub get` 之前也能通过静态检查，不会因插件版本 API 变动而编译失败。`:26-31` 给出了 flutter_blue_plus 1.x 的 API 对应关系（`startScan`→`FlutterBluePlus.startScan(timeout:)`、`connect`→`BluetoothDevice.connect()`、`writeCreds`→`BluetoothCharacteristic.write()`、`waitOnline`→`setNotifyValue(true)` + `onValueReceived`、`disconnect`→`BluetoothDevice.disconnect()`）。

**协议常量 `BlufiProtocol`**（`:39-101`，值来自 03 §5，注释「**不要改**，改就是改协议」）：
```dart
static const String serviceUuid16 = 'FFFF';                                    // :43
static const String serviceUuid128 = '0000FFFF-0000-1000-8000-00805F9B34FB';  // :46
static const String charP2eUuid = 'FF01';   // :50  手机→设备（写）
static const String charE2pUuid = 'FF02';   // :53  设备→手机（通知）
static const String cccdUuid = '2902';      // :56  订阅 0xFF02 必须先写它
static const String advNamePrefix = 'AIToy-';       // :59  广播名 AIToy-133164
static const int companyIdTest = 0xFFFF;            // :62  测试期用，量产前须换正式 ID
static const int lineDoll = 0x01;  static const int lineDog = 0x02;  // :65-66
// BluFi 帧 type 字节（03 §5.4）
static const int typeCtrlAck = 0x00;        static const int typeSetSecMode = 0x04;
static const int typeConnToAp = 0x0C;       static const int typeGetWifiStatus = 0x14;
static const int typeDisconnectBle = 0x20;  static const int typeDataNeg = 0x01;
static const int typeStaSsid = 0x09;        static const int typeStaPasswd = 0x0D;
static const int typeWifiRep = 0x3D;        static const int typeCustomData = 0x4D;
static const int typeStaConnEndReason = 0x55;  static const int typeStaConnRssi = 0x59;
static const int fcFragment = 0x10;         // :83  置位 = 分片帧
static const int customDataMaxBytes = 512;  // :86  超出要自己拆包
// 超时（03 §5.6，固件里写死，App 侧 UI 必须按同一套做）
static const Duration dhNegotiationTimeout = Duration(seconds: 30);        // :89
static const Duration advDuration = Duration(minutes: 10);                 // :90
static const Duration ssidToPasswdTimeout = Duration(seconds: 30);         // :91
static const Duration staConnectTimeout = Duration(seconds: 30);           // :92
static const Duration dhcpTimeout = Duration(seconds: 15);                 // :93
static const Duration provisioningTotalTimeout = Duration(seconds: 120);   // :94
static const Duration provisioningUiCountdown = Duration(seconds: 90);     // :97  比固件 120s 更早给用户选项
static const Duration retryBackoff = Duration(seconds: 60);                // :100
```
注释（`:48-49`）特别提醒：写 `0xFF01`，**别和 `0xFF02` 搞反**，反了的表现是「连上了但发什么都没反应」。

**状态机 `BleFlowState`**（`:106-136`，10 个取值，「名字与顺序不要改」，对齐 01 §4.1）：
`idle` → `preflight` → `scanning` → `connecting` → `connected` → `provisioning` → `deviceOnline` → `binding` → `bound`，另有 `failed`。

**失败枚举 `BleFailure`**（`:140-176`，12 个取值，对齐 01 §4.2/§4.4 的 10 种场景，每种 UI 上都要有文案 + 自救按钮）：
`noBluetooth` / `permissionDenied` / `deviceNotFound` / `connectFailed` / `badWifiPassword`（④ 保留已输入 WiFi 名只让改密码）/ `wifiNotFound`（⑤ 多半是 5G，ESP32-S3 只支持 2.4G）/ `deviceOffline`（⑥ 配网成功但没连上服务器）/ `bindTimeout` / `boundByOthers` / `provisionTimeout` / `cancelled` / `unknown`。

**已实现的纯逻辑**（不依赖插件，可直接用/可单测 —— 见第 5 节）。

**未实现（`UnimplementedError` + TODO）的 10 个方法**：

| 行号 | 方法 | 说明 |
|---|---|---|
| `:531` | `Future<bool> ensureReady()` | 权限申请 + 蓝牙开关检查 |
| `:540` | `Future<bool> isBluetoothOn()` | 读 `FlutterBluePlus.adapterState` |
| `:550` | `Future<void> startScan({Duration timeout = const Duration(seconds: 10)})` | 扫描 + 按 `AitoyAdvData.isOurAdvName` 过滤 |
| `:560` | `Future<void> stopScan()` | |
| `:609` | `Future<void> connect(String platformId)` | connect + discoverServices + 订阅 0xFF02 + 等 DH 协商 |
| `:622` | `Future<void> writeWifiCredentials(BleWifiCredentials credentials)` | 写 SSID(0x09) + PASSWD(0x0D) + 分片 + 等 ACK |
| `:637` | `Future<BleOnlineInfo?> waitForDeviceOnline({Duration timeout = BlufiProtocol.provisioningUiCountdown})` | 订阅 0xFF02 收 done/fail + 云端轮询兜底 |
| `:649` | `Future<String?> readMacAddress()` | |
| `:656` | `Future<void> requestStopProvisioning()` | 发 `{"t":"stop"}`，固件限流 1 次/10s |
| `:662` | `Future<void> disconnect()` | |

**其它辅助类型**：`BleWifiCredentials`（`:445-458`，含安全要求注释：① 只在 BLE 链路传输；② **不要**写日志/落盘/进 shared_preferences；③ 传完立即从内存丢弃，不做「记住密码」；④ SSID 带 `-5G` 时先提示用户）、`BleOnlineInfo`（`:461-478`）、`DiscoveredDevice`（`:261-327`，含 `displayName` getter 与 `DiscoverySource` 枚举 `{ble, manualCode, qrCode}`，`:331`）。

## 3.5 存储层（`lib/services/storage.dart`）

**分两层的原因**（`:3-6`）：「敏感（token）与非敏感（上次的 baseUrl / 主题）要分开存。M1 明确要求：token 落 **secure storage**，**不要**塞进普通 SharedPreferences。」

`StorageKeys`（`:20-43`）—— 7 个键名常量，注释「**只在这里定义**，别在页面里散落字符串」：
`authToken = [凭据已隐藏] / `baseUrl = 'base_url'` / `useCustomBaseUrl = 'use_custom_base_url'` / `lastUsername = 'last_username'`（只存账号不存密码）/ `themeMode = 'theme_mode'` / `allowMemory = 'allow_memory'` / `provisioningCheckpoint = 'provisioning_checkpoint'`。

`abstract class TokenStore`（`:48-52`）：`read()` / `write(String)` / `clear()`。

`SecureTokenStore implements TokenStore`（`:54-81`）—— **3 个方法全部 `UnimplementedError`**。`:57-66` 的 TODO 给出了 FlutterSecureStorage 的完整构造参数示例（`AndroidOptions(encryptedSharedPreferences: true)`、`IOSOptions(accessibility: KeychainAccessibility.first_unlock)`）与 3 条注意：不要 print/log token；401 时必须 clear + 回登录页；登出时必须 clear。

`abstract class PrefsStore`（`:86-92`）：`getString` / `setString` / `getBool` / `setBool` / `remove`。

`InMemoryPrefsStore implements PrefsStore`（`:96-128`）—— **已实现，可直接用**（内存版，构造可传入 seed map）。`:94-95` 注释：「骨架阶段的**内存实现**：让 UI 先跑起来，不碰磁盘、不需要 await 初始化」。

`SharedPrefsStore` —— **尚未创建**，但 `:130-145` 的注释里给出了完整实现代码（含 `static Future<SharedPrefsStore> open()`），待 M1 补入本文件。

`ProvisioningCheckpoint`（`:150-184`）—— 配网断点续做（01 §4.4 ⑨：中途退出 App 重进要能续做）。字段 `mac` / `step` / `ssid`（**不要存密码**）/ `updatedAt`；`encode()` 已实现（手写 StringBuffer 拼 JSON），`tryDecode()`（`:179`）返回 null 待 M2 实现。

`AppStorage`（`:189-215`）—— 汇总入口，「App 启动时创建一次，通过 provider 注入」。`tokens` 默认 `const SecureTokenStore()`，`prefs` 默认 `InMemoryPrefsStore()`；`hasValidToken()`（`:203`）已实现；`bootstrap()`（`:210-214`）`UnimplementedError`（TODO：读 token → 塞进 `ApiClient.setToken` → 校验过期 → 决定 initialRoute）。

# 四、models.dart 类清单（9 个业务类 + 1 个泛型壳）

`lib/api/models.dart`（951 行）。文件私有工具（`:21-101`）：`_asInt` / `_asDouble` / `_asBool` / `_asString` / `_asDate`（`:47`，容错 10 位秒与 13 位毫秒时间戳）/ `_asList` / `_asMap` / `_pick`（`:76`，多 key 取值，camelCase 与 snake_case 都能拿）/ `_asLocaleMap`（`:85`，`{zh, en, es}` 多语言映射）/ `_agentIdFrom`（`:94`）。

| 类 | 行号 | 字段摘要 | 来源 |
|---|---|---|---|
| `User` | `:106-155` | `id` / `username` / `nickname` / `avatarUrl` / `phone` / `createdAt`；getter `displayName`（优先昵称）；`static const User empty` | 02 A1/A5 |
| `Sku` | `:163-233` | `code`（形如 `a-1-2`）/ `slug`（如 `santa_r05`）/ `name` / `roleType`（目前只有 `'SKU'`）/ `wake`（唤醒词拼音）/ `wakeDisplay` / `wakes`（多语言 Map）/ `agents`（多语言 agent id Map，如 `ag_santa_r05_zh`）/ `desc`；方法 `agentIdFor(String lang)`；`static const Sku empty` | 逐字段对齐 `data/products.json` |
| `Model` | `:241-353` | `modelId`（如 `doll-row05`）/ `name` / `code` / `category` / `image` / `desc` / `partNo`（货号，如 `EE3-11-16`）/ `size` / `appearance` / `wake` / `wakeDisplay` / `wakes` / `agents` / `productLineId` / `skus`；getter `hasSkus`、方法 `agentIdFor(lang)`；`static const Model empty`。⚠️ 注释：`image` 目前全是 300×224 **占位图**，详情页必须显示「待补高清图」标记 | 同上 |
| `ProductLine` | `:359-421` | `id`（`doll` / `dog`）/ `name` / `description` / `status` / `pendingReason` / `models`；getter `isRobotDog`（`id == 'dog'`）、`hasModels`；`static const ProductLine empty` | 同上 |
| `DeviceCatalog` | `:426-459` | `productLines`；getter `allModels`（扁平化）、方法 `findModel(String modelId)`；`static const DeviceCatalog empty` | `data/products.json` 根 |
| `Agent` | `:467-523` | `id`（如 `ag_santa_r05_zh`）/ `name` / `avatarUrl` / `description` / `voiceId` / `lang`（**从 id 最后一段自动推导**，`:507`）/ `enabled`；`static const Agent empty` | 02 §1.2 B2 |
| `DeviceStatus` | `:532-620` | `mac`（**业务主键**，统一转小写）/ `deviceId` / `board` / `appVersion`（固件版本）/ `online` / `lastConnectedAt` / `bound` / `boundToMe` / `agentId` / `alias` / `activationPending` / `activationExpiresAt`；getter `boundByOthers => bound && !boundToMe`（`:572`，引导联系客服而非反复试） | 02 N1 |
| `BindCode` | `:626-670` | `mac` / `code`（6 位数字验证码）/ `expiresAt` / `ttlSeconds` / `attemptsLeft`（连续失败 5 次作废）；getter `isNumericSixDigits` | 02 N2 |
| `Device` | `:679-765` | `mac` / `deviceId` / `name`（用户起的别名）/ `modelId` / `agentId` / `online` / `firmwareVersion` / `lastConnectedAt` / `boundAt`；工厂 `Device.fromStatus(DeviceStatus s, {Model? model})`（`:739`，由 N1 状态 + 本地目录型号拼出「我的设备」卡片）；`static const Device empty` | 02 C3/C5/C1/C2/N3 |
| `ChatMessage` | `:777-844` | `id` / `agentId` / `macAddress` / `sessionId` / `role`（`user`/`assistant`/`system`）/ `content` / `audioUuid` / `createdAt`；getter `isUser` / `isAssistant` / `isVisible`；`static const ChatMessage empty` | 02 §1.4 |
| `MemorySummary` | `:853-910` | `macAddress` / `agentId` / `summary`（一段人话小结）/ `items`（结构化条目）/ `updatedAt` / `raw`（服务端原始报文兜底）；getter `isEmpty` | 02 N5 |
| `Paged<T>` | `:915-951` | 泛型分页壳：`items` / `total` / `page` / `pageSize`；getter `hasMore => page * pageSize < total`；工厂 `Paged.fromJson(json, itemBuilder)`，兼容 `items` / `list` / `records` / `rows` 四种 key | 分页接口通用 |

**解析约定**（`models.dart:11-15`，M1 明确要求）：
- `fromJson` 一律容错：类型不符/字段缺失退化成默认值，**绝不抛异常**。原因：① 02 §0.4 的响应包体是「上游约定、本轮未逐条实测」；② 服务端 camelCase / snake_case 混用（本文件两种 key 都接受）
- 时间统一 `DateTime`，解析失败为 null
- **不要自己发明字段名**（`:5`）

# 五、ble_service.dart 已实现的纯逻辑（函数签名）

这些都是**不依赖 flutter_blue_plus 的真实实现**，可直接用、建议先写单测（`ble_service.dart:22-23`、README.md:171-175）：

**`AitoyAdvData`（厂商自定义数据，03 §5.3）**
```dart
static AitoyAdvData? tryParse(List<int> data)                    // :408-435
static String  shortCodeFromMac(String mac)                      // :385-389  MAC 后 3 字节 → 大写 hex
static String? shortCodeFromAdvName(String advName)              // :397-401
static bool    isOurAdvName(String advName)                      // :404-405  前缀 AIToy- 过滤
String  get shortCode                                            // :367
String? get productLineId                                       // :370-379  0x01→doll / 0x02→dog
bool    get isWaitingForProvisioning                             // :382  stage==0x01 || stage==0x05
```
`tryParse` 两种输入都兼容：14 字节含 CID 前缀 / 11 字节不含（因为 flutter_blue_plus 的 `manufacturerData` 是 `Map<int, List<int>>`，value **已经去掉公司 ID**）。线上格式（`:337-339`）：`FF 0E <CID_lo> <CID_hi> <MAC 6B> <line> <stage> <fw> <rsv> <rsv>`。固件版本解析为 `'${data[fwIdx] >> 4}.${data[fwIdx] & 0x0F}'`（`:432`）。

⚠️ `shortCodeFromAdvName` 的注释（`:392-396`）记录了一个**文档冲突**：01 §2.3 写「短码取 MAC 后 4 位」，但 03 §5.2 明确是「MAC 后 **3 字节**，6 字符 hex」（理由：2 字节只有 65536 种、同批 MAC 连号会撞名）。**以 03 为准**，因为广播名是 03 定义的线上协议。

**`BleAppMessage`（应用层 UTF-8 JSON，03 §5.5）**
```dart
static BleAppMessage? tryParse(List<int> bytes)   // :236-252  非法 JSON 返回 null（忽略不断连）
String? get mac        // :189  设备自报 {"t":"hello","mac":...}
String? get state      // :195  raw['s'] → connecting / dhcp
String? get ip         // :202  done 时
int?    get rssi       // :206
String? get reason     // :214  fail 的 reason: auth/notfound/timeout/dhcp/unknown
BleFailure get failureFromReason   // :220-233  'auth'→badWifiPassword、'notfound'→wifiNotFound、
                                   //           'dhcp'→deviceOffline、'timeout'→provisionTimeout
```
`type` 字段取值（`:184-186`）：设备→App 是 `hello` / `state` / `done` / `fail` / `bye`；App→设备是 `hello` / `stop` / `scan`。**未知 t 要忽略，不要断连**（前向兼容）。

**`DiscoveredDevice`**
```dart
factory DiscoveredDevice.fromAdvData({required String platformId, required String advName,
                                      int? rssi, AitoyAdvData? adv})   // :302-320
String get displayName   // :323-326  形如「AIToy-133164 · 133164」
```

**`BleService` 上已实现的方法**（非 UnimplementedError）：
```dart
void onAdvertisement({required String platformId, required String advName,
                      int? rssi, List<int>? manufacturerData})   // :570-597
void onNotification(List<int> bytes)                             // :684-708
void setState(BleFlowState next, {BleFailure? failure})          // :677-681  状态迁移唯一入口
void dispose()                                                   // :667-671  关 3 个 StreamController
// 只读 getter / 流
BleFlowState get state            // :499
Stream<BleFlowState> get stateStream                              // :502
Stream<List<DiscoveredDevice>> get scanResults                    // :505
Stream<BleAppMessage> get messages                                // :508
List<DiscoveredDevice> get devices                                // :510
BleFailure? get failure                                           // :513
bool get isBusy                                                   // :515-518
```
三个 `StreamController.broadcast()`（`:486-491`）：`_stateController` / `_scanController` / `_messageController`。
`onAdvertisement` 实现要点：按 `id` 去重进 map、按 `rssi` 降序排序（`(b.rssi ?? -999).compareTo(a.rssi ?? -999)`）、发布 `List.unmodifiable`。
`onNotification` 实现要点：解析失败直接 return 不断连；`state`→`provisioning`、`done`→`deviceOnline`、`fail`→`failed`（带 `failureFromReason`）、`bye` 是正常断开不是异常、未知 t 忽略。
`setState` 注释（`:675-676`）：「**单向推进**（01 §4.1 关键约束）：failed 只能回到上一个可重试状态（scanning / connected / binding），不要整个重来。」

# 六、代码注释语言与风格

**全简体中文**，高信息量密度。特征：
- 每个文件顶部：「星优境鸿科技 App —— XXX」标题 + 目录定位 + 「要做的事」/「依赖」/「⚠️ 注意事项」段落
- 大量 `⚠️` / `⛔` / `✅` / `★` 标记关键约束与红线
- **注释引用仓库文档章节号**：`01_需求与设计.md §2.1`、`02_接口清单.md §1.2`、`03_固件改动_BLE配网.md §5.3`、`04_产品目录.md`、`05_给接手的AI_任务清单.md M1`、`06_素材与待补清单.md`
- 接口方法注释带 02 编号标签：`/// [A1] 登录`、`/// [N1] 按 MAC 查设备与绑定状态 ⭐P0`
- 解释「**为什么**」而非「做了什么」：如 `pubspec.yaml:44-46` 解释为何选 provider 而非 riverpod

# 七、测试目录与其他测试文件

| 项 | 状态 |
|---|---|
| `test/` 目录 | **不存在**（`ls test/` → No such file or directory） |
| 任何测试文件 | **不存在**（`find` 全项目无 `*_test.dart`） |
| `flutter_test` 声明 | 存在（`pubspec.yaml:74-75` dev_dependencies），但无测试文件 |
| `analysis_options.yaml` | 存在（25 行）。`include: package:flutter_lints/flutter_lints.yaml`（:11）；exclude `**/*.g.dart` / `**/*.freezed.dart` / `android/**` / `ios/**`（:14-20） |
| CI 配置 | **不存在**（无 `.github/`、无 `.gitlab-ci.yml`） |
| 构建脚本 | **不存在**（无 Makefile / 脚本目录） |
| git 仓库 | **不是**（`git rev-parse --is-inside-work-tree` → fatal: not a git repository） |
| 平台目录 | `android/` `ios/` **尚未生成**（README.md:6-8 说明是手写骨架工程，搭骨架的机器没装 Flutter） |

`analysis_options.yaml:22-24` 有个刻意取舍：**故意不开启** `strict-casts` / `strict-raw-types`，因为云智控台返回体字段类型不稳定（id 有时 int 有时 String），安全解析函数需要宽松转换，「等接口定稿后再逐步收紧」。

自测命令（README.md:70-73，对齐 05 M0 判据）：
```bash
flutter analyze              # 判据 2：0 error、0 warning
grep -rn "http://" lib/      # 判据 4：只应命中 lib/api/api_client.dart 的 ApiConfig
```

# 八、完成度评估

**总体：M0 骨架已完成，0 业务逻辑。** README.md:3-5 自述：「状态：M0 骨架已完成，没有业务。每个页面都能打开、能点、能返回……不要拿去上线，也不要拿去演示功能。」

**有真实实现的（4 处）**：
1. `lib/api/models.dart`（951 行）—— **唯一完整实现的文件**，12 个类的字段 + fromJson/toJson 全部写完
2. `lib/api/api_client.dart`（734 行）—— 完整 HTTP 客户端，20+ 接口方法签名与实现都在，但**均未对接真实服务端验证**（多处标注「报文待核」）
3. `lib/services/ble_service.dart` 的纯逻辑解析部分（约 1/3：`BlufiProtocol` 常量、`AitoyAdvData`、`BleAppMessage`、`onAdvertisement`、`onNotification`、`setState`）
4. `lib/theme/app_theme.dart` 全部 + `lib/services/storage.dart` 的 `InMemoryPrefsStore` + `AppStorage.hasValidToken`

**占位/未实现的**：
- **7 个页面全部是 `TodoPlaceholder`，0 个页面有真实 UI**（每个文件 45-60 行，只有 Scaffold + AppBar + 占位组件）
- `ble_service.dart` 10 个方法 `UnimplementedError`（`:531, 540, 550, 560, 609, 622, 637, 649, 656, 662`）
- `storage.dart` 的 `SecureTokenStore` 3 个方法 + `ProvisioningCheckpoint.tryDecode` + `AppStorage.bootstrap`（5 处）
- `SharedPrefsStore` 未创建；`lib/services/catalog.dart` **尚未创建**（README.md:163 明确标注属于 M1 的活，`DeviceCatalog.fromJson` 已可直接用）
- `main.dart` providers 列表为空
- grep 统计：`UnimplementedError` / `TODO(` 共 **22 处**，仅分布 `storage.dart`（8 处）与 `ble_service.dart`（14 处）

**依赖实际使用审计**（grep `package:<pkg>` 命中的 lib 文件数）：`provider` 1（仅 `main.dart`）、`http` 1（仅 `api_client.dart`）、**`flutter_blue_plus` 0、`flutter_secure_storage` 0、`shared_preferences` 0、`intl` 0、`cupertino_icons` 0** —— 后 5 个是「已声明但尚未 import」的前置依赖。

# 九、两条必须写入 CLAUDE.md 的重要发现

## 发现 1：`assets\` 与 `data\` **不是**目录联接，是实体副本（与 README.md 描述不符）

`README.md:107-132` 与 `pubspec.yaml:92-95` 都声明 `flutter_app\assets` 与 `flutter_app\data` 是指向 `C:\AITOY\app\assets` / `data` 的**目录联接（junction）**，并给出 `mklink /J` 重建命令。**实测结论相反**：

```
$ fsutil reparsepoint query C:\AITOY\app\flutter_app\assets
错误 4390: 该文件或目录不是一个重解析点。
$ fsutil reparsepoint query C:\AITOY\app\flutter_app\data
错误 4390: 该文件或目录不是一个重解析点。
$ diff -rq C:/AITOY/app/assets C:/AITOY/app/flutter_app/assets   # 无输出，内容完全一致
$ diff -rq C:/AITOY/app/data   C:/AITOY/app/flutter_app/data     # 无输出，内容完全一致
```
（`dir /AL` 亦无输出；`stat -c %i` 显示两侧 inode 不同。）

**影响**：内容当前一致，但**修改 `C:\AITOY\app\assets\` 或 `C:\AITOY\app\data\` 不会自动同步到 flutter_app 内**，存在素材漂移风险。CLAUDE.md **不能照抄 README 的「联接」说法**，建议写成「复制副本，改素材需两处同步」或先重建联接。

## 发现 2：仓库文档体系在父目录 `C:\AITOY\app\`，代码注释大量引用其章节号

```
C:\AITOY\app\
├── 00_交接文档_App.md           27,860 字节
├── 01_需求与设计.md             25,171 字节  ← 代码注释高频引用（§2.1~§2.7 页面、§4 BLE 状态机）
├── 02_接口清单.md               34,913 字节  ← 接口编号 A1/B2/C2/N1 的来源
├── 03_固件改动_BLE配网.md       40,900 字节  ← BLE 协议 UUID/帧格式来源（§5.1~§5.7）
├── 04_产品目录.md               16,937 字节
├── 05_给接手的AI_任务清单.md    19,950 字节  ← 里程碑 M0~M6 来源
├── 06_素材与待补清单.md         12,184 字节
├── README.md                    10,468 字节
├── .mimosa\
├── assets\   data\              素材与产品目录真实位置
└── flutter_app\                 本 Flutter 工程
```

**CLAUDE.md 必须说明这个文档体系的位置与引用约定**，否则接手者看到注释里的 `§4.4` 会找不到出处。

## 发现 3（补充）：`flutter_app/README.md` 已是一份 221 行的完整工程说明书

含 8 节：怎么跑起来（含**临时目录生成平台目录**的方法，警告「不要直接在本工程跑 `flutter create .`，部分 Flutter 版本会重写 `lib/main.dart` 覆盖手写路由表」）、目录说明、素材联接、页面清单、与 05 文档的命名差异对照表、骨架阶段刻意做的 8 项取舍、版本适配表、建议开工顺序。**CLAUDE.md 应引用而非重复**，避免两处漂移。

## 发现 4（补充）：`data/products.json` 实测统计

- 根键：`_generated`（元数据，生成日期 2026-09-28 + 5 个数据来源清单）+ `productLines`
- `doll`（AI 毛绒玩偶）：**26 个型号 / 30 个 SKU**；分类分布 大玩偶/摆件 5、中玩偶/摆件 6、小玩偶/挂件 7、抱枕/扁平类 4、发光/音乐类 4
- `dog`（AI 机器狗）：**0 个型号**，`status: "pending-engineering-and-protocol"`，带 `pendingReason` 字段（工程与协议未确认）
- 型号 id 形如 `doll-row05`（与 `assets/products/rowNN.png` 一一对应）；SKU 编号 `a-1-2`；agent id 规则 `ag_<slug>_<lang>`
- 文件大小 50,297 字节

## 发现 5（补充）：代码里反复强调的三条红线

1. **红线 1**：云端 `chat_history_conf` 未打开时对话历史永远返回空 → UI 必须区分「未开通」与「还没聊过」两种空态（`api_client.dart:430-431`、`models.dart:770-773`）
2. **红线 3**：机器狗动作码只知 `0x00~0x0B`、映射未知 + 手机不支持 ESP-NOW（必然要有网关/蓝牙中转），**没确认前不要实现真实下发**（`remote_page.dart:13-19`、`api_client.dart:407-410`）
3. **安全**：WiFi 凭据不写日志、不落盘、不记住密码（`ble_service.dart:452-455`）；token 必须落 secure storage 而非 SharedPreferences（`storage.dart:5-6`）；签名文件 `*.jks` / `*.keystore` / `android/key.properties` 绝对不能入库（`.gitignore`）