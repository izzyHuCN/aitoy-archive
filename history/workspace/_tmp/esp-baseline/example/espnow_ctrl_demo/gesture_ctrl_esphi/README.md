# Gesture Control Demo - ESP-NOW 手势控制演示

## 概述

本演示项目展示了如何使用 ESP-NOW 协议实现基于 BMI270 传感器的手势控制。项目包含四个例程：

### 发送端（两个）
- **circle_ctrl**: 圆形手势控制发送端 - 检测圆形手势并发送控制指令
- **push_ctrl**: 推拉控制发送端 - 检测推拉动作并发送控制指令

### 接收端（两个）
- **devkit_receiver**: 开发板接收端 - 接收 ESP-NOW 消息并打印日志（适用于 ESP-SPOT-C5）
- **esphi_receiver**: ESP-HI 接收端 - 接收控制指令并控制舵狗动作

## 功能特点

### 发送端功能
- **圆形手势识别** (circle_ctrl): 使用 BMI270 Circle 传感器检测顺时针/逆时针圆形手势
- **推拉动作检测** (push_ctrl): 使用 BMI270 Toy 传感器检测六个方向的推拉动作
- **无线通信**: 通过 ESP-NOW 协议将控制指令发送到接收端

### 接收端功能
- **开发板接收端** (devkit_receiver): 接收 ESP-NOW 消息并打印日志，用于调试和测试
- **ESP-HI 接收端** (esphi_receiver): 接收控制指令并控制舵狗执行相应动作（站立、趴下、前进、后退、左转、右转等）

## 硬件要求

### 发送端
- **circle_ctrl**: 
  - ESP32 开发板（ESP-SPOT-C5、ESP-SPOT-S3、ESP-ASTOM-S3 等）
  - BMI270 Circle 传感器
  - I2C 连接线
- **push_ctrl**:
  - ESP32 开发板（ESP-SPOT-C5、ESP-SPOT-S3、ESP-ASTOM-S3 等）
  - BMI270 Toy 传感器
  - I2C 连接线

### 接收端
- **devkit_receiver**: 
  - ESP-SPOT-C5 开发板（或其他 ESP32 开发板）
- **esphi_receiver**:
  - ESP-HI 硬件平台
  - 舵狗硬件（舵机等）

## 引脚连接

### 发送端引脚连接
发送端的引脚配置可通过 menuconfig 进行配置，或使用默认配置：
- **I2C SCL**: 默认 GPIO 1（S3）或 GPIO 26（C5）
- **I2C SDA**: 默认 GPIO 2（S3）或 GPIO 25（C5）
- **3.3V**: 传感器电源正极
- **GND**: 电源地

详细引脚配置请参考各发送端目录下的 README 文件。

### 接收端引脚连接
接收端的引脚配置根据具体硬件平台而定，请参考各接收端目录下的 README 文件。

## 编译和烧录

### 发送端
```bash
# circle_ctrl 发送端
cd circle_ctrl
idf.py set-target esp32c5  # 或 esp32s3
idf.py -p <PORT> flash monitor

# push_ctrl 发送端
cd push_ctrl
idf.py set-target esp32c5  # 或 esp32s3
idf.py -p <PORT> flash monitor
```

### 接收端
```bash
# devkit_receiver 接收端
cd devkit_receiver
idf.py set-target esp32c5
idf.py -p <PORT> flash monitor

# esphi_receiver 接收端
cd esphi_receiver
idf.py set-target <TARGET>  # 根据硬件平台选择
idf.py -p <PORT> flash monitor
```

## 使用方法

### 基本使用流程
1. **启动接收端**: 先启动接收端例程（devkit_receiver 或 esphi_receiver），等待 ESP-NOW 初始化完成
2. **启动发送端**: 启动发送端例程（circle_ctrl 或 push_ctrl）
3. **手势控制**: 
   - **circle_ctrl**: 在传感器上方进行圆形手势（顺时针/逆时针），观察接收端响应
   - **push_ctrl**: 对传感器进行推拉动作（六个方向），观察接收端响应

### 接收端选择
- **devkit_receiver**: 用于调试和测试，接收消息并打印日志
- **esphi_receiver**: 用于实际控制，接收指令并控制舵狗执行动作

