### 2026-09-29T02:20:31.376Z user
<teammate-message teammate_id="team-lead" summary="阅读核心交接与需求文档">
阅读 C:\AITOY\app 下的以下中文文档，提取编写 CLAUDE.md 所需的关键信息。搜索广度：medium。

需要阅读的文件：
1. C:\AITOY\app\README.md
2. C:\AITOY\app\00_交接文档_App.md（最重要的交接文档，请完整读取）
3. C:\AITOY\app\01_需求与设计.md
4. C:\AITOY\app\05_给接手的AI_任务清单.md

请提取并返回：
1. 项目是什么（产品定位、目标用户、核心功能）——一两段话概括
2. 技术栈与关键技术决策（Flutter 版本、BLE 协议、后端接口、是否用了特定硬件/固件）
3. 开发/构建/运行/测试的命令（文档中提到的任何命令，例如 flutter run、flutter build、代码生成命令等）
4. 项目当前的进度状态与待办事项（哪些已完成、哪些未完成）
5. 文档中明确写出的"约定"、"规范"、"注意事项"、"禁止事项"（例如命名规范、UI 规范、必须遵守的流程）
6. 目录结构约定（每个目录/文件的用途说明）
7. 是否提到任何 lint、格式化、测试、CI 要求
8. 是否提到过时/废弃的内容或已知的坑

请直接引用文档中的原文关键句子（中文），并标注来源文件。这些内容将用于编写 CLAUDE.md。
</teammate-message>

### 2026-09-29T02:20:31.378Z user
<system-reminder>
Other agents active in this session, addressable via SendMessage({to: name, message}): main, flutter-explorer.
</system-reminder>

### 2026-09-29T02:20:32.426Z assistant
我先读取这些文档。

### 2026-09-29T02:20:34.111Z assistant
继续读取剩余两份文档。

### 2026-09-29T02:20:35.323Z assistant
我已读完四份文档。快速核实一下目录实际结构，以便准确描述（只读操作）。

### 2026-09-29T02:20:37.604Z assistant
发现 `flutter_app/` 已有骨架，含 `analysis_options.yaml`（lint 配置）。核实其内容。

### 2026-09-29T02:21:07.221Z assistant
已读完四份指定文档，并额外核实了 Flutter 骨架的实际落盘状态（`flutter_app/README.md`、`pubspec.yaml`、`analysis_options.yaml`、`lib/` 目录树）——这些是编写 CLAUDE.md 时最容易与文档描述脱节的地方。以下为提取结果。

---

# 一、项目是什么

**来源：`README.md` L11、`00_交接文档_App.md` §0**

> "给星优境鸿科技做一款面向 C 端的手机 App——汇集展示公司已上线的两条产品线（**AI 智能机器狗** / **AI 毛绒玩偶**），用**蓝牙直连**把玩偶配上网，绑定后能在 App 里看**对话历史**与**个性化记忆**，机器狗那条线还要有**手机遥控器**。"

App 名直接用公司名。做四件事（`00` §0.1 原文）：①**展示**已上线产品（两条产品线）；②用 **BLE 直连**把玩偶配上网（取代"找 WiFi + 网页输密码"的老路）；③**绑定**设备后看**对话历史**（云端存）与**个性化记忆**；④给机器狗配**手机遥控器**。

**目标用户**（`00` §1 表格）：

| 项 | 内容 |
|---|---|
| 用户是谁 | **C 端消费者**（家庭用户；实际使用者常是孩子，**下单与配网的人是家长**） |
| 为什么装 App | ①配网（不然玩偶连不上 WiFi，一句话都说不了）②看孩子和玩偶聊了什么 ③遥控机器狗 ④（未来）换角色/换人设、看成长与记忆 |
| 非目标用户 | 批发/经销商（另做后台）、内部研发（用智控台网页 `:8002`） |

**产品数据三层结构（别混）**（`00` §2）：

