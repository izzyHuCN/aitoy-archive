### 2026-10-05T03:39:05.215Z user
Explore the robot dog firmware project at `C:\AITOY\app\robotdog\ToyDogUnified_ESP32S3\ToyDogUnified\` (search breadth: very thorough). Context: this is an ESP32-S3 toy robot dog firmware. I'm building a Flutter app that will control this dog (as a replacement/complement to the physical remote controller) and later integrate cloud AI dialogue + memory (Gen2). I need EXACT protocol details.

Report on:

1. **BLE service** (`src/services/BleService.h` and any related files): exact BLE service UUID, characteristic UUIDs, command frame format (JSON? binary?), MTU handling, how commands are parsed/validated (also check `src/services/UploadInputGate.h`, `src/services/InputEvent.h`, `src/services/InputManager.h`, `src/services/IInputSource.h`), how status/telemetry is reported back. Quote the exact constants.

2. **HTTP control** (`src/services/HttpControl.h`): endpoints, HTTP methods, request/response JSON format, port number, auth if any. Quote exact constants.

3. **Remote controller input** (`src/services/RemoteControllerInputSource.h`, `docs/button_map.md`): how the physical remote controller sends commands to the dog (what transport — BLE? 2.4G? IR? UART?), what command codes/names it sends, and how "keyword recognition → action" is intended to work (the user said the physical remote has keyword/voice recognition that triggers actions).

4. **Action list** (`docs/actions.md`, `src/actions/*.h`, `src/app/ActionManager.h`, `src/app/ActionPolicy.h`): the full list of actions with their exact identifiers/names and any parameters (speed, duration). Which actions exist (forward/backward/turn/roll/jump/dance/etc.).

5. **Gen1 vs Gen2 signals**: search the whole project for anything about "gen", "Gen2", "AI", "xiaozhi", "mcp", "MCP", "websocket", "voice", "chat" — does this firmware have any cloud-AI-dialogue hooks, or is it purely local control? Check `docs/assumptions.md`, `docs/migration.md`, `docs/official_sources.md`, `docs/reading_summary.md`, `docs/architecture.md`.

6. **Mobile test doc** (`docs/mobile_test.md`) and `docs/web_bluetooth.html`: how is mobile/BLE testing intended to be done — is there a documented GATT contract for a phone app? What does web_bluetooth.html demonstrate (quote the UUIDs/commands it uses — this is likely the reference client)?

7. **Docs summary**: briefly, what do `docs/DELIVERY.md`, `README.md`, `docs/architecture.md`, `docs/parameters.md`, `docs/network_setup.md`, `docs/build_report.md` say about the project's purpose, target hardware (ESP32-S3 board, test board), and delivery state?

8. **Other input sources**: `src/services/SerialInputSource.h`, `TelnetInputSource.h`, `RemoteConsole.h` — quick summary of what channels accept commands and their formats.

Report with exact file paths, exact constants (UUIDs, command names, endpoints, ports), and concise quotes. Do not modify anything.

### 2026-10-05T03:40:20.491Z assistant
All exploration complete. Findings below, with exact paths and constants.

# ToyDogUnified ESP32-S3 firmware — protocol and project report

Project root: `C:\AITOY\app\robotdog\ToyDogUnified_ESP32S3\ToyDogUnified\`
Entry: `src\main.cpp` (Arduino `setup()`/`loop()` → `src\app\RobotDog.h`). 77 files total; headers-only C++17 design, single `src/main.cpp`.

---

## 1. BLE service

Files: `src\services\BleService.h`, `src\hardware\NetworkConfig.h`, `src\services\InputEvent.h`, `src\services\IInputSource.h`, `src\services\InputManager.h`, `src\services\UploadInputGate.h`

**Exact constants** (`src\hardware\NetworkConfig.h` lines 61-64):

```cpp
static constexpr const char* BLE_NAME    = "ToyDog-S3";
static constexpr const char* BLE_SERVICE = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static constexpr const char* BLE_RX      = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static constexpr const char* BLE_TX      = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
```

This is the standard Nordic UART Service (NUS) UUID set. `TOYDOG_BLE_ENABLED` defaults to `1` (NetworkConfig.h line 40-42).

**GATT layout** (`BleService.h` lines 30-48):
- Service `6E400001...`, advertised via `adv->addServiceUUID(...)`, `setScanResponse(true)`, re-advertises on disconnect.
- RX `6E400002...`: properties `PROPERTY_WRITE | PROPERTY_WRITE_NR` (Write and Write-Without-Response). No READ, no NOTIFY.
- TX `6E400003...`: properties `PROPERTY_NOTIFY | PROPERTY_READ`, with `BLE2902` CCCD descriptor.
- No pairing/bonding, no passkey, no security (comment: "临时测试默认不配对；量产安全/遥控器协议必须另行设计"). `BLEDevice::init(NetworkConfig::BLE_NAME)` with no security setup.
- No explicit MTU negotiation (`setMTU` never called). Comment on line 2: "notify由主线程节流执行，20字节兼容默认MTU" (20-byte payload compatible with default MTU 23).

**Command frame format: raw bytes, no JSON, no framing, no checksum.**
- `static constexpr size_t kPacketBytes = 20, kCommandBytes = 16;` (BleService.h line 80)
- `onWrite` (lines 90-95): takes characteristic value, truncates to `kCommandBytes = 16` bytes, then **each byte is fed individually** to `owner.source.feed(uint8_t(data[i]), millis())`. So one write can carry up to 16 independent single-byte commands; extra bytes are discarded.
- Parsing/validation is per-byte in `src\services\InputEvent.h` `decodeButton(uint8_t c, ButtonId& b)`:
  - ASCII table: `r,w,x,l,d,L,R,f,k,g,u,h,j,t,q,o,b,s,space,p,v,n,?,+,-,1,2,3` (full table below).
  - Binary form: `if (c >= 0x80 && c < 0x80 + uint8_t(ButtonId::Count))` → `ButtonId(c - 0x80)`. Binary IDs are **not** 0..26; they are `0x80 + enum index`. `ButtonId` enum order (lines 4-33): `RESET(0), FORWARD(1), BACKWARD(2), TURN_LEFT(3), TURN_RIGHT(4), ROLL_LEFT(5), ROLL_RIGHT(6), FRONT_ROLL(7), BACK_ROLL(8), GREET(9), PEE(10), HANDSTAND(11), FROG_JUMP(12), DANCE(13), STOP(14), OTA(15), BRAKE(16), RELEASE(17), POSITION(18), LOG(19), NOISE(20), HELP(21), SPEED_UP(22), SPEED_DOWN(23), SPEED_1(24), SPEED_2(25), SPEED_3(26)` → binary `0x80..0x9A`.
  - Unknown bytes are silently dropped (`return false`).
- BLE produces only `PressType::Down` events (`BufferedInput::feed` pushes `{b, PressType::Down, now, origin}`). There are no Up/release events over BLE.
- Urgent buttons `STOP, BRAKE, RELEASE, OTA` clear that source's queued events (`isUrgent`, InputEvent.h lines 42-45; `BufferedInput::push`, IInputSource.h lines 25-27).
- Buffer: fixed 32 events per source, newest kept on overflow, overflow counter. `InputManager`: 5 sources max, same-source/same-button 30 ms debounce (`ActionPolicy::DEBOUNCE_MS`), Up events skipped, urgent keys not debounced, batch up to `kSources*kSourceCapacity = 160`, timestamp-sorted.
- During OTA upload, BLE motion commands are dropped and for 30 ms after failure (`UploadInputGate` / `NetworkConfig::INPUT_RESUME_MS = 30`).

**Status/telemetry back to phone** (`BleService::update`, lines 53-74; called from `RobotDog::loop`):
- Notify throttled to `static constexpr uint32_t kNotifyMs = 200;` (5 Hz) when connected.
- Payload: `snprintf(packet, sizeof(packet), "%.20s", status)` where status is `manager.phase()` — max 20 ASCII chars, no newline. So notifications are **plain state-name strings**, not JSON.
- State names (`ActionManager.h` lines 349-351): `BOOT_RESET, IDLE, WAIT_WIFI_OFF, RESET_BEFORE, RUNNING, RESET_AFTER, OTA_MODE, FAULT, RELEASED, MANUAL_BRAKE`.
- No ADC/battery/telemetry on BLE. Detailed logs are UART/Telnet only. TX is also READ-able but value only changes on the 200 ms notify.

---

## 2. HTTP control

File: `src\services\HttpControl.h`; port from `NetworkConfig.h` line 51: `static constexpr uint16_t TELNET_PORT = TOYDOG_TELNET_PORT, HTTP_PORT = 80, OTA_PORT = 3232;`

- Server starts only inside the WiFi/OTA window (`OtaService::startListeners()` calls `web.begin()`, `web.end()` on close). Port **80**, `NetworkServer`/`NetworkClient` (Arduino WebServer-compatible types).
- **Auth: HTTP Basic. Username `dog`, password = [凭据已隐藏] (default macro `TOYDOG_TELNET_PASSWORD "ChangeMe-Console-2026"`, NetworkConfig.h line 23). Expected header computed at begin: `snprintf(plain, "dog:%s", TELNET_PASSWORD)` → base64 → `"Basic <base64>"`. Missing/wrong → `401` with `WWW-Authenticate: Basic realm="ToyDog"`. Both `GET /` and `POST /cmd` require it.
- Endpoints:
  - `GET /` → 200, static HTML control page (`const char* page` in HttpControl.h line 151-152) with JS `fetch('/cmd',{method:'POST',body:c})` buttons. Button set: `r,w,x,l,d,L,R,f,k,g,u,h,j,q,b,s,o` (17 buttons; Chinese labels).
  - `POST /cmd` → body must be **exactly one byte**: `Content-Length` must equal string `"1"`, else `400 "one command byte required"`. Body byte decoded with the same `decodeButton()` (ASCII or 0x80+ID binary). Unknown byte → `400 "unknown command"`. Success → `202 Accepted` body `"queued; motion closes WiFi, use BLE to interrupt"`. The command is only enqueued **after** the whole response is written (`source.feed(command, now)` line 48-49).
  - Anything else → `404 Not Found` body `"use POST /cmd"`.
- Limits: `kReadBudget = 64` bytes/update, `kWriteBudget = 128`, `kTimeoutMs = 2000` (2 s per client), request buffer 768, response buffer 4096. No JSON at all. No WebSocket (explicitly documented as not implemented). Motion commands cause WiFi to close, so HTTP cannot interrupt a running action (docs: page Stop is unreachable mid-motion).

---

## 3. Remote controller input (physical remote)

Files: `src\services\RemoteControllerInputSource.h`, `docs\button_map.md`, `docs\assumptions.md`, `docs\test_plan.md` (R01)

- `RemoteControllerInputSource` is a **stub**: `class RemoteControllerInputSource final : public BufferedInput { ... InputOrigin::Remote ... }`, with `void submit(ButtonId id, PressType press, uint32_t now)` which pushes an event, and `void poll(uint32_t) override { /* TODO：在此轮询真实接收驱动；保留非阻塞接口。 */ }`.
- The **transport is unknown and not implemented**. Header comment (exact): "TODO：厂内遥控器协议、接收器引脚、CRC/重传尚未提供，不能猜测" (factory remote protocol, receiver pins, CRC/retransmission not provided — must not guess). Docs add: "如果接收器使用ESP-NOW，它需要WiFi，与当前ADC2严格互斥策略不兼容" (ESP-NOW would need WiFi, incompatible with the strict ADC2 time-sharing policy).
- The integration contract documented in `docs\button_map.md` line 37: `RemoteControllerInputSource::submit(ButtonId, PressType, timestamp)` is the factory-receiver hook; after full frame/CRC validation the driver calls submit; never write PWM in ISR/BLE callback/receive task.
- `PressType::Down` and `PressType::Long` both execute; `Up` does not trigger actions. Long-press auto-repeat is the factory driver's responsibility (button_map.md line 35).
- Command codes it would submit are the same `ButtonId` enum / `decodeButton` codes as serial/BLE/HTTP. Once submitted, the same `ActionManager::actionType(ButtonId)` mapping applies.
- **Keyword/voice recognition: nothing in this repo.** A full-project search for `关键词|keyword|语音|recogni|唤醒词|xiaozhi|小智|MCP|Gen2|LLM` found no firmware or doc support. If the physical remote does keyword recognition, it happens inside the remote/receiver, which then emits the same button IDs; this firmware only defines the `submit(ButtonId, PressType, timestamp)` handoff. There is no voice/audio input, no microphone, no keyword table, no cloud hook here.

---

## 4. Action list

Files: `src\app\ActionManager.h`, `src\app\ActionPolicy.h`, `src\actions\IAction.h`, `src\actions\*.h`, `docs\actions.md`

**ActionType enum** (`src\actions\IAction.h` lines 4-20) and registered instance name (`name()` returns Chinese) / version (all `return 1;`):

| ActionType | Button char | Binary | `name()` | Registered in RobotDog? |
|---|---|---|---|---|
| Reset (ResetOnlyAction) | `r` | 0x80 | 复位 | yes |
| Forward | `w` | 0x81 | 前进 | yes |
| Backward | `x` | 0x82 | 后退 | yes |
| TurnLeft | `l` | 0x83 | 左转 | yes |
| TurnRight | `d` | 0x84 | 右转 | yes |
| RollLeft | `L` | 0x85 | 左翻滚 | yes |
| RollRight | `R` | 0x86 | 右翻滚 | yes |
| FrontRoll | `f` | 0x87 | 前翻滚 | yes |
| BackRoll | `k` | 0x88 | 后翻滚 | yes |
| Greet | `g` | 0x89 | 打招呼 | yes |
| Pee | `u` | 0x8A | 撒尿 | yes |
| Handstand | `h` | 0x8B | 倒立 | yes |
| FrogJump | `j` | 0x8C | 蛙跳 | yes |
| Dance | `t` | 0x8D | 跳舞待实现 | **no** — `DanceActionV1` is a TODO stub, `validate()` returns false, never registered |

**Non-action commands** (ButtonId 14-26): `q` STOP (cancel + reset to stand), `o` 0x8F OTA (cancel/release + open/renew WiFi window), `b` 0x90 BRAKE (persistent full brake, no reset), `s`/space 0x91 RELEASE (persistent sleep/release, no reset), `p` 0x92 POSITION (print cached ADC), `v` 0x93 LOG toggle, `n` 0x94 NOISE (100-tick ADC diagnostic, requires WiFi off + idle/released/brake), `?` 0x95 HELP, `+`/`-` 0x96/0x97 speed ±0.1, `1/2/3` 0x98-0x9A speed presets.

**Parameters** (`src\app\ActionPolicy.h` exact constants):
```cpp
MIN_SPEED_SCALE = 0.4f, MAX_SPEED_SCALE = 3.0f, SPEED_STEP = 0.1f;
SPEED_PRESETS[3] = {0.7f, 1.0f, 1.3f};
HOLD_MID_PWM = 120, HOLD_LOW_PWM = 60;
GAIT_CYCLES = TOYDOG_GAIT_CYCLES  // default 1; 0 = continuous until interrupted
QUEUE_CAPACITY = 16;
DEBOUNCE_MS = 30;
LOG_MS = 100;
```
- Per-action default `speedScale`: Forward/Backward `1.9f`, TurnLeft/TurnRight `2.0f`, all others `1.0f`. Speed keys adjust only the currently running instance; no speed parameter can be sent in a command frame. `ActionManager` rejects speed keys when nothing is active ("SPEED ignored: no active action").
- There is **no duration parameter in the protocol**. Durations are compile-time stage constants in each action class (e.g. Forward 4-stage gait, `GAIT_CYCLES=1` per command; FrogJump sit 610, kick targets 1200/1300, total 4500 ms; Greet wave 5×800 ms; Pee LB shake 3000 ms). `docs/actions.md` has the full per-action stage table.
- Scheduling semantics: same-button requests queue (16 max, version rotation per type, currently only V1 so a same-button press queues the same V1); different button cancels immediately, clears queue, brakes, latest pending wins, then common reset before starting. All actions call the same `ResetService` before and after (`ActionManager.h` lines 402-427).
- Help string (`ActionManager::help()`): `r reset; w forward; x backward; l/d left/right; L/R side-roll; f/k front/back-roll; g greet; u pee; h handstand; j frog; t dance TODO; q STOP+reset; o OTA; b brake; s/space release; p cached ADC; v logs; n noise; +/-/123 active speed; ? help`

---

## 5. Gen1 vs Gen2 / cloud AI signals

Conclusion: **this firmware is purely local control. There are no cloud-AI-dialogue hooks, no Gen2, no gen identifiers, no xiaozhi/MCP, no voice/chat code.** Searches for `Gen2|gen1|xiaozhi|小智|MCP|websocket|voice|语音|对话|云端|chatgpt|LLM|openai|dashscope|图灵|唤醒词` across all files returned only:
- `docs\official_sources.md` line 16 and 24: WebSocket and cloud stacks were *evaluated and rejected for this phase* — "官方WebSocket实现可参考，但仍基于WiFi，不能满足本接线下运动中实时打断；当前实际交付HTTP"; RainMaker/Mesh "不能绕开ADC2约束"; "本阶段一次本地手机测试没有必要引入云栈" (no need for a cloud stack at this local-test stage).
- `src\services\HttpControl.h` line 3: "没有实现WebSocket，避免误导" (WebSocket intentionally not implemented).
- No `\bAI\b`, `\bGen\b`, `gen1`, `Gen2` matches anywhere (only false positives from `GAIT`).

Also relevant for later Gen2 work (`docs\architecture.md`, `docs\assumptions.md`):
- USB CDC is disabled because GPIO19 is nSLEEP — native USB cannot be used; UART0 on GPIO43/44 is the console.
- WiFi and ADC2 are strictly time-multiplexed: WiFi only exists inside the OTA window; any cloud connection requires redesigning that gating. No PSRAM required but 4 MB flash assumed; dual OTA slots.
- Files the user asked to check: `docs\assumptions.md` (unresolved items table: Dance source missing, factory remote protocol missing, BLE/ADC2 noise unverified, security/bonding missing), `docs\migration.md` (source-file→new-class mapping and behavior differences), `docs\official_sources.md` (Espressif/Nordic reference links and stack evaluations), `docs\reading_summary.md` (hardware/leg/ADC/reset/action summary), `docs\architecture.md` (class diagrams + manager/reset state machines, version rotation, wireless gating, upload isolation).

---

## 6. Mobile/BLE test docs and reference client

Files: `docs\mobile_test.md`, `docs\web_bluetooth.html` (also duplicated inside `docs\COMPLETE_SOURCE.md` and `docs\DELIVERY.md`)

- Primary documented tool: **Nordic nRF Connect for Mobile** (Android/iOS). ESP32-S3 is BLE-only; Classic SPP/BluetoothSerial does not apply. Steps: scan `ToyDog-S3` → connect → service `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` → write char `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` (UTF-8 single chars `r`, `w`, `d`, `q`, `s`; or Hex `72`, `77`, `64`, ...) → enable notifications on `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` to receive `RUNNING/RESET_BEFORE/OTA_MODE...` states.
- Documented contract for a phone app: NUS service with one write characteristic taking single-byte ASCII or binary button IDs (0x80+index), one notify characteristic returning plain state strings; same-button writes ≥30 ms apart; queue max 16; BLE stays connected during motion (can interrupt); no pairing/bonding; production must add binding/auth.
- **`web_bluetooth.html` is the reference Web Bluetooth client.** Exact JS constants (line 2):
```js
const service='6e400001-b5a3-f393-e0a9-e50e24dcca9e',
      rxid='6e400002-b5a3-f393-e0a9-e50e24dcca9e',
      txid='6e400003-b5a3-f393-e0a9-e50e24dcca9e';
