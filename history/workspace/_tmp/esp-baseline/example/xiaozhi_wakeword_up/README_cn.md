# XiaoZhi AI Chatbot (Modified Version)

## 源仓库

本项目基于 [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 进行修改。

## 主要修改

### 1. ESP32-C5 相关支持优化

### 2. ESP-SPOT IMU 动作检测集成

- 在 `esp-spot` 板级支持中集成了 IMU 动作检测功能
- 通过检测 IMU 动作来触发 "up" 唤醒词上传，实现健身动作的云端互动
- 支持两种 IMU 动作模式：
  - **Push 模式** (`esp_spot_board_push.cc`): 检测推拉动作
  - **Roll 模式** (`esp_spot_board_roll.cc`): 检测滚动/翻转动作
- 通过 CMake 配置 (`CMakeLists.txt`) 选择使用哪种动作模式：
  - `CONFIG_BOARD_TYPE_ESP_SPOT_S3_PUSH` 或 `CONFIG_BOARD_TYPE_ESP_SPOT_C5_PUSH` → 使用 Push 模式
  - `CONFIG_BOARD_TYPE_ESP_SPOT_S3_ROLL` 或 `CONFIG_BOARD_TYPE_ESP_SPOT_C5_ROLL` → 使用 Roll 模式
