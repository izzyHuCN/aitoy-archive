# ESP-NOW 接收端示例

## 概述

本示例演示如何接收 ESP-NOW 消息并打印日志。它接收来自 BMI270 手势传感器（circle_ctrl 和 push_ctrl）的控制命令，并根据命令类型打印相应的日志信息。本接收端主要用于调试和测试。

## 功能特点

- **ESP-NOW 消息接收**：接收来自发送端的 ESP-NOW 广播消息
- **命令解析**：解析接收到的命令字符串
- **日志打印**：根据命令类型打印相应的日志信息
- **100ms 间隔处理**：每 100ms 最多处理一次消息（符合接收端要求）
- **支持 ESP-SPOT-C5**：针对 ESP-SPOT-C5 硬件优化

## 硬件要求

- ESP32 开发板：
  - ESP-SPOT-C5（默认配置）

## 配置

### Menuconfig 配置

1. **开发板选择**：
   ```
   Component config -> Board Selection -> ESP SPOT C5
   ```

## 使用方法

1. **编译和烧录**：
   ```bash
   idf.py build
   idf.py flash monitor
   ```

2. **运行测试**：
   - 确保发送端（circle_ctrl 或 push_ctrl）已配置并运行
   - 接收端会自动接收 ESP-NOW 消息并打印日志
   - 当发送端检测到圆形手势（circle_ctrl）或推拉动作（push_ctrl）时，接收端会打印相应的命令日志

## 输出示例

```
I (1234) ESP_NOW_RECEIVER: === ESP-NOW Receiver Example ===
I (1234) ESP_NOW_RECEIVER: Board: ESP-SPOT-C5
I (1234) ESP_NOW_RECEIVER: Channel: 1
I (1234) ESP_NOW_RECEIVER: Message processing interval: 100 ms
I (1234) ESP_NOW_RECEIVER: ========================================
I (1234) ESP_NOW_RECEIVER: Waiting for ESP-NOW messages...
I (1234) ESP_NOW_RECEIVER: Supported commands:
I (1234) ESP_NOW_RECEIVER:   - esp_hi_trun_left  (turn left)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_trun_right (turn right)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_forward     (forward)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_sway        (sway)
I (5678) ESP_NOW_RECEIVER: ========================================
I (5678) ESP_NOW_RECEIVER: Received ESP-NOW Message:
I (5678) ESP_NOW_RECEIVER:   Message: esp_hi_trun_left
I (5678) ESP_NOW_RECEIVER:   Counter: 0
I (5678) ESP_NOW_RECEIVER: ========================================
I (5678) ESP_NOW_RECEIVER: >>> Command: TURN LEFT (from +x push)
```

## 支持的命令

### 来自 circle_ctrl（圆形手势）：
- `esp_hi_trun_left`：向左转（来自顺时针圆形手势）
- `esp_hi_trun_right`：向右转（来自逆时针圆形手势）

### 来自 push_ctrl（推拉动作）：
- `esp_hi_trun_left`：向左转（来自 +y 方向推）
- `esp_hi_trun_right`：向右转（来自 -y 方向推）
- `esp_hi_forward`：前进（来自 +x 或 +z 方向推）
- `esp_hi_sway`：摇摆（来自 -x 或 -z 方向推）

## 注意事项

1. **通道匹配**：确保接收端和发送端使用相同的 Wi-Fi 通道（默认通道 1）
2. **消息间隔**：接收端每 100ms 最多处理一次消息，这是为了匹配接收端的处理要求
3. **消息队列**：使用队列缓冲接收到的消息，避免在中断回调中处理复杂逻辑
4. **内存管理**：接收到的消息在队列中动态分配内存，处理完后会自动释放

## 与发送端的集成

本接收端设计用于配合以下发送端使用：
- **circle_ctrl**：接收圆形手势检测命令（顺时针/逆时针）
- **push_ctrl**：接收推拉动作检测命令（6 个方向：+x, -x, +y, -y, +z, -z）

两个发送端使用相同的 ESP-NOW 通信协议和命令格式，因此本接收端可以兼容两者。本接收端主要用于调试和测试。如需实际控制舵狗，请使用 `esphi_receiver`。

## 工作原理

1. **初始化**：初始化 Wi-Fi 和 ESP-NOW，注册接收回调函数
2. **接收消息**：当收到 ESP-NOW 消息时，回调函数将消息放入队列
3. **处理消息**：主循环从队列中取出消息，检查时间间隔（100ms），然后处理并打印日志
4. **命令识别**：根据消息内容识别命令类型，并打印相应的日志信息