| 层 | 是什么 | 数量 |
|---|---|---|
| 产品线 | 品类 | **2**（玩偶 / 机器狗，机器狗线型号数 = 0 → 占位卡） |
| 型号 | 一个选品（一张选品图 = 一行） | **26（全在玩偶线）** |
| SKU / 人设 | 一角色 = 一编号 = 人设 × 3 语 | **30**（含 4 个"一图两做" A/B 双 SKU） |
| 云端 agent | 一个 SKU × 一种语言 | **90**（`ag_<角色>_<语言>`，如 `ag_santa_zh`） |

> **权威原文**：`00` §2「**App 首页展示的型号数一律以 `data\products.json` 为准，别在代码里硬写数字。**」

---

# 二、技术栈与关键技术决策

**来源：`00` §0.2（用户已拍板，别再论证）+ §4**

| 决策 | 内容与理由原文 |
|---|---|
| **框架** | **Flutter**——"一套代码出 Android + iOS；公司只有这一条 App 线，人力有限；UI 要求是'极简'，Flutter 的组件化在这类'卡片 + 大按钮'界面上效率最高。" 代价：BLE 插件（`flutter_blue_plus` 一类）Android/iOS 权限差异，iOS 需 `Info.plist` 权限描述与服务 UUID 声明 |
| **配网主路径** | **BLE 蓝牙直连**。用户原话："目前两款产品联网都需要通过 wifi 搜索和端口绑定，但对于 C 端用户来说，如果打开 App 后能直接通过蓝牙或扫描二维码的方式连接，肯定是最好的。" 选 BLE 而非二维码："二维码要**产线贴码**（多一道工序 + 贴错就废）" |
| **账号** | **复用智控台账号**（`/user/login` 已就绪），Bearer token。理由：135 个智能体、一台测试板都挂在这个账号下，另起用户体系 = 重复造轮子 + 数据割裂。**代价**：智控台是运维台，App 侧要有一层"错误翻译" |
| **记忆架构** | **云端存对话 + 自动压缩 + 记忆注入**（App 只负责展示与开/关，"App 不做本地记忆、不做本地模型"） |
| **固件 / 硬件** | 玩偶 = **ESP32-S3**（**只支持 2.4GHz WiFi**，5G 是高频现场问题）；设备对外身份**只有 MAC**（请求头 `Device-Id`）+ 开机随机 UUID；配网现状**只有 SoftAP 网页配网**（无 BLE / 无二维码 / 无 mDNS）；固件 `CONFIG_OTA_URL` 是**编译期写死**。测试板 MAC `d0:cf:13:31:64:4c` |
| **后端接口** | 智控台 `:8002`（**context-path `/xiaozhi`**，Shiro Bearer token）；语音服务 `:8000`（设备 WebSocket 路径 `/xiaozhi/v1/`）；MySQL/Redis **仅 Docker 内网，App 永远不连数据库** |

**Flutter 版本约束（以落盘工程为准，`flutter_app/pubspec.yaml` L13-L22）**：

```yaml
name: xingyou_app
environment:
  sdk: '>=3.0.0 <4.0.0'     # 需要 Dart 3
  flutter: '>=3.10.0'       # Flutter 3.10 起 Material 3 默认开启
```

`flutter_app/README.md` L14 表述为「Flutter **3.x 稳定版**（Dart 3.x）」。已声明依赖：`http ^1.2.0`、`flutter_blue_plus ^1.32.0`、`provider ^6.1.1`、`flutter_secure_storage ^9.0.0`、`shared_preferences ^2.2.2`、`intl ^0.19.0`、`cupertino_icons ^1.0.6`；dev: `flutter_test`、`flutter_lints ^3.0.0`。**所有版本号是建议值不是锁定值**（pubspec 顶部有大段说明）——pub get 报版本冲突时按提示改。

---

# 三、开发/构建/运行/测试命令

**来源：`README.md` §3、`flutter_app/README.md` §1、`05` M0/M6**

