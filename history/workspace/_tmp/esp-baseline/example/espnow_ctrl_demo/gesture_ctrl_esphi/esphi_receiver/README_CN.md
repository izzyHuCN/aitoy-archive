# ESP-HI 接收端示例

## 概述

本示例演示如何接收 ESP-NOW 消息并控制舵狗执行相应动作。它接收来自 BMI270 手势传感器（circle_ctrl 和 push_ctrl）的控制命令，并根据命令类型控制舵狗执行相应动作（站立、趴下、前进、后退、左转、右转等）。

## 功能特点

- **ESP-NOW 消息接收**：接收来自发送端的 ESP-NOW 广播消息
- **命令解析**：解析接收到的命令字符串
- **舵狗控制**：根据命令类型控制舵狗执行相应动作
- **多动作支持**：支持站立、趴下、前进、后退、左转、右转、前趴、后仰、左右扭动等动作
- **ESP-HI 硬件支持**：针对 ESP-HI 硬件平台优化

## 硬件要求

- ESP-HI 硬件平台
- 舵狗硬件（舵机等）

## 配置

### Menuconfig 配置

根据具体硬件平台进行配置，选择对应的目标芯片。

## 使用方法

1. **编译和烧录**：
   ```bash
   idf.py set-target <TARGET>  # 根据硬件平台选择
   idf.py build
   idf.py flash monitor
   ```

2. **运行测试**：
   - 确保发送端（circle_ctrl 或 push_ctrl）已配置并运行
   - 接收端会自动接收 ESP-NOW 消息并控制舵狗执行动作
   - 当发送端检测到圆形手势（circle_ctrl）或推拉动作（push_ctrl）时，接收端会控制舵狗执行相应动作

## 支持的命令和动作映射

### 来自 circle_ctrl（圆形手势）：
- `esp_hi_turn_left`：左转（来自顺时针圆形手势）
- `esp_hi_turn_right`：右转（来自逆时针圆形手势）

### 来自 push_ctrl（推拉动作）：
- `esp_hi_turn_left`：左转（来自 +y 方向推）
- `esp_hi_turn_right`：右转（来自 -y 方向推）
- `esp_hi_forward`：前进（来自 +x 或 +z 方向推）
- `esp_hi_sway`：摇摆（来自 -x 或 -z 方向推）

## 舵狗控制说明

在 `components/servo_dog_ctrl` 组件里已写好包括站立、趴下、前进、后退、左转、右转、前趴、后仰、左右扭动等动作的实现函数，并通过 `servo_dog_ctrl_task` 实现对舵狗的命令控制。

在控制时，只需要通过消息队列给 `servo_dog_ctrl_task` 发送 `dog_action_msg_t` 类型的消息即可，消息结构如下：

```c
dog_action_msg_t msg = {
    .state = s_dog_state,
    .repeat_count = 2,
    .speed = 100,
    .hold_time_ms = 500,
    .angle_offset = 20
};
```

消息结构成员含义如下：

```c
typedef struct {
    servo_dog_state_t state;      // 动作类型，如趴下、前进、后退等
    uint16_t repeat_count;        // 动作重复次数
    uint16_t speed;               // 动作执行速度
    uint16_t hold_time_ms;        // 动作保持时间，在前趴、后仰动作中使用
    uint8_t angle_offset;         // 转到角度，在左右扭动动作中使用
} dog_action_msg_t;
```

具体使用请参考 `main/servo_dog.c` 里的 `button_single_click_cb` 函数用法。

## 与发送端的集成

本接收端设计用于配合以下发送端使用：
- **circle_ctrl**：接收圆形手势检测命令（顺时针/逆时针）
- **push_ctrl**：接收推拉动作检测命令（6 个方向：+x, -x, +y, -y, +z, -z）

两个发送端使用相同的 ESP-NOW 通信协议和命令格式，因此本接收端可以兼容两者。

## 注意事项

1. **通道匹配**：确保接收端和发送端使用相同的 Wi-Fi 通道（默认通道 1）
2. **硬件要求**：需要 ESP-HI 硬件平台和舵狗硬件
3. **动作执行**：舵狗动作执行需要一定时间，连续命令会被队列化处理
4. **调试模式**：如需调试和测试，可以使用 `devkit_receiver` 接收端查看日志

## 故障排除

1. **无消息接收**：检查 Wi-Fi 通道配置（必须与发送端匹配）
2. **舵狗无响应**：检查舵机连接和电源供应
3. **动作执行异常**：检查舵狗硬件状态和消息队列状态
4. **内存问题**：监控空闲堆大小，确保有足够内存处理消息

## 许可证

本示例是 ESP-SPOT 项目的一部分，遵循项目的许可条款。