```
It filters on the service UUID, does `requestDevice({filters:[{services:[service]}]})`, `getPrimaryService`, `getCharacteristic(rx)`, `startNotifications()` on TX, decodes notifications with `new TextDecoder().decode(...)`, and sends via `rx.writeValueWithResponse(new TextEncoder().encode(c))`. Button set: `r,w,x,l,d,L,R,f,k,g,u,h,j,q,b,s,o`. Note it uses **write-with-response**; firmware supports both.
- WiFi browser fallback documented: open `http://<logged IP>/`, Basic auth `dog`/`TELNET_PASSWORD`, page gets 202 first, then WiFi shuts down.

---

## 7. Docs summary (purpose, hardware, delivery state)

- `README.md`: "ToyDogUnified：ESP32-S3机器狗统一工程" — 12 provided actions migrated; Dance and factory-remote protocol missing (TODO). Arduino-ESP32 3.3.2, C++17. Tells you to read `docs/DELIVERY.md` first, change site network config, check GPIO19/native-USB conflict, then first UART flash.
- `docs/DELIVERY.md` (full delivery manual, also embeds network_setup/mobile_test/actions/FAQ): target board is **ESP32-S3 Dev Module**, Arduino-ESP32 **3.3.2**, Flash 4 MB (2 MB APP ×2 dual-OTA, `PartitionScheme=no_fs`, partitions.csv `app0@0x10000 size 0x1F0000`, `app1@0x200000 size 0x1F0000`), PSRAM disabled, USB CDC On Boot = Disabled (GPIO19 = DRV8833 nSLEEP), UART 115200 on GPIO43/44. Hardware: two DRV8833, 4 legs LF/RF/LB/RB on IN pairs {4,5},{6,7},{15,16},{17,18}, pots on {14,13,12,11} (ADC2), centers {1881,2763,2510,3050}, nSLEEP GPIO19, 20 kHz 8-bit PWM.
- `docs/architecture.md`: class structure, static allocation, state machines (manager: BOOT_RESET→IDLE→OTA_MODE→WAIT_WIFI_OFF→RESET_BEFORE→RUNNING→RESET_AFTER; reset: POWER_WAIT→HOMING→FINAL_BRAKE→CENTER_HOLD), version rotation (max 4 per type, 16-slot queue), interrupt behavior, radio/motion gate, upload input isolation, log format.
- `docs/parameters.md` (~150 KB): per-file dictionary of every parameter/state with default declaration, units, and tuning impact; e.g. `BackRollAction.h` `speedScale = 1.0f`, stage spans/speeds/PWM/deadbands; explicitly says runtime caches are not config.
- `docs/network_setup.md`: WiFi STA (no AP), SSID macro default `"Symbo-Launchpad"`, 2.4 GHz, unique hostname default `toydog-reset` (mDNS), OTA UDP port **3232**, Telnet port **23**, HTTP **80**, credentials via `LocalSecrets.h`; OTA window counts only connected-not-uploading time, 5 minutes (`OTA_WINDOW_MS = 300000`), idle delay 3 s (`IDLE_WINDOW_DELAY_MS = 3000`), WiFi retry 5 s up to 6× backoff; failures return full window; recovery via UART/ROM boot only.
- `docs/build_report.md`: date 2026-10-04, **no real hardware connected**. Target compile (esp32:esp32:esp32s3, 4 MB dual OTA): BLE-on app 1,246,955 bytes (61%), static 89,404 bytes (27%); BLE-off 1,042,355 bytes (51%). Host regression (C++17, `-Wall -Wextra -Werror`) passed: 40,000 filter cases, 20,000 homing cases, 373 original functions, 845 field defaults, 12 action validate/cancel. Real motion, BLE noise/latency, OTA transfer all unverified.

