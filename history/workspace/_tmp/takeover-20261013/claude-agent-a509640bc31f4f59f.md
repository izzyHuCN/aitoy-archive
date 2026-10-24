### 2026-10-05T04:05:05.182Z user
You are designing a detailed implementation plan (plan mode — read-only, final output is a plan document). Target: integrate an ESP32-S3 robot dog into the existing Flutter app at `C:\AITOY\app\flutter_app`. All comments/docs in this codebase are Chinese; match that style.

# Background
- Robot dog firmware now exists at `C:\AITOY\app\robotdog\ToyDogUnified_ESP32S3\ToyDogUnified\` (Arduino/ESP32-S3, Chinese docs are the protocol source of truth). Today the app has only a "shell" remote-control page (all buttons disabled) and an abstract `RobotDogLink` interface with an `UnavailableRobotDogLink` implementation that always reports unavailable.
- User decisions (2026-10-05): (1) NO hardware testing for now — integrate only (先不测，只整合); (2) scope = implement REAL BLE remote control now + architecturally reserve cloud AI dialogue/memory for the Gen2 chip (遥控落地+云端预留); (3) user will later supply: factory-remote (keyword) protocol/keymap, Gen2 chip interface plan, Gen1/Gen2 design drawings — so keep all protocol specifics behind `RobotDogLink` + constants that are easy to swap.
- Gen1 (current test chip) firmware = purely local control, no cloud/AI hooks. Gen2 (designed, not built) adds cloud AI dialogue + memory like the AI plush toys (reuse plush cloud pattern later: agent + chat history B4/B5 + memory B3).

# Firmware protocol facts (verified from firmware docs — treat as correct)
- BLE = Nordic UART Service (NUS), test service, NO pairing/bonding/auth (production binding TBD by firmware team):
  - Advertised name: `ToyDog-S3`; Service `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`; RX (phone→dog, write) `6E400002-B5A3-F393-E0A9-E50E24DCCA9E`; TX (dog→phone, notify; needs CCCD) `6E400003-B5A3-F393-E0A9-E50E24DCCA9E`. Re-advertises after disconnect.
  - Commands = raw single bytes, no framing/JSON/ACK. ASCII chars primary (web_bluetooth.html reference client uses them); binary form = 0x80+enum index as alternative. Firmware: up to 16 command bytes per write, each byte fed individually; unknown bytes silently dropped; 30ms same-key debounce on dog side; same-key requests queue (up to 16); different key = immediate cancel of current action + clear queue + brake + common reset + start new; urgent keys STOP/BRAKE/RELEASE/OTA clear queued events. BLE stays connected during motion (the ONLY realtime interrupt channel — WiFi is strictly OFF during motion because ADC2 vs WiFi constraint; HTTP/web control cannot interrupt).
  - Command map (ASCII → ButtonId): `r` reset(0x80), `w` forward(0x81), `x` backward(0x82), `l` turn-left(0x83), `d` turn-right(0x84), `L` roll-left(0x85), `R` roll-right(0x86), `f` front-roll(0x87), `k` back-roll(0x88), `g` greet(0x89), `u` pee(0x8A), `h` handstand(0x8B), `j` frog-jump(0x8C), `t` dance(0x8D — TODO stub, NOT registered, do not expose), `q` stop+cancel(0x8E), `o` OTA window(0x8F), `b` brake(0x90), `s`/space release(0x91), `p` ADC print, `v` logs, `n` noise test, `?` help, `+`/`-`/`1`/`2`/`3` speed (0x96-0x9A).
  - Notify: throttled 200ms (5Hz) while connected; payload = plain phase string, max 20 ASCII chars, no newline. Phases (ActionManager::phase): `BOOT_RESET, IDLE, WAIT_WIFI_OFF, RESET_BEFORE, RUNNING, RESET_AFTER, OTA_MODE, FAULT, RELEASED, MANUAL_BRAKE`.
  - No telemetry (no battery/ADC over BLE). Write with response supported and preferred (web client uses writeValueWithResponse).
  - WiFi/HTTP (only inside the OTA window, port 80, Basic dog/<TELNET_PASSWORD>, can't interrupt motion) is NOT the app path — the app must use BLE.
- Verification state: compiles (app ~1.25MB of 2MB slot), host regression tests pass, but never verified on real hardware.

# App current state (verified — re-read files to confirm details)
- `lib/services/robot_dog_service.dart` (135 lines): `RobotDogLinkState {disconnected, connecting, connected, unavailable}`; `RobotAction {id, icon}` (no display name — l10n via switch); `kKnownRobotActions` = 7 entries (reset, hello, forward_roll, back_roll, left_roll, right_roll, pee; comment says 倒立 excluded because unimplemented — now it IS implemented in firmware); abstract `RobotDogLink {state, stateStream, connect(String deviceId), disconnect(), send(RobotAction)}`; `UnavailableRobotDogLink` throws UnimplementedError on connect/send. Header comments cite 红线3 — the red line is now superseded (protocol known); file needs rewrite.
- `lib/pages/remote_page.dart` (310 lines): StatelessWidget `RemotePage({this.mac})`; reads `context.watch<RobotDogLink>()`; `enabled = state == connected`; widgets: `_StatusBanner` (4-state switch), `_DogPlaceholder`, `_DPad` (4 arrows + center stop, 72×56 tonal buttons, icon-only with tooltips), `_ActionRow` (Wrap of OutlinedButton.icon over kKnownRobotActions, labels via `actionLabel(l10n, a)` switch), `_FootNote`. All onPressed are `enabled ? (){} : null` (empty closures — nothing wired). Comment line 16: "协议就绪后要改的只有一件事：给 RobotDogLink 换一个实现。本页一行都不用动。"
- `lib/main.dart`: `bootstrapApp` (line 126) builds `AppBoot`; line 191 `robotDog: UnavailableRobotDogLink()`; `buildAppRoot` provider line 105 `Provider<RobotDogLink>.value(...)`; route table line 234 `AppRoutes.remote: (context) => const RemotePage()` (does NOT read arguments); productDetail route lines 208-222 reads `args['modelId']`/`args['mac']` only (NOT agentId — ProductDetailPage itself accepts agentId and needs only agentId for chat/memory).
- `lib/routes.dart`: AppRoutes.all includes remote etc.
- `lib/services/ble_service.dart`: the plush BLE service — NOW imports flutter_blue_plus (CLAUDE.md's claim it doesn't is stale). Study its patterns: class field characteristics `_p2e/_e2p`, `connect()` lines ~726-790 (stopScan → BluetoothDevice.fromId → connectionState listener → connect(timeout) → discoverServices → find chars by uuid prefix → attach onValueReceived BEFORE setNotifyValue(true) → setState connected; fail paths set failed state; disconnect→ reconnect), scan lines ~610-714 (FlutterBluePlus.startScan(timeout), scanResults.listen, filters ads by name prefix `AIToy-`), `_sendData` writes with `withoutResponse: false`. Testing: `test/ble_service_test.dart` tests pure logic while the file imports the plugin — plugin import is OK in tests as long as no platform calls happen.
- `data/products.json`: productLines = [doll (26 models), dog (0 models, status "pending-engineering-and-protocol", has known.testDevice borrowed agent ag_gnome_r10_en; DO NOT invent models/SKUs — keep pending)].
- `lib/pages/my_products_page.dart`: dog line card disabled (onTap null when !line.hasModels, lines ~218-222) with subtitle `homeDogComingSoon` ("机器狗线敬请期待"); `_loadMyDevices` (~105-135) discovers devices only via catalog models' agentIdFor('zh') → dog can't appear today (fine).
- `lib/pages/product_line_page.dart`: generic line page; for dog shows `_EmptyLine` ("敬请期待", l10n.productLineEmpty). This may be the natural place for a dog-only "开始遥控" entry card (evaluate).
- `lib/pages/product_detail_page.dart`: chat+memory tabs; `_ready => _agentId != null`; 10s polling; reuses api_client.fetchAgentChatHistory / fetchMemory; this is the Gen2 reuse target for the dog (agent-driven) — no code change needed now beyond route agentId pass-through.
- Tests (currently 123 green): `test/remote_page_test.dart` enforces the shell discipline (8 behaviors incl. all buttons disabled, "开通中" copy, UnavailableRobotDogLink throws) — must be rewritten to assert real dispatch with a FakeRobotDogLink. `test/app_test.dart:392-408` walks every route (RemotePage must open safely no-args; :429-435 asserts dog card "机器狗线敬请期待"). `test/about_help_test.dart:22,52` constructs AppBoot with `robotDog: UnavailableRobotDogLink()`. `test/catalog_test.dart:45-65` asserts dog.models EMPTY ("红线3"). All tests set locale zh explicitly + localization delegates.
- i18n: `lib/l10n/app_zh.arb` / `app_en.arb` / `app_es.arb` have identical key sets; remote keys around lines 176-198 (remoteTitle, remoteState*, remoteDogName, remoteImagePending, remoteForward/Backward/TurnLeft/TurnRight/Stop, remoteActions, remoteAction*, remoteFoot*); `flutter gen-l10n` output committed under lib/l10n/gen/. New copy MUST be added to all three ARBs (es is AI-draft quality, acceptable).
- pubspec: flutter_blue_plus ^1.32.0, provider ^6.1.1 — NO new dependencies needed. Android BLE permissions + iOS Bluetooth usage description already configured (M2).

# Project disciplines (must follow)
- Page never imports the BLE plugin directly — only the `RobotDogLink` abstraction (keep this).
- Single sources of truth: routes in lib/routes.dart; colors/spacing/fonts only in lib/theme/app_theme.dart (AppColors/AppSpacing/AppSizes); l10n only via ARB files; no hardcoded http:// outside api_client.
- Tests must stay green; new tests follow existing patterns (explicit zh locale, inject fakes via bootstrapApp params — see `bleService` param at main.dart:128).
- KISS/YAGNI; no over-engineering; Chinese comments; keep existing code style.
- Doc updates required (this project keeps handover docs current): `进度与交接_App侧.md` (new dated entry), `CLAUDE.md` (红线3 superseded; fix stale "ble_service.dart 不 import flutter_blue_plus" note; add robot-dog remote section; milestone status), new `待机器狗配合.md` (firmware-side asks), `测试板台账.md` minor note if useful. Do NOT silently edit 00~06 handover docs.
- Firmware directory is reference-only; do not plan changes there. User wants no hardware testing this round; provide a manual test procedure for later.

# What to produce — a step-by-step implementation plan:
1. **Command/action model**: extend `RobotAction` with a command byte (ASCII int); full constant table (id ↔ ASCII ↔ l10n key ↔ exposed-in-UI?); UI v1 set recommendation: D-pad 前进/后退/左转/右转 + 停(center, q); action grid 复位(r)/打招呼(g)/前翻滚(f)/后翻滚(k)/左翻滚(L)/右翻滚(R)/撒尿(u)/倒立(h)/蛙跳(j); utility row 刹车(b)/释放(s) (evaluate whether to include; exclude dance (firmware TODO), OTA(o)/speed/diagnostics from consumer UI v1 but keep constants documented). Where to place constants (mirror `BlufiProtocol` inside ble_service.dart? same file as link? new file?). Keep `actionLabel` l10n switch pattern.
2. **BleRobotDogLink** (in robot_dog_service.dart, replacing UnavailableRobotDogLink as the default impl): FlutterBluePlus scan (filter by advertised name `ToyDog-S3` and/or service UUID — recommend approach given Android permission constraints already handled for plush; note multiple boards may share the same name so show MAC/platformId in the picker), connect + discoverServices + find RX/TX by UUID, subscribe TX FIRST then setNotifyValue(true), parse phase string → new `RobotDogPhase` enum + stream (plus `phase` getter), send() maps RobotAction.command → single-byte write (`withoutResponse: false`) with ≥30-50ms per-key pacing guard, urgent semantics (stop q should NOT be throttled/queued), disconnect(), connectionState listener for unexpected drops (state → disconnected), inert constructor (no plugin calls) so tests can construct; dispose. Also a scan API for the UI (startScan/stopScan + results stream of simple `RobotDogDiscovery {name, id, mac, rssi}`) — keep plugin access in service, page consumes abstractions only. Decide: reuse existing `DiscoveredDevice` type from ble_service.dart or define dog-specific lightweight type.
3. **State model**: `RobotDogLinkState` semantics update (unavailable = Bluetooth off/unsupported/no-permission; disconnected; connecting; connected) + dog phase model (map 10 firmware phases to user-facing concepts; e.g. IDLE=待机, RUNNING=动作中, RESET_BEFORE/RESET_AFTER/BOOT_RESET=复位中, WAIT_WIFI_OFF=准备中, OTA_MODE=升级中(遥控暂停), FAULT=故障, RELEASED=已释放(休眠), MANUAL_BRAKE=刹车保持). UI must disable motion buttons unless connected && phase not in {OTA_MODE, FAULT}? (evaluate; firmware drops commands during upload anyway — but grey out + explain).
4. **RemotePage redesign**: state matrix (unavailable → guidance to enable BT/permissions; disconnected → 连接控件 + scan list inline; connecting; connected → phase chip + controls enabled + 断开 button); enable-on-connected discipline maintained; when BT off during use → unavailable + guidance; scan empty state "没找到机器狗" + tips (开机/靠近/几秒重试); optional remembered-last-device quick reconnect (recommend whether to include; if yes, store platformId+mac in shared_preferences via AppStorage.prefs, key naming per StorageKeys pattern in lib/services/storage.dart); footnotes updated (同键排队/异键打断；运动时设备按设计关闭 WiFi，遥控走蓝牙 — keep honest).
5. **Entry point**: recommend dog line card (currently disabled, my_products_page.dart ~218-222) → enable ONLY for dog line → product_line_page.dart gains a dog-only "遥控机器狗" entry card (above _EmptyLine, keep 型号敬请期待 note) → RemotePage. Verify exact spots; note test updates needed (app_test:429-435 currently asserts disabled-copy "机器狗线敬请期待" — that subtitle may stay; the card becomes tappable).
6. **DI/lifecycle**: main.dart line 191 → `BleRobotDogLink()`; add optional `RobotDogLink? robotDog` param to bootstrapApp (test injection, mirror bleService param); keep single global instance via Provider; connection persists across navigation (document; disconnect only explicit or BT loss); app-level dispose considerations.
7. **Gen2 cloud reservation** (docs + minimal hooks only): /product-detail route add agentId pass-through (main.dart 208-222); NO products.json dog models; document reuse plan (dog bound device → ProductDetailPage with agentId for chat/memory; remote stays BLE because WiFi is off during motion — note C8 `callDeviceTool` exists in api_client but is NOT the motion path); binding flow for dog awaits firmware/cloud (N1/N2/N3).
8. **Tests**: rewrite test/remote_page_test.dart (fake link recording sent actions; states: disconnected disabled + connect button; connected enabled + taps dispatch correct bytes; phase display; unavailable guidance; keep l10n assertions zh+en); new pure-logic tests (command map completeness/uniqueness, phase parse incl. unknown-string tolerance, pacing guard logic if extracted); update app_test (route walk opens safely; dog card now tappable → returns/updates), about_help_test (if constructor changes), catalog_test (unchanged expected). List exact test names/assertions to change and new ones to add. Keep count of total tests reported.
9. **i18n**: enumerate new ARB keys needed (connect/disconnect/scan states/phase labels/action labels for 倒立/蛙跳/刹车/释放/footnote updates) with zh suggested copy — all three languages, identical key sets, then gen-l10n.
10. **Docs**: CLAUDE.md changes (exact sections); 进度与交接_App侧.md new entry outline; new 待机器狗配合.md content outline (production binding/auth for BLE, WiFi provisioning approach for consumer Gen2 (currently compile-time LocalSecrets.h!), NUS vs final protocol decision, factory-remote keyword protocol TODO, Gen2 interface plan awaited, app-side needs); materials-requested checklist (factory keymap, Gen2 interface plan, design drawings).
11. **Implementation order** (small verifiable steps) + **verification**: `flutter analyze` 0 issues, `flutter test` all green; manual test procedure for when hardware is available (open app → dog card → 开始遥控 → scan → connect ToyDog-S3 → press 前进 → observe motion & phase; stop/interrupt behavior; disconnect/reconnect); risks table (protocol change risk contained behind RobotDogLink; name collision; Android 10 vs 12+ permission paths; firmware never hardware-verified — expected to surface during real testing later).

Read the actual files to verify every claim before finalizing (remote_page.dart, robot_dog_service.dart, main.dart, routes.dart, ble_service.dart relevant sections, my_products_page.dart, product_line_page.dart, product_detail_page.dart, test/remote_page_test.dart, test/app_test.dart, test/catalog_test.dart, test/about_help_test.dart, lib/l10n/app_zh.arb remote section, lib/services/storage.dart StorageKeys, data/products.json dog section). Return the complete implementation plan with file-by-file changes, new file contents OUTLINE (not full code), exact test changes, ordered steps, and open questions/risks. Chinese for all suggested user-facing copy; the plan itself can be in Chinese.

### 2026-10-05T04:05:06.932Z assistant
I'll start by reading the core files to verify the current state. Let me read the robot dog service, remote page, and main.dart in parallel.

### 2026-10-05T04:05:09.449Z assistant
I'll continue verifying the codebase. Let me read the remaining key files in parallel.

### 2026-10-05T04:05:11.198Z assistant
Now let me read the BLE service (the pattern source), and the product pages.

### 2026-10-05T04:05:12.768Z assistant
Now let me read the product pages and tests.

### 2026-10-05T04:05:14.068Z assistant
Now let me read the product detail page and tests.

### 2026-10-05T04:05:15.460Z assistant
Let me read the remaining tests and l10n files.

### 2026-10-05T04:05:17.197Z assistant
Now let me read the l10n ARB file's remote section and the products.json dog section.

### 2026-10-05T04:05:20.093Z assistant
Now let me examine the docs and firmware reference. First, list the relevant directories.

### 2026-10-05T04:05:28.610Z assistant
Let me read the firmware protocol docs to verify the command map and BLE details.

### 2026-10-05T04:05:54.908Z assistant
Let me verify remaining details: pubspec deps, references to RobotDogLink, and test counts.

### 2026-10-05T04:06:29.814Z assistant
Let me inspect flutter_blue_plus internals to confirm test-safe behavior (no plugin calls at construction) and APIs available in v1.32.

### 2026-10-05T04:06:51.932Z assistant
Let me verify the platform BLE permissions and the Android manifest state.

### 2026-10-05T04:07:30.954Z assistant
Let me verify flutter_blue_plus's `isSupported` and `adapterState` behavior when no platform is available (test safety for route-walk).

### 2026-10-05T04:08:06.019Z assistant
Let me check a few remaining l10n values needed for the plan.

### 2026-10-05T04:09:41.989Z assistant
# 机器狗遥控整合实施计划（BLE 真遥控 + Gen2 云端预留）

## 0. 核对结论（先说与任务描述有出入、必须按固件纠正的三点）

我逐文件读了固件与 App 代码，绝大多数前提属实，但有三点计划必须以固件事实为准：

1. **`OTA_MODE` 不等于"升级中"**。固件 `ActionManager.h`：`IDLE` 状态下 `now - idleSince >= IDLE_WINDOW_DELAY_MS`（`NetworkConfig.h` 里 = 3000ms）就自动进入 `OtaMode`（开 WiFi 窗口）。且 `handle()` 在非上传期间**接受运动命令**（`requestBefore` 会先 `ota.close("motion/reset command")` 关窗口再复位起步）。所以 UI 若在 `OTA_MODE` 禁用运动键，机器狗空闲 3 秒后遥控就不可用了——这是功能性 bug。`OTA_MODE` 应显示为「待机（升级窗口开启）」且**不禁用**。只有真正上传中命令会被静默拒绝，而 BLE 通知里**没有任何上传标志**（`BleService.h` 只发 `manager.phase()`），这是已知风险，不是可修的 UI 问题。
2. **通知是 200ms 心跳**（`BleService::update` 每 200ms 无条件 `notify()` 当前相位），不是变化时推送。链路层要**去重**（相位变化才更新流），否则 UI 每秒重建 5 次。
3. 固件实际路径是 `C:\AITOY\app\robotdog\ToyDogUnified_ESP32S3\ToyDogUnified\`（只有一层 `ToyDogUnified`）。协议真源：`docs/button_map.md`（命令表）、`docs/mobile_test.md`（NUS 用法）、`src/hardware/NetworkConfig.h`（名字/UUID/时序）、`src/services/BleService.h`（通知 200ms/20 字符）、`src/app/ActionManager.h`（相位/排队/打断）、`src/services/InputEvent.h`（键值/紧急键）、`src/app/ActionPolicy.h`（30ms 去抖 / 16 队列）。

其余关键事实已核对：`RobotDogLink` 现只被 `main.dart`、`remote_page.dart`、两个测试引用；`main.dart` 路由表 208-222 行确实丢 `agentId`；`my_products_page.dart` 215-223 行狗线卡不可点；`catalog_test` 61-66 行断言狗线 0 型号；`remote_page_test.dart` 8 个用例、全库 123 个测试（我逐文件数过）；`flutter_blue_plus` 实解析 1.36.8；Android/iOS 蓝牙权限与用途文案已配好；`pubspec.yaml` 无需加依赖。**固件从未上板验证**（DELIVERY.md 原话：真实机械动作、BLE 噪声/时延、OTA 传输均未上板）。

---

## 1. 命令/动作模型与协议常量（`lib/services/robot_dog_service.dart` 重写）

### 1.1 常量放哪
镜像 `BlufiProtocol` 的做法：**常量 + 动作表 + 抽象 + 实现全部收在 `robot_dog_service.dart` 一个文件**（与 `ble_service.dart` 收 BluFi 一致），不新建文件、不加依赖。预计 ~500 行，仍在工程风格内。类名 `RobotDogProtocol`（App 侧命名；注释里注明固件文件真源与 `ToyDog-S3` 旧名）。

### 1.2 完整命令表（进代码的常量，全部注释注明来源 `docs/button_map.md`）

| id（l10n 键后缀） | ASCII | 字节 | 固件行为 | UI v1 |
|---|---|---|---|---|
| `reset` | r | 0x72 | 复位站立 | 动作格 |
| `forward` | w | 0x77 | 前进 V1 | D-Pad |
| `backward` | x | 0x78 | 后退 V1 | D-Pad |
| `turn_left` | l | 0x6C | 左转 V1 | D-Pad |
| `turn_right` | d | 0x64 | 右转 V1 | D-Pad |
| `roll_left` | L | 0x4C | 左翻滚 | 动作格 |
| `roll_right` | R | 0x52 | 右翻滚 | 动作格 |
| `front_roll` | f | 0x66 | 前翻滚 | 动作格 |
| `back_roll` | k | 0x6B | 后翻滚 | 动作格 |
| `greet` | g | 0x67 | 打招呼 | 动作格 |
| `pee` | u | 0x75 | 撒尿 | 动作格 |
| `handstand` | h | 0x68 | 倒立 | 动作格（**本轮新增**，固件已实现） |
| `frog_jump` | j | 0x6A | 蛙跳 | 动作格（新增） |
| `dance` | t | 0x74 | 固件 TODO 未注册 | **不暴露**，仅常量+注释 |
| `stop` | q | 0x71 | 取消+刹车+公共复位 | D-Pad 中心「停」 |
| `ota` | o | 0x6F | 开/续升级窗口（紧急键） | **不暴露**，仅常量+注释 |
| `brake` | b | 0x62 | 持续满刹车不归中（紧急键） | 工具行 |
| `release` | s | 0x73 | 持续松腿休眠（紧急键） | 工具行 |
| `position/log/noise/help` | p/v/n/? | 0x70/0x76/0x6E/0x3F | 诊断 | 不暴露，仅常量 |
| `speed_up/down/1/2/3` | +/-/1/2/3 | 0x2B/2D/31/32/33 | 调当前动作倍率 | v1 不暴露，仅常量 |

补充常量：`bleName='ToyDog-S3'`、`serviceUuid/rxUuid/txUuid`（NUS 三个 UUID）、`notifyThrottle=200ms`、`notifyMaxChars=20`、`sameKeyMinInterval=50ms`（固件 30ms 去抖 + 裕量）、`scanDuration=15s`、二进制备用编码公式（`0x80+枚举下标`）写进注释表，代码只用 ASCII（与 `web_bluetooth.html` 参考客户端一致）。

### 1.3 `RobotAction` 扩展
```dart
class RobotAction { final String id; final IconData icon;
  /// 下发的 ASCII 单字节（见 RobotDogProtocol 命令表）。不存显示名（l10n 查表）。
  final int command;
  /// 紧急键（q/b/s/o）：App 侧不节流；UI 上故障态仍可用。
  final bool urgent; }