```bash
# 自检工具链（当前全会失败 → 就是"要装东西"的证据）
flutter --version
dart --version
adb version
flutter doctor -v                       # 期望 Flutter ✓ / Android toolchain ✓（许可证要 accept）/ 设备 ✓
flutter doctor --android-licenses       # 必须跑一遍

# 拉依赖 + 跑
cd C:\AITOY\app\flutter_app
flutter pub get
flutter run                             # 先 flutter devices 看列表，再 flutter run -d <id>
flutter pub upgrade --major-versions    # 想统一升到最新时

# 静态分析与自测（05 M0 判据 2、判据 4）
flutter analyze                         # 必须 0 error
grep -rn "http://" lib/                 # 只应命中 lib/api/api_client.dart 的 ApiConfig

# 生成平台目录（关键：不能在工程内直接 flutter create .）
mkdir -p /tmp/xingyou_platform && cd /tmp/xingyou_platform
flutter create --project-name xingyou_app --org com.xingyoujinghong --platforms android,ios .
cp -r android ios C:/AITOY/app/flutter_app/

# 打包（M6）
flutter build apk --release
flutter build appbundle

# 图标 / 启动图（当前在 pubspec 里被注释掉，启用后跑）
dart run flutter_launcher_icons
dart run flutter_native_splash:create

# 目录联接断了就重建（Windows，不需要管理员）
cd C:/AITOY/app/flutter_app
cmd //c "mklink /J assets ..\\assets"
cmd //c "mklink /J data ..\\data"
```

---

# 四、当前进度状态与待办

**已就位**：文档包（00~06 全部 8 份，含 README）、`assets/`、`data/products.json`、**Flutter 骨架 M0 已完成**。

**M0 已完成（实测核实，比任务清单更准确）**——`flutter_app/` 下 `lib/` 实际结构（**与 `05` 的文件清单有命名差异**）：

```
lib/
├── main.dart                    入口 + MultiProvider（providers 为空，故意留的挂载点）+ AppRoutes
├── theme/app_theme.dart         ✅ 设计令牌唯一真源（颜色/间距/圆角/字号 + AppInfo + 深浅主题）
├── api/api_client.dart          ✅ baseUrl 切换 / Bearer 注入 / 统一错误与超时
├── api/models.dart              ✅ 数据模型（字段已对齐 products.json）
├── services/ble_service.dart    ⚠️ 纯逻辑已实现（解析/状态机），插件调用是 UnimplementedError
├── services/storage.dart        ⚠️ 部分（SecureTokenStore + InMemoryPrefsStore；SharedPrefsStore 待 M1）
├── pages/  7 个空壳页面
└── widgets/todo_placeholder.dart 空壳占位组件（业务实现完就删）
```