## 工作模式详解

### circle_ctrl 发送端
- **顺时针圆形手势**: 发送 `esp_hi_turn_left` 指令
- **逆时针圆形手势**: 发送 `esp_hi_turn_right` 指令
- 支持 X、Y、Z 三轴检测
- 可调节敏感度级别（1-5级）

### push_ctrl 发送端
- **+y 方向推**: 发送 `esp_hi_turn_left` 指令
- **-y 方向推**: 发送 `esp_hi_turn_right` 指令
- **+x 方向推**: 发送 `esp_hi_forward` 指令
- **-x 方向推**: 发送 `esp_hi_sway` 指令
- **+z 方向推**: 发送 `esp_hi_forward` 指令
- **-z 方向推**: 发送 `esp_hi_sway` 指令

## 预期输出

### circle_ctrl 发送端日志
```
I (1234) BMI270: Circle gesture detected!
I (1234) BMI270: Axis: X, Sensitivity: 2
I (1234) BMI270: Gesture confidence: 85%
I (1234) MAIN: Sending ESP-NOW command: esp_hi_turn_left
```

### push_ctrl 发送端日志
```
I (1234) MAIN: Push generated!
I (1234) MAIN: Push direction: +y
I (1234) MAIN: Sending ESP-NOW command: esp_hi_turn_left, counter: 0
```

### devkit_receiver 接收端日志
```
I (1234) ESP_NOW_RECEIVER: ESP-NOW ready on channel 1
I (1234) ESP_NOW_RECEIVER: Received ESP-NOW Message: esp_hi_turn_left
I (1234) ESP_NOW_RECEIVER: >>> Command: TURN LEFT
```

### esphi_receiver 接收端
接收指令后控制舵狗执行相应动作，详细日志请参考该目录下的 README 文件。

## 配置选项

### 修改 GPIO 引脚
通过 menuconfig 配置：
```
Component config -> BMI270 Sensor -> Board Selection
Component config -> BMI270 Sensor -> Custom Pin Configuration
```

### 修改 ESP-NOW 信道
发送端和接收端都需要修改为相同信道：
```c
#define EXAMPLE_ESPNOW_CHANNEL 1  // 改为你的信道
```

### 调整检测灵敏度
- **circle_ctrl**: 在代码中修改 `SENSITIVITY_LEVEL`（1-5级）
- **push_ctrl**: 调整加速度计和陀螺仪的采样率和量程

详细配置选项请参考各例程目录下的 README 文件。

## 故障排除

### 常见问题

1. **无线通信失败**
   - 确认发送端和接收端使用相同信道
   - 检查 Wi-Fi 初始化
   - 确认 ESP-NOW 初始化成功
   - 查看发送端是否有 "ESP-NOW send failed" 错误

2. **手势检测不灵敏或不准确**
   - 调整传感器位置
   - 检查 I2C 连接
   - 确认传感器固件版本（Circle 或 Toy）
   - 调整敏感度参数

3. **接收端无响应**
   - 检查接收端是否正常运行
   - 确认消息格式是否正确
   - 查看接收端日志确认是否收到消息

### 调试建议

- 使用串口监视器查看详细日志
- 检查 ESP-NOW 发送/接收状态
- 验证消息格式正确性
- 监控传感器数据变化
- 参考各例程目录下的 README 文件获取更多调试信息

## 技术参数

- **通信协议**: ESP-NOW
- **工作信道**: 1 (可配置)
- **传感器**: BMI270 Circle / BMI270 Toy
- **通信距离**: 约 100-200 米（视环境而定）
- **采样频率**: 400Hz (加速度计/陀螺仪)
- **通信接口**: I2C (100-400kHz)

## 更多信息

各例程的详细说明、配置选项和使用方法请参考：
- **circle_ctrl**: 参考 `circle_ctrl/README_cn.md`
- **push_ctrl**: 参考 `push_ctrl/README_cn.md`
- **devkit_receiver**: 参考 `devkit_receiver/README_cn.md`
- **esphi_receiver**: 参考 `esphi_receiver/README_CN.md`

## 许可证

本项目基于 Apache 2.0 许可证开源。