```
- 分组常量：`kDogMoveActions`（w/x/l/d）、`kDogActionGrid`（r/g/f/k/L/R/u/h/j，9 个）、`kDogUtilityActions`（b/s）。删除旧 `kKnownRobotActions`。
- 工具行**建议保留**（刹车/释放）：{b} 是唯一"不归中的硬停"，{s} 是玩完让狗休眠的现实需要，参考客户端也暴露；文案需说明"释放=松腿趴下"。若评审要更小 diff 可砍，风险低。
- 图标建议：倒立 `Icons.sports_gymnastics`、蛙跳 `Icons.sports_martial_arts`、刹车 `Icons.pan_tool_outlined`、释放 `Icons.bedtime_outlined`。
- `actionLabel` 的 switch 扩展 4 个新 id，保留"查不到用 id"兜底。

### 1.4 `RobotDogProtocol` 里相位与解析
```dart
enum RobotDogPhase { bootReset, idle, waitWifiOff, resetBefore, running,
  resetAfter, otaMode, fault, released, manualBrake, unknown }
/// 纯函数：trim + 去空白/换行（通知无换行但容错）；空/全空白 → null（忽略这一帧）；
/// 未识别字符串 → unknown（不断连，前向兼容）
RobotDogPhase? tryParseRobotDogPhase(String raw);
```
另定义 `enum RobotDogFailure { unsupported, unavailable, connectFailed }`（不复用玩偶的 `BleFailure`，避免耦合配网语义）与 `class RobotDogDiscovery { platformId, name, rssi }`（**不复用 `DiscoveredDevice`**：那是玩偶厂商数据模型，狗没有厂商数据/短码，复用会把 ble_service 拖进来；`displayName` 显示 `名字 · platformId 尾 5 位` 用于区分同名板）。

### 1.5 节流纯逻辑
抽出 `class RobotDogPacing { static bool shouldSkip({required int command, required int? lastCommand, required bool urgent, required Duration sinceLast, required Duration minInterval}) }`：同键 <50ms 且非紧急 → 跳过（不写包，固件本来也会丢）；不同键/紧急键立即放行。**紧急键不延迟不排队**（q/b/s/o 正好是固件 `isUrgent`）。单测直接测它。

---

## 2. `BleRobotDogLink`（同文件，替代 `UnavailableRobotDogLink` 为默认实现）

### 2.1 抽象接口更新
```dart
abstract class RobotDogLink {
  RobotDogLinkState get state;               Stream<RobotDogLinkState> get stateStream;
  RobotDogPhase get phase;                   Stream<RobotDogPhase> get phaseStream;
  RobotDogFailure? get failure;              // unavailable 或最近一次 connect 失败时非空
  Stream<List<RobotDogDiscovery>> get scanResults;  List<RobotDogDiscovery> get devices;
  RobotDogDiscovery? get lastDevice;         // 上次成功连接（快速重连）
  Future<bool> ensureReady();                // 蓝牙开关/权限；失败置 state=unavailable + failure
  Future<void> startScan({Duration timeout}); Future<void> stopScan();
  Future<bool> connect(String platformId);   // 失败返回 false，state 回 disconnected
  Future<void> disconnect();
  Future<void> send(RobotAction action);     // 未连接抛 StateError（页面只在连接态可点）
  void dispose();
}
```
`RobotDogLinkState` 保留四值但**更新语义注释**：`unavailable`=蓝牙关/无权限/不支持；`disconnected`=可用但未连；`connecting`；`connected`。

### 2.2 实现要点（全部镜像 `ble_service.dart` 已验证的模式）
- **构造函数 `BleRobotDogLink({PrefsStore? prefs})` 完全惰性**：不碰插件，单测/`about_help_test` 可直接 new。初始 state = `disconnected`（未检查不等于不可用）。
- **插件调用只在用户操作路径上**（`ensureReady/startScan/connect/...`）。**页面 initState 不自动检查蓝牙**——这是刻意的：`FlutterBluePlus._invokePlatform` 首次调用会初始化并监听多个 EventChannel，在 widget test 无平台实现下会产生未处理异步错误，可能把 `app_test` 的路由遍历搞红。玩法偶配网向导也是"点开始搜索才调插件"，保持一致；代价是蓝牙没开时要等用户点一次「搜索」才看到引导（可接受）。
- `ensureReady()`：`isSupported` → `adapterState.first == on`，异常/off 收成 `failure`（unavailable/unsupported），state=unavailable；恢复时（下次调用）回 disconnected。
- `startScan`：先 `stopScan()` → `FlutterBluePlus.startScan(timeout:)` → `FlutterBluePlus.scanResults.listen(_onScanResults)`。**不传 `withServices` 做插件层过滤**（沿用 `ble_service.dart` 的理由：静默过滤难排查），在 Dart 侧按纯函数 `isToyDogAdv(name, serviceUuids)` 过滤：名字等于 `ToyDog-S3` **或** 广播 serviceUuids 含 NUS UUID（容忍未来加后缀/系统名字缺失）；按 platformId 去重、rssi 降序，推 `scanResults` 全量列表（与玩偶一致）。
- `connect(platformId)`：stopScan → state=connecting → `BluetoothDevice.fromId` → 先挂 `connectionState` 监听（disconnected 且非主动断开 → `_teardown` + state=disconnected）→ `connect(timeout: 15s)` → `discoverServices()` → 用"去连字符大写比较"找 RX/TX（NUS 是完整 128 位，无 16 位短形式，别用 `0000` 前缀逻辑）→ **先 `_tx.onValueReceived.listen` 再 `setNotifyValue(true)`**（否则丢首帧，ble_service 同款注释）→ state=connected、phase=unknown、写入 `lastDevice`（prefs 非空时存 `StorageKeys.robotDogLastPlatformId/Name`）。找不到 RX/TX（连错设备）→ 内部断开 → connectFailed。
- 连接成功后启动一次 `FlutterBluePlus.adapterState` 监听（会话期）：蓝牙被关 → teardown → state=unavailable、failure=unavailable（满足"使用中蓝牙关闭"）。
- `_onNotify(bytes)`：`utf8.decode(allowMalformed)`（20 字符内）→ `tryParseRobotDogPhase`；null 忽略；**仅相位变化才 add 到 `phaseStream`**（200ms 心跳去重）。
- `send(action)`：未连接抛 `StateError`；`RobotDogPacing.shouldSkip` 为真直接 return；否则 `_rx!.write([action.command], withoutResponse: false)`（参考客户端就是 `writeValueWithResponse`，固件 RX 同时支持 write/write-nr，选带响应）。写失败 → teardown + rethrow，由页面提示。
- `disconnect()`：幂等；取消连接/通知/适配器监听，`device.disconnect()` 吞异常，清 `_rx/_tx/_device`，state=disconnected，phase 清空。**不删 `lastDevice`**。
- `dispose()`：取消订阅、`unawaited(disconnect())`、close 三个 controller。
- 多字节写无意义（固件支持 16 字节/包但逐字节处理）；代码注释说明"一次只发一个字节，避免固件 30ms 去抖与队列语义被误用"。

---

## 3. 状态模型与 UI 相位映射

| 固件相位 | App 概念 | zh 文案 | 运动键 |
|---|---|---|---|
| `BOOT_RESET` / `RESET_BEFORE` / `RESET_AFTER` | 复位中 | 复位中 | 可用 |
| `IDLE` | 待机 | 待机 | 可用 |
| `WAIT_WIFI_OFF` | 准备中 | 准备中 | 可用 |
| `RUNNING` | 动作中 | 动作中 | 可用 |
| `OTA_MODE` | 待机·升级窗口 | 待机（升级窗口开启） | **可用**（见 §0.1；固件 3s 空闲自动进入，运动命令会关窗口） |
| `FAULT` | 故障 | 故障 | **禁用运动**，仅 q/r/b/s 可用 + 故障说明 |
| `RELEASED` | 已释放 | 已释放（休眠） | 可用 |
| `MANUAL_BRAKE` | 刹车保持 | 刹车保持 | 可用 |
| unknown / 未收到 | 状态未知 | 状态未知 | 按 connected 处理 |

规则：`连接态 = state==connected`；`recovery 键（q/r/b/s）条件 = connected`；`运动条件 = connected && phase != fault`。运动键指 D-Pad 四向 + 动作格除 reset 外的 8 个。

---

## 4. `RemotePage` 重写（`lib/pages/remote_page.dart`，StatefulWidget）

页面只依赖 `RobotDogLink` 抽象 + l10n，**不 import flutter_blue_plus**（纪律保持）。

### 4.1 状态机与布局
- 订阅 3 个流（state/phase/scanResults）在 `initState`，`dispose` 取消 + `link.stopScan()`（**不断开连接**——连接跨导航保持，只有显式断开或蓝牙丢失才断）。
- 顶部 `_StatusBanner`：四态；`unavailable` 文案改「蓝牙不可用」。
- `unavailable`：引导卡片（蓝牙没开请去系统设置打开并允许权限 / 设备不支持）+「重新检查」按钮（再调 `ensureReady`）。
- `disconnected` / `connecting` / `connected` 都渲染完整控件区，**未连接时全部禁用**（保留旧纪律）。
- `disconnected`：主按钮「搜索机器狗」（点后 `_scanning=true` + `link.startScan()` + `Timer(15s)` 到时 `stopScan`）；`lastDevice!=null` 时显示「上次连接的机器狗 · 名字/尾号」+「快速重连」；扫描中显示「正在搜索机器狗…」+「停止搜索」+ 结果列表（每行 `名字 · 尾号`，同名靠尾号区分，点行即连）；扫描结束且空 →「没找到机器狗」+「请确认机器狗已开机、在手机附近，然后重试」。
- `connecting`：「正在连接…」（**不用转圈动画**——无限动画会让 pumpAndSettle 超时，这是本工程写进 CLAUDE.md 的纪律）。
- `connected`：相位 chip（图标+文字，仅 connected 显示）+「断开连接」按钮；D-Pad/动作格/工具行按 §3 条件启用。
- `_send(a)`：`unawaited(link.send(a))` 包 try/catch；`StateError` 时弹一次 SnackBar「连接已断开，请重新连接」（用 `remoteSendFailed`），不静默。
- 底部 `_FootNote`：connected 改为诚实版「遥控走蓝牙；运动时机器狗会按设计关闭 WiFi。连按同一动作会排队，换动作会立即打断当前动作。」；unavailable 改为蓝牙引导；disconnected/connecting 保留。
- `mac` 参数保留但本期不读（未来深链/绑定用），注释说明。
- 快速重连**建议纳入**（P1 小项）：每次玩都要重连，值一个按钮；实现只在 link 内用可注入 `PrefsStore`，页面零新增依赖。若评审要更小 diff 可整块删掉（不影响其余设计）。

---

## 5. 入口路径

1. `lib/pages/my_products_page.dart`（215-223 行）：狗线卡 `onTap` 条件从 `line.hasModels ? ... : null` 改为 `(line.hasModels || line.isRobotDog) ? push(productLine, arguments: line.id) : null`；**副标题保留 `homeDogComingSoon`**（app_test 435 行断言不变），chevron 因 onTap 非空自动出现。
2. `lib/pages/product_line_page.dart`：`line?.isRobotDog == true` 时，在型号列表位置先渲染一张狗专用入口卡（新局部 widget `_DogRemoteEntryCard`：标题「遥控机器狗」、副标题「手机蓝牙直连，开机后即可遥控」、`onTap → Navigator.pushNamed(AppRoutes.remote)`），下方保留「这一线还在筹备中，敬请期待」空态。注意 `_EmptyLine` 是 `Center`，放进 `ListView` 要给高度约束（`SizedBox(height: 260)` 或改成 Padding 版），否则布局报 unbounded height。`line == null`（路由遍历无参打开）仍只显示 `_EmptyLine`，不出现狗入口。

---

## 6. DI 与生命周期（`lib/main.dart`）

- `bootstrapApp` 增加可选参数 `RobotDogLink? robotDog`（镜像 `bleService` 注入模式，126-130 行签名处）；191 行改 `robotDog: robotDog ?? BleRobotDogLink(prefs: storage.prefs)`（放在 storage 就绪之后）。
- `AppBoot.robotDog` 注释 70-72 行更新（不再是"恒不可用"）。
- `buildAppRoot` 105 行 `Provider<RobotDogLink>.value` 不变（单实例全局，连接跨页面保持，注释写明"离开遥控页不断开"）。
- 路由表 208-222 行 `productDetail` 增加 `agentId: args['agentId'] as String?`（Gen2 预留，零行为变化）；234 行 remote 路由保持无参。
- 应用级 dispose：本期不引入（进程退出由系统清理）；不做事先的 observer，避免过度设计。
- 删除 `UnavailableRobotDogLink` 类（不再需要；旧注释里的红线 3 已解除）。`about_help_test.dart` 52 行改用 `BleRobotDogLink()`（惰性构造，安全）。

---

## 7. 测试改动（逐文件）

### 7.1 重写 `test/remote_page_test.dart`（8 → 15 个）
文件内定义 `FakeRobotDogLink implements RobotDogLink`：`StreamController` 三件套 + 可控 `emitState/emitPhase/emitDevices`、`sent` 记录、`connectCalls/disconnectCalls/startScanCalls/stopScanCalls`、`readyResult`、`failure`、`lastDevice`。用例（中文名，zh 断言为主 + 1 条 en）：
1. 未连接：状态条「未连接」、方向/动作/工具全禁用、出现「搜索机器狗」、「先连接机器狗」说明。
2. 点「搜索机器狗」→ `startScanCalls==1`；两台同名设备显示不同尾号。
3. 扫描 15s 无结果 →「没找到机器狗」+ 提示（`tester.pump(15s)` 推进页面定时器）。
4. 连接中：「正在连接…」、按键保持禁用。
5. 已连接：「已连接」+ 相位 chip「待机」。
6. 点 D-Pad → 依次收到 w/x/l/d/q 命令字节。
7. 点动作格 → 收到 r/g/f/k/L/R/u/h/j；**遍寻无 t（跳舞）**。
8. 工具行 → 收到 b/s。
9. FAQ 相位 FAULT：方向与除 reset 外动作禁用；停/复位/刹车/释放可点并下发；故障说明可见。
10. FAQ 相位 OTA_MODE：**不禁用**（防回归，注释写明固件 3s 空闲自动进入）。
11. 点「断开连接」→ `disconnectCalls==1`。
12. `ensureReady` 返回 false（failure=unavailable）→ 蓝牙引导 + 「重新检查」再调 ensureReady。
13. 有 `lastDevice` → 「上次连接的机器狗」+ 快速重连携正确 platformId。
14. en 界面：Handstand / Frog jump / Brake / Release，无中文。
15. 保留：照片占位 +「产品图待补」。

### 7.2 新增 `test/robot_dog_service_test.dart`（约 13 个，纯逻辑，无插件）
- 命令表与 `docs/button_map.md` 逐字节一致（18 个常量断言，改协议必须改这里）；id/command 唯一；网格不含 dance/ota/诊断键；q/b/s urgent=true。
- 相位解析：10 个字符串→枚举；`" RUNNING\n"` 容错；未知字符串→unknown；空串→null。
- 节流：同键 <50ms 跳过、≥50ms 放行；不同键立即；紧急键立即。
- Discovery：尾号提取/同名区分；iOS 无 MAC 语义时也能显示。
（如实现时合并为 10-12 个也可，以实际为准。）

### 7.3 `test/app_test.dart`
- 392-408 行路由遍历不变（RemotePage 无参可开、不碰插件是设计约束）。
- 410-458 行：435 行断言保留；**新增 1 个用例**「机器狗线：线卡可点 → 产品线页出现「遥控机器狗」→ 进遥控页（标题「遥控器」）」，并返回不崩。
- `_routeTitles` 不变。

### 7.4 其他
- `test/about_help_test.dart`：52 行 `UnavailableRobotDogLink()` → `BleRobotDogLink()`（个数不变）。
- `test/catalog_test.dart`：行为不变；63 行 reason 文案「红线 3」改成「型号未定，待机器狗产品定义」。
- 预计总数：123 − 8 + 15 + 13 + 1 = **144**（以实跑为准，报告精确数）。

---

## 8. i18n（三份 ARB 同键集，跑 `flutter gen-l10n`）

改值（现有键）：
- `remoteStateUnavailable` →「蓝牙不可用」/“Bluetooth unavailable”/“Bluetooth no disponible”
- `remoteFootUnavailable` →「蓝牙不可用时无法遥控。请打开手机蓝牙并允许权限，然后重试。」
- `remoteFootConnected` →「遥控走蓝牙；运动时机器狗会按设计关闭 WiFi。连按同一动作会排队，换动作会立即打断当前动作。」

新增（zh 建议，en/es 同步，es 为 AI 初稿可接受）：
| 键 | zh |
|---|---|
| remoteScan | 搜索机器狗 |
| remoteScanning | 正在搜索机器狗… |
| remoteScanStop | 停止搜索 |
| remoteScanEmpty | 没找到机器狗 |
| remoteScanEmptyHint | 请确认机器狗已开机、在手机附近，然后重试。 |
| remoteDisconnect | 断开连接 |
| remoteConnectFailed | 连接失败，靠近后重试 |
| remoteLastDevice | 上次连接的机器狗 |
| remoteReconnect | 快速重连 |
| remoteBtUnsupported | 这台设备不支持蓝牙 |
| remoteBtUnavailableHint | 请在系统设置里打开蓝牙、允许 App 使用蓝牙，然后重试。 |
| remoteCheckAgain | 重新检查 |
| remoteSendFailed | 连接已断开，请重新连接 |
| remotePhaseIdle / Running / Resetting / Preparing / Ota / Fault / Released / Brake / Unknown | 待机 / 动作中 / 复位中 / 准备中 / 待机（升级窗口开启）/ 故障 / 已释放（休眠）/ 刹车保持 / 状态未知 |
| remoteFaultHint | 机器狗报告故障：可先「停」或「复位」，再试其它动作。 |
| remoteActionHandstand / FrogJump / Brake / Release | 倒立 / 蛙跳 / 刹车 / 释放 |
| remoteTools | 工具 |
| productLineDogRemoteTitle / Hint | 遥控机器狗 / 手机蓝牙直连，开机后即可遥控 |

验证：`flutter gen-l10n` 后 `l10n_untranslated.json` 应为 `{}`。

---

## 9. 文档改动

### 9.1 `C:\AITOY\app\CLAUDE.md`
- 行 10「现状」：补 2026-10-05 机器狗遥控整合（未上硬件）。
- 行 71-88 测试表：`remote_page_test` 描述改为"真遥控：命令字节/相位/禁用矩阵/Fake 链路"；新增 `robot_dog_service_test` 行；总数 123 → 实跑数。
- 行 99-102 架构清单：加 `lib/services/robot_dog_service.dart`（机器狗 BLE NUS 遥控：协议常量+相位+链路实现）。
- 行 153 **修 stale 说法**：删除"`ble_service.dart` 不 import flutter_blue_plus"，改为真实纪律："页面不 import BLE 插件；插件访问收在 `ble_service.dart` / `robot_dog_service.dart` 内部（二者都 import flutter_blue_plus 1.36.x）"。
- 行 186 **红线 3 标记解除**：改为"已解除（2026-10-05）：机器狗固件已交付（`robotdog/ToyDogUnified_ESP32S3/...`），App 按 `docs/button_map.md` 实现真 BLE 遥控；协议变更收在 `RobotDogProtocol`/`RobotDogLink` 后面，真机验证待做"。
- 行 210-227 里程碑「遥控器」条目：从"只做壳"改为"App 侧整合完成（BLE NUS 真遥控，待真机验证）"。
- 行 199-203 文档地图：加 `待机器狗配合.md`。
- 新增小节「机器狗遥控（BLE NUS 测试服务）」：UUID/名字、ASCII 单字节命令、30ms/16 队列/异键打断/紧急键、相位表与 OTA_MODE 说明、WiFi 运动时关闭（蓝牙是唯一实时通道）、无配对→量产绑定待定、Gen2 预留（动作用 BLE；对话/记忆未来走 ProductDetailPage + agentId，C8 `callDeviceTool` 不是运动路径）。

### 9.2 `C:\AITOY\app\进度与交接_App侧.md`
顶部新增「2026-10-05 · 机器狗遥控落地（真 BLE，未上硬件）」：用户决定（先不测/只整合；遥控落地+云端预留）；改动表（service/页面/入口/DI/测试/i18n）；验证结果；三个关键设计决定（OTA_MODE 不禁用、连接跨页保持、插件只在用户操作时调用）；下一步（手测清单、等用户材料）；外部依赖指针。

### 9.3 新建 `C:\AITOY\app\待机器狗配合.md`
大纲：① 协议真源与 App 已实现内容表；② P0 待固件/用户决策——量产 BLE 绑定/认证（当前无配对，谁都能控制）、多台区分（广播名固定且无 MAC，建议加厂商数据/名后缀）、消费级 WiFi 配网（现为编译期 `LocalSecrets.h`，C 端不可用；Gen2 云端对话必需）、通知契约冻结/版本化（仅相位、200ms、无 ACK；未来电量/故障码扩展）、Gen2 接口计划（agentId/设备上报/传输与运动分时）、厂内遥控关键字协议；③ App 侧已就绪可直接联调的说明；④ 材料清单（厂内键位表、Gen2 接口方案、Gen1/Gen2 设计图）；⑤ 备注（上传中命令静默拒绝、iOS 无 MAC 语义等）。

### 9.4 `C:\AITOY\测试板台账.md`（可选，小注）
末尾加「机器狗测试板（Gen1 ESP32-S3）」一行占位：MAC 待补、固件已交付未上板（2026-10-05）、首次上板后补录。

---

## 10. 实施顺序（每步可验证）

1. 基线：`flutter analyze`（0）+ `flutter test`（123 绿）。
2. `robot_dog_service.dart`：先加纯逻辑（协议常量、动作模型、相位解析、节流、Discovery）+ 新单测（此时 `UnavailableRobotDogLink` 暂留，保证可编译）。
3. 实现 `BleRobotDogLink` 与接口更新；`main.dart` 切默认实现 + 加注入参数 + `agentId` 透传；删 `UnavailableRobotDogLink`，改 `about_help_test`。
4. 三份 ARB 加键 → `flutter gen-l10n` → 检查 `l10n_untranslated.json == {}`。
5. 重写 `remote_page.dart` + 重写 `remote_page_test.dart`。
6. 入口：`my_products_page.dart` 狗线卡可点 → `product_line_page.dart` 狗入口卡 → `app_test.dart` 增用例。
7. 文档（CLAUDE/进度/待机器狗配合/台账）。
8. 终验：`flutter analyze` 0 issues；`flutter test` 全绿并报告精确数；`grep -rn "http://" lib/` 仍只命中 api_client。

## 11. 真机手测步骤（硬件可用后）
1. 按 `docs/DELIVERY.md` 烧 Gen1（USB CDC 关、UART0 43/44、`LocalSecrets.h` 填场地 WiFi）；吊起/支撑机器狗，串口留 s/q 后备。
2. App → 我的产品 → AI 机器狗 → 遥控机器狗 → 搜索 → 连接 `ToyDog-S3`（Android 记 MAC 尾号；iOS 记 UUID）。
3. 连上后 chip 应为「待机」或「待机（升级窗口开启）」（3s 空闲必进后者，属正常）。
4. 先 停/复位，再 前进：串口应见 `INPUT`/`CANCEL`/`MANAGER` 迁移，chip 走 复位中→动作中→待机。
5. 打断：前进中按 右转 应立即取消+刹车+复位+右转；连按两次同键看 `QUEUE count`。
6. 紧急：运行中 刹车→MANUAL_BRAKE、释放→RELEASED、停→复位回待机（方向键在 FAULT 下应置灰）。
7. 断开/重连：App 断开 → 狗重新广播 → 再搜可见；连接后关手机蓝牙 → App 应转「蓝牙不可用」。
8. 记录：动作时长/响应延迟、`OTA_MODE` 下按动作的实际表现、同名多板区分效果、iOS 表现。

## 12. 风险表
| 风险 | 影响 | 缓解 |
|---|---|---|
| 固件从未上板 | 真实动作/BLE 时延/噪声未知 | 本轮只整合；协议层有单测；手测清单待命；风险明示文档 |
| NUS 无配对/认证 | 附近有权限手机即可控制 | 量产绑定交固件设计；App 不假装安全；写入待配合清单 |
| 同名多板、广播无 MAC | 选择器分不清；iOS 无 MAC 语义 | 显示 platformId 尾号；建议固件加厂商数据/名后缀 |
| OTA_MODE 被误解 | 误禁用运动=遥控不可用 | chip 文案「待机（升级窗口开启）」+ 单测锁定；上传中命令静默丢弃记为已知风险 |
| 无 ACK | App 无法确认命令执行 | UI 只反映相位，不断言"已执行"；将来相位细化可增强 |
| 协议变动（ASCII/相位） | 遥控失配 | `RobotDogProtocol` 单一真源 + 单测钉值 + 文档标注 |
| 权限路径差异 | Android 10 走定位，12+ 走 BT 权限；iOS 未验 | 两套权限已配；手测按机型记录 |
| 双 BLE 服务并存 | 玩偶配网与狗扫描抢射频 | 页面退出 stopScan；两流程不并行（导航决定） |
| 测试挂死 | 插件在 FakeAsync 下调用/转圈动画 | 页面不自动调插件、不用 CircularProgressIndicator；沿用既有纪律 |

## 13. 未决问题
1. 「释放」进消费端 UI 的文案（松腿趴下可能被当成故障）需产品确认；本期建议进。
2. 长按连发（连续前进）本期不做；固件队列 16/30ms 去抖意味着节拍需实测后再定。
3. 遥控页离开不断开——若产品要求"退出即断"，改一行（本期选择保持连接）。
4. 是否给工程模式入口暴露 `o`（OTA）/速度键——本期不给。
5. `RemotePage.mac` 参数去留（未来深链/扫码绑定）待定。
6. 帮助页 FAQ 是否加"机器狗遥控连不上"；iOS 蓝牙用途文案仍写"玩偶"，建议改，文案需产品定。
7. 电量/状态遥测：固件无数据，坚持"没有真数据就不画"。

### Critical Files for Implementation
- C:\AITOY\app\flutter_app\lib\services\robot_dog_service.dart
- C:\AITOY\app\flutter_app\lib\pages\remote_page.dart
- C:\AITOY\app\flutter_app\lib\main.dart
- C:\AITOY\app\flutter_app\test\remote_page_test.dart
- C:\AITOY\app\flutter_app\lib\pages\product_line_page.dart