文档清单 vs 实际路径的差异（`flutter_app/README.md` §5 明确列了对照表，**"别以为是漏文件"**）：
- `lib\services\api_client.dart` → 实际 **`lib\api\api_client.dart`**
- `lib\models\`（product.dart 等）→ 实际 **`lib\api\models.dart`**（模型集中一个文件）
- `lib\pages\home_page.dart` → 实际 **`lib\pages\my_products_page.dart`**
- `lib\services\catalog.dart` → **尚未创建**（M1 的活）

> **关键缺口**：`android/` 与 `ios/` 平台目录**尚未生成**。原文："本工程是**手写**的（搭骨架的机器上没装 Flutter，无法执行 `flutter create`），所以 `android/` 与 `ios/` 两个平台目录**尚未生成**。"

**里程碑进度**（`05` §0 总览）：

| 里程碑 | 目标 | 能否独立完成 | 前置 |
|---|---|---|---|
| M0 | 工具链 + 能跑的壳 | ✅ 完全独立 | 无（**本机没有 Flutter/Android SDK，先装**） |
| M1 | 登录 + 首页 2 产品线 / 26 型号 | ✅ 独立 | 智控台在跑 + **账号 `IzzyHu` 密码只有用户知道** |
| M2 | 蓝牙发现 → 配网 → 绑定 | ⚠️ 半独立 | **固件要有 BLE 广播**；先用"手输设备码"兜底 |
| M3 | 对话历史 | ⛔ 被云端卡住 | **云端先打开 `chat_history_conf` 落库** |
| M4 | 记忆与个性化 | ⛔ 被云端卡住 | 云端记忆/压缩服务 |
| M5 | 设置 / OTA / 关于 | ⚠️ 半独立 | 隐私政策与用户协议**要用户给** |
| M6 | 上架准备 | ⚠️ 半独立 | ★ 公司信息、备案（**2~3 个月**）、Apple 账号 |

**验收总链路**（`00` §5）——**登录 → 看到 2 条产品线 26 个型号 → 蓝牙发现玩偶并配网 → 绑定 → 对话 → App 里看到这段对话 → 重启 App 仍在**。7 条判据逐条可自测。

---

# 五、明确的约定 / 规范 / 注意事项 / 禁止事项

## 5.1 三条红线（`00` §6 + `README.md` §4，**原文照录**）

1. **对话历史现在是空的**：表和接口都在，但 `ai_agent.chat_history_conf = 0`、0 行数据 → 云端要先打开开关并补落库，App 才有东西可看。
2. **App 现在"扫不到"设备**：设备对外身份只有 MAC（`Device-Id`）与开机随机 UUID；无 BLE 广播、无二维码、无 mDNS。
3. **机器狗工程本机不存在**（`C:\AI-ROBOT-DOG` 缺失）：只知道走 ESP-NOW + 动作码表（0x00 停 / 0x01 前进 / … / 0x0B 转圈）、云端对话接 Coze → **App 里机器狗先做"壳"**。

> 一句话记忆：**历史是空的、设备是扫不到的、狗是没有的**——三件事都不在 App 这一侧解决，但 App 的验收会被它们卡住。

## 5.2 分层约定（`flutter_app/README.md` §2，**"别打破"**）

> "**分层约定（别打破）**：页面只依赖 `api/` 与 `services/`，不直接发 HTTP、不直接碰 BLE 插件；颜色/间距只从 `theme/app_theme.dart` 取，**页面里不要出现 `Color(0xFF...)` 与魔法数字**。"

> "`main.dart` 的 `MultiProvider(providers: const [])` 是空的：故意留的挂载点"

## 5.3 UI 规范（`01` §1，**用户原话是验收标准**）

> 用户原话："**app 的 ui 不用很炫酷，可以走极简主义美学，要让用户一目了然。上手门槛一定要低，如果我们不把用户当傻子，用户就会把我们当傻子。**"

**六条可执行规则**（写代码时按这个 review）：

| # | 规则 | 反例 |
|---|---|---|
| 1 | **一屏一个主任务** | 首页四个同等大按钮 |
| 2 | **大按钮**：主按钮高 ≥ 52dp，占满左右安全边距，文字 ≤ 6 字 | 两个小按钮并排 |
| 3 | **少文字**：一屏说明文字总共 ≤ 30 字；**不用技术名词** | "请输入 2.4GHz 频段 SSID 与预共享密钥（PSK）" |
| 4 | **颜色只用三类**：品牌蓝（主操作/选中）、点睛橙（强调/提醒）、中性灰 | 每页一种彩色、渐变背景 |
| 5 | **状态可见**：等待中必须有进度/动效 + 一句人话 | 转圈没文字 |
| 6 | **错误可自救**：每个错误态带**一个**明确下一步按钮 | 只弹"操作失败（-1）" |

**文案口吻**：对用户说"玩偶/机器狗/它"，不说"设备/终端/节点"；说"WiFi 密码"不说"PSK"；说"连不上"不说"连接超时"。
**无障碍**：正文 ≥16sp、点击区 ≥48dp、关键操作不用长按/手势、对比度足够。
**三态必须都实现**：`01` §2「**"状态/空态/错误态"三态必须都实现**——小程序/Demo 最容易只做"有数据的正常态"，而真实用户第一次打开时看到的是**空态**。」
**导航**：层级不超过 3 层；任何页面左上角必有返回；**底部不要 Tab 栏**。
**色值唯一真源**：`flutter_app\lib\theme\`（`01` §1 明确"本文件不写死色值，避免两处数字打架"）。

## 5.4 边界与禁止事项（`README.md` §6 + `00` §8）

**禁止：**
- ❌ **不要动** `C:\AITOY\` 下与本 App 无关的目录：`esp-spot\`、`xiaozhi-server\`、`doll-voice\`、`deploy\keys\`、`交付素材_*.zip`、`_archive\`、`BGM素材\`、`音色试听*\` 等
- ❌ **不要烧固件、不要碰串口、不要动 docker 容器**
- ❌ **不要把密钥写进 App**、不要写进任何文档再外发——"**照抄字段名可以，照抄值不行**"
- ❌ **不允许把智控台账号密码硬编码进 App**（`00` §4.3）
- ❌ **别自己猜字段**（`README.md` §1）——接口以 `02` 为准
- ❌ **最终参数以云端实现与 `02` 为准，App 侧不要硬编码任何阈值**（`00` §4.4，记忆相关）
- ❌ **别做"App 里发文字消息"**（`05` M3）——用户需求里没有，对话发生在玩偶上

**"范围外的事——明确不做，别自己加戏"**（`00` §8）：不改玩偶固件/不烧录/不碰串口；不改云端生产配置/不动 docker/不改 135 套素材；不做机器狗真实遥控实现；不做产线贴码/二维码方案；不做 App 侧本地 AI 推理/本地记忆；**不做商城/支付/订单**；不做经销商/内部管理后台；不做账号注册体系。

**跨侧约定**（`00` §3.3"三条'跨侧'约定（谁也别单方面改）"）：① 设备身份 = MAC，App 显示的"设备名"是本地备注**不写进设备**；② 配网成功后设备只认云端下发地址，**App 不参与**；③ 人设 = 云端绑定的 agent，**不在 App 里存人设**。

**不确定就标"待确认"**（`README.md` §6）："✅ 不确定的地方**标'待确认'**，别编接口、别编数字"。

## 5.5 流程约定（`05` 开头）

> "从 M0 开始，**一次只做一个里程碑**；每个里程碑都有'完成判据'，**判据不通过不许进下一个**（否则后面全是返工）。"

**每个里程碑的"不许跳过"清单**（`05` 附录）：M0 `baseUrl` 集中一处 + 主题令牌唯一真源；M1 token 存 secure storage + 错误翻译成人话；M2 扫描必须过滤 + **"配网成功但设备离线"单独一个错误态** + 断点续做；M3 **先在云端验一行数据再写 UI** + 空态与"功能开通中"分开；M4 开关与删除要**真的生效**；M5 解绑以云端确认为准 + OTA 不伪造进度；M6 release 包不带本地明文 HTTP + 签名与文案交给用户保管。

---

# 六、目录结构约定

**来源：`README.md` §2 + `flutter_app/README.md` §2/§3**

```
C:\AITOY\app\
├── 00_交接文档_App.md      主文档：目标/分工/验收/红线
├── 01_需求与设计.md        页面清单/流程时序/BLE 状态机/极简 UI 原则
├── 02_接口清单.md          云端接口规格（**接口以它为准**）
├── 03_固件改动_BLE配网.md  固件侧要加的 BLE 能力
├── 04_产品目录.md          产品数据说明（配套 data/products.json）
├── 05_给接手的AI_任务清单.md  M0~M6 施工单
├── 06_素材与待补清单.md     还缺什么、找谁要（★★★/★★/★ 三档）
├── assets\                 素材仓库：brand\（logo+色板+图标规格）、products\（26 张 300×224 占位图）
├── data\products.json      产品目录（**程序生成，别手抄**）
└── flutter_app\            Flutter 工程根目录（子目录名固定）

flutter_app/ 内部：
├── pubspec.yaml            依赖清单 + 资源声明（每个依赖都写了用途）
├── analysis_options.yaml   官方 flutter_lints 规则集
├── assets -> ../assets     目录联接（junction）
├── data   -> ../data       目录联接（junction）
├── lib\  （见上第四节的树）
└── README.md               工程 README
```

**⚠️ 两处 `assets\` 的区别（`README.md` §2 原文）**："`app\assets\`（仓库级素材）与 `flutter_app\assets\`（打包进 App 的资源）是**两处**：前者是'素材仓库'，后者是'工程内要被 `pubspec.yaml` 声明的资源'。搬素材时两边都要照顾到。"
**实际落盘是 junction 联接**（`mklink /J`），不是副本——"只保留一份，避免两份漂移"。联接断了会报 `Error detected in pubspec.yaml: No file or variants found for asset: assets/brand/`。

---

# 七、lint / 格式化 / 测试 / CI 要求

**有的：**

| 项 | 要求 | 来源 |
|---|---|---|
| **lint** | `include: package:flutter_lints/flutter_lints.yaml`（官方规则集） | `analysis_options.yaml` |
| **analyze** | **"应当零 error、零 warning"**（`analysis_options.yaml` 原文）；`05` M0 判据 2 更宽："`flutter analyze` **0 error**" | `analysis_options.yaml` / `05` M0 |
| **格式** | **文档中未提及 `dart format` 或任何格式化要求** | — |
| **测试** | **无测试框架要求、无覆盖率要求**。仅 `flutter_app/README.md` §8 建议："**建议先给它们写单测**，再接插件"（指 `ble_service.dart` 里已实现的纯解析逻辑：`AitoyAdvData.tryParse` / `shortCodeFromAdvName` / `BleAppMessage.tryParse` / `failureFromReason`）。`dev_dependencies` 里有 `flutter_test` | `flutter_app/README.md` §8 |
| **CI** | **文档中完全未提及 CI**（无 GitHub Actions / Jenkins / 流水线描述）。本目录 `.gitignore` 存在但**不是 git 仓库**（已核实 `Is a git repository: false`） | — |
| **自测判据** | 每里程碑的"完成判据"就是事实上的验收流程，`grep -rn "http://" lib/` 是唯一被写出的"机械自测命令" | `05` M0 |

**`analysis_options.yaml` 的两条刻意取舍（接手前须知）**：
- **刻意不开启 `strict-casts` / `strict-raw-types`**，原因原文："云智控台返回体的字段类型不稳定（id 有时 int 有时 String），骨架里的安全解析函数需要宽松转换；等接口定稿后再逐步收紧。"
- exclude 了 `**/*.g.dart`、`**/*.freezed.dart`（代码生成产物）、`android/**`、`ios/**`。

---

# 八、过时 / 废弃内容与已知的坑

## 8.1 明确过时或需注意
- **平台目录不存在**：`android/`、`ios/` 尚未生成，`05` M2/M5/M6 里提到的 `android\app\src\main\AndroidManifest.xml`、`ios\Runner\Info.plist` **现在都还没有**，要按 `flutter_app/README.md` 第 2 步生成后再改。
- **`05` 的文件路径清单已部分过时**（见第四节差异表）——`flutter_app/README.md` §5 就是为此写的对照表："**先看这个，别以为是漏文件**"。
- **`04_产品目录.md` / `data/products.json` 是程序生成的**："由 `voices.json` + 选品对照表 + 编号表**程序生成**，**不是手抄**"；"App 首页展示的型号数一律以 `data\products.json` 为准，别在代码里硬写数字"。
- **图是占位图**：`assets\products\` 是 **300×224 缩略图，仅占位，需高清图**；pubspec 注释更直接："row05.png ~ row30.png：26 张占位图（**禁止用于详情页**）"。
- **`todo_placeholder.dart` 是临时的**："空壳页面统一占位组件（**业务实现完就删**）"。
- **doc 与代码的阈值冲突**：`00` §4.4 明写"`MAX_ROUNDS = 20`（user 轮数上限），而本轮交接计划里写的是'10 轮' → **⚠️ 待确认**"。

## 8.2 已知的坑（**当前状态是本文件最有价值的部分**）
1. **本机 IP 会变（★高频头号坑）**：当前 `192.168.0.104`（曾从 `192.168.0.103` 变过）。**"它一变，娃娃就连不上"**（串口报 `Ota: Failed to open HTTP connection`，甚至唤醒词都不注册），因为地址在两处写死：①固件 `CONFIG_OTA_URL`（编译期，要重编重烧）②智控台 `sys_params` id 106/107。**App 侧对策：`baseUrl` 必须"一处配置、可改可切"，别散落在各个页面里。**
2. **本机缺工具链（已核实）**：`C:\Program Files\Android\` 下**只有** JDK 8 与 JDK 21，**没有** `platform-tools`（adb）/`cmdline-tools`/Android Studio；`flutter`/`dart`/`adb`/`java` 均不在 PATH。
3. **JDK 选择**：用 `C:\Program Files\Android\openjdk\jdk-21.0.8`，**别用那个 JDK 8**（新版 AGP 不支持）。
4. **Android 明文 HTTP**：本地栈是 `http://` → Android 9+ 默认禁止明文流量，要配 `network_security_config.xml`（**只允许调试用的局域网地址，不要全局放开，也别把这条带进 release 包**）；iOS 要 `NSAllowsLocalNetworking`。
5. **BLE 权限差异**：**Android 12+ 要 `BLUETOOTH_SCAN`（带 `neverForLocation`）**；Android 11 及以下要定位权限；iOS 要权限描述文案。
6. **"设备侧失败看不见"**：配网大半工作发生在玩偶那边，失败原因常只在**串口日志**里（而串口属于玩偶线）→ 要求固件把失败原因经 BLE 回执回来。
7. **2.4GHz 限制**：**ESP32-S3 不支持 5GHz** → 用户家里合并频段路由器是"最常见的现场问题"。
8. **配网成功但设备离线要单独一个错误态**：`01` §4.4-⑥"这是本项目最高频的现场故障，**必须专门做这个错误态**，别把它混进'配网失败'"。
9. **假通过陷阱**（M3）："接口返回 200 + 空数组，看起来'没报错'" → 判据 1 就是为了把它挡在门外；**"功能开通中"与"真的没聊过"是两种不同提示**。
10. **中文乱码坑**：`http` 包在响应头没写 charset 时按 latin1 解 → **响应体要手动按 UTF-8 解码**。
11. **别把容错解析"优化"掉**：`fromJson` 全部容错（字段类型不符/缺失退化默认值，不抛异常），"**别把它'优化'成严格解析，接口一改就会崩**"。
12. **`/config/**` 匿名可访问（最严重安全项）**、`/ota/**`、`/user/login` 等是**匿名白名单**——"App 侧别以为'带了 token 才安全'"；**任何一条上线卡口不过，不许上架、不许公网**。
13. **不要直接在本工程跑 `flutter create .`**："部分 Flutter 版本会重写 `lib/main.dart`，那会把我们手写的路由表和空壳页面覆盖掉。用临时目录法最稳。"

---

# 附：供 CLAUDE.md 直接引用的"最高频命令速查"

```bash
cd C:\AITOY\app\flutter_app
flutter pub get
flutter analyze                          # 必须 0 error（analysis_options.yaml 要求 0 error/0 warning）
flutter run                              # flutter devices 先看列表
grep -rn "http://" lib/                  # 只应命中 lib/api/api_client.dart
```

**相关文件绝对路径（供 CLAUDE.md 交叉引用）：**
- `C:\AITOY\app\README.md`
- `C:\AITOY\app\00_交接文档_App.md`（主文档，含三侧分工表、验收判据、三条红线）
- `C:\AITOY\app\01_需求与设计.md`（极简 UI 六条规则、7 页清单、BLE 状态机、10 条失败处理）
- `C:\AITOY\app\05_给接手的AI_任务清单.md`（M0~M6 + 不许跳过清单）
- `C:\AITOY\app\flutter_app\README.md`（**实际工程约定，与 05 有差异，务必读**）
- `C:\AITOY\app\flutter_app\pubspec.yaml`
- `C:\AITOY\app\flutter_app\analysis_options.yaml`
- `C:\AITOY\app\data\products.json`

**一句话交给下一位**（`README.md` §7 原文）：
> "**先读 `00`，再按 `05` 的 M0 把工具链装起来；App 的第一版只要能'登录 → 看到产品 → 蓝牙把玩偶配上网并绑定 → 看到那段对话'就算跑通。**"

**口径冲突优先级**（`00` 开头原文）：① 用户亲笔需求 `C:\Users\26922\Desktop\星优境鸿科技app.txt` ② 用户当场拍板的技术决策 ③ 项目主交接 v3 ④ 本文档。`README.md` 补充："口径有冲突时以 `00` 与 `02` 为准。"

### 2026-09-29T02:22:15.536Z user
<teammate-message teammate_id="team-lead" summary="请求交接文档探索结论">
请把你对 README.md / 00_交接文档_App.md / 01_需求与设计.md / 05_给接手的AI_任务清单.md 的阅读结论完整汇报出来（我这边尚未收到你的最终报告）。按以下结构输出：

1. 一句话项目定位 + 目标用户 + 核心功能（3~5 条）
2. 技术栈与关键决策（Flutter 版本、BLE、后端、第三方云「云智控台」）
3. 文档中出现的所有可执行命令（构建/运行/测试/自测判据）
4. 里程碑划分（M0~M6 各是什么、当前进度）
5. 明确的约定/规范/红线（尤其 01 里提到的"红线"条款，请原文列出）
6. 目录与文件用途约定
7. 命名规范、UI 规范、注释语言等
8. 已知的坑、过时内容、待办清单要点

请保留关键原文（中文），标注来源文件与章节号。
</teammate-message>

### 2026-09-29T02:22:59.897Z assistant
完整报告已发送给 team-lead。核心要点摘录如下（用于编写 CLAUDE.md）：

**关键更正**：`01_需求与设计.md` 中**没有独立的"红线"条款**——它只有一处"红线"字样，位于 §2.5 表格，且是**引用 `00` 的红线 3**（§2.3/§2.4 的"前置"行分别引用红线 2/红线 1）。三条红线的正式出处是 `C:\AITOY\app\00_交接文档_App.md` §6。

**另一处需注意的措辞**：智控台（`:8002`）**不是第三方云**，是本项目自建的云端管理台（`00` §9 术语表："**智控台**：云端管理台（`:8002`），账号/设备/智能体/OTA 都在这"），context-path `/xiaozhi`，Shiro Bearer token。第三方服务只有玩偶线的火山音色与机器狗线的 Coze。

**文档未覆盖、需从代码实际落盘补齐的 3 点**（四份文档都没写，我是通过读文件核实的）：
1. `flutter_app/` **M0 骨架已落盘**，`lib/` 实际路径与 `05` 清单有 4 处命名差异（`lib/api/api_client.dart`、`lib/api/models.dart`、`lib/pages/my_products_page.dart`、`catalog.dart` 尚未创建）
2. `android/`、`ios/` 平台目录**尚未生成**（手写工程，机器上没装 Flutter），`05` M2/M5/M6 里的 Manifest / Info.plist 改动都还没有载体
3. lint 配置在 `analysis_options.yaml`，要求"零 error、零 warning"，**刻意关闭** `strict-casts` / `strict-raw-types`；**全项目未提及 CI 与格式化命令**，测试也只有"建议"无强制

**三条红线原文**（`00` §6）：对话历史现在是空的（`chat_history_conf = 0`、0 行数据）／App 现在"扫不到"设备（无 BLE 广播、无二维码、无 mDNS）／机器狗工程本机不存在（`C:\AI-ROBOT-DOG` 缺失，先做壳）。记忆点："历史是空的、设备是扫不到的、狗是没有的。"

**头号坑**：本机 IP 会变（现 `192.168.0.104`，曾从 `.103` 变过）→ App 侧 `baseUrl` 必须"一处配置、可改可切"。