---

## 8. Other input channels

All feed the same byte→`ButtonId` decoder and the same `InputManager`. Poll order in `RobotDog::setup`: serial, telnet, ble, remote, http.

- `src\services\SerialInputSource.h` — UART0 `Serial`, 115200 baud (`RobotDog::kBaud = 115200`), non-blocking, max 32 bytes read per loop (`kReadBudget = 32`). Accepts ASCII command chars or binary 0x80+ID per byte.
- `src\services\TelnetInputSource.h` + `src\services\RemoteConsole.h` — TCP port 23. Line-based auth: server prints `ToyDog AUTH <password>`; first line must be `AUTH <TELNET_PASSWORD>` (exact constant), 10 s timeout (`AUTH_TIMEOUT_MS = 10000`), wrong password → `AUTH FAILED` + disconnect, success → `AUTH OK`. Telnet IAC negotiation bytes (255) stripped; read budget 32 bytes, line buffer 128; after auth, every character is fed as a command and the client also receives the live log stream (non-blocking, bounded, drops allowed). Only one test client.
- `src\services\HttpControl.h` — see section 2.
- `src\services\RemoteControllerInputSource.h` — see section 3 (stub, no transport yet).
- `src\services\BleService.h` — see section 1.

Notes that matter for a Flutter app: the only realtime interrupt channel is BLE (or UART/Telnet while WiFi is off); HTTP commands enqueue after the 202 response but then close WiFi, so HTTP cannot stop a running motion; OTA upload rejects all motion commands; BLE writes have no ACK/framing — one byte per command with a 30 ms debounce per key on the dog side.