# ESP-Spot 示例

此目录包含一系列 ESP-Spot 示例项目。这些示例旨在演示模块的部分功能。

## 目录结构

```
example/
├── adf/                              # 基于 ESP-ADF 的音频例程
│   ├── components/                   # 内置 ESP-Spot 在 ADF 中的硬件初始化组件，替换 ADF 中对应的原组件
│   ├── coze_websocket/               # 通过扣子 WebSocket 服务进行大模型语音交互
│   ├── llm_touch_toy/                # 将 AI 大模型与 ESP32-S3 触摸传感器结合，打造可以进行动作交互的 AI 玩具
│   ├── touch_play_mp3/               # 通过触摸播放 MP3 音频和点亮灯环的基础例程
│   └── volc_rtc_spot/                # 通过火山引擎 RTC 服务进行大模型语音交互
├── any_wake_deepsleep/               # 深度睡眠唤醒示例
├── bmi270_basic_examples/            # BMI270 传感器基础示例集合
│   ├── any_motion/                   # 任意运动检测
│   ├── circle_gesture/               # 圆形手势识别
│   ├── multi_tap/                    # 多点触控检测
│   ├── push_in_air/                  # 空中推拉检测
│   ├── push_on_table/                # 桌面推拉检测
│   ├── rolling/                      # 滚动检测
│   ├── rotation/                     # 旋转检测
│   ├── shake/                        # 摇晃检测
│   └── toy_motion/                   # 玩具运动检测
├── espnow_ctrl_demo/                 # ESP-NOW 控制演示
│   ├── gesture_ctrl_esphi/           # 手势控制舵机狗
│   │   ├── circle_ctrl/              # 圆形手势控制发送端
│   │   ├── push_ctrl/                # 推拉控制发送端
│   │   ├── devkit_receiver/          # 开发板接收端（用于调试）
│   │   └── esphi_receiver/           # ESP-HI 接收端，用于舵机狗控制
│   └── gesture_ctrl_led_strip/       # 手势控制 LED 灯带
│       ├── rotate_ctrl/              # 旋转控制发送端（亮度/渐变模式）
│       ├── tap_ctrl/                 # 三击控制发送端
│       └── led_strip_receiver/       # LED 灯带接收端
├── imu_led/                          # 加速度传感器基础例程
├── simple_touch/                     # 简单触摸示例
├── workout_pushpull/                 # 健身推拉动作检测和计数
└── xiaozhi_wakeword_up/              # 基于小智 AI 的项目，带 ESP-Spot 增强功能
```

## 示例概述

### 基础示例

- **any_wake_deepsleep**: 演示使用 BMI270 任意运动检测实现深度睡眠唤醒
- **bmi270_basic_examples**: BMI270 传感器基础使用示例集合
  - any_motion: 任意运动检测
  - circle_gesture: 圆形手势识别
  - multi_tap: 多点触控检测
  - push_in_air: 空中推拉检测
  - push_on_table: 桌面推拉检测
  - rolling: 滚动检测
  - rotation: 旋转检测
  - shake: 摇晃检测
  - toy_motion: 玩具运动检测
- **imu_led**: 加速度传感器基础例程
- **simple_touch**: 简单触摸示例

### ESP-ADF 音频例程

- **adf/components**: 内置 ESP-Spot 在 ADF 中的硬件初始化组件，替换 ADF 中对应的原组件
- **llm_touch_toy**: 将 AI 大模型与 ESP32-S3 触摸传感器结合，打造可以进行动作交互的 AI 玩具
- **touch_play_mp3**: 通过触摸播放 MP3 音频和点亮灯环的基础例程
- **coze_websocket**: 通过扣子 WebSocket 服务进行大模型语音交互
- **volc_rtc_spot**: 通过火山引擎 RTC 服务进行大模型语音交互

### ESP-NOW 控制演示

#### 手势控制舵机狗 (gesture_ctrl_esphi)

- **circle_ctrl**: 圆形手势控制发送端
- **push_ctrl**: 推拉控制发送端
- **devkit_receiver**: 开发板接收端（用于调试）
- **esphi_receiver**: ESP-HI 接收端，用于舵机狗控制

#### 手势控制 LED 灯带 (gesture_ctrl_led_strip)

- **rotate_ctrl**: 旋转控制发送端（亮度/渐变模式）
- **tap_ctrl**: 三击控制发送端
- **led_strip_receiver**: LED 灯带接收端

### 健身检测

- **workout_pushpull**: 推拉动作检测和计数，用于健身训练

### AI 聊天机器人集成

- **xiaozhi_wakeword_up**: 基于小智 AI 聊天机器人的修改版本，带 ESP-Spot 增强功能
  - ESP32-C5 5G 支持
  - 基于文本的唤醒词上传，用于云端交互
  - IMU 运动检测集成，用于健身交互
  - 基于 [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)

