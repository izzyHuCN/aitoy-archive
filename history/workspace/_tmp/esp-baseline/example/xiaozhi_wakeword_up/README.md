# XiaoZhi AI Chatbot (Modified Version)

## Source Repository

This project is based on [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) with modifications.

## Main Modifications

### 1. ESP32-C5 5G 

- Utilized the esp-wifi-connect component version adapted for 5G.

### 2. Wake Word Logic Modification

- Modified the wake work logic in `application.cc`

### 3. ESP-SPOT IMU Motion Detection Integration

- Integrated IMU motion detection in `esp-spot` board support
- Triggers "up" wake word upload through IMU motion detection for fitness action cloud interaction
- Supports two IMU motion modes:
  - **Push mode** (`esp_spot_board_push.cc`): Detects push/pull actions
  - **Roll mode** (`esp_spot_board_roll.cc`): Detects rolling/flipping actions
- Select motion mode via CMake configuration (`CMakeLists.txt`):
  - `CONFIG_BOARD_TYPE_ESP_SPOT_S3_PUSH` or `CONFIG_BOARD_TYPE_ESP_SPOT_C5_PUSH` → Use Push mode
  - `CONFIG_BOARD_TYPE_ESP_SPOT_S3_ROLL` or `CONFIG_BOARD_TYPE_ESP_SPOT_C5_ROLL` → Use Roll mode
