# LED Strip Control Demo - ESP-NOW 无线灯带控制演示

## 概述

本演示项目展示了如何使用 ESP-NOW 协议实现基于 BMI270 传感器的无线 LED 灯带控制。项目包含三个例程：

### 发送端（两个）
- **rotate_ctrl**: 旋转控制发送端 - 检测旋转角度并发送 RGB 颜色或亮度消息
- **tap_ctrl**: 点击控制发送端 - 检测三击动作并发送 RGB 颜色切换消息

### 接收端（一个）
- **led_strip_receiver**: LED 灯带接收端 - 接收 RGB 消息并控制 WS2812 灯带显示

## 功能特点

### 发送端功能
- **旋转控制** (rotate_ctrl): 使用 BMI270 Toy 传感器检测旋转角度，支持亮度模式和渐变色模式
- **点击控制** (tap_ctrl): 使用 BMI270 Circle 传感器检测三击动作，循环切换 5 种颜色
- **无线通信**: 通过 ESP-NOW 协议将 RGB 控制指令发送到接收端

### 接收端功能
- **LED 灯带接收端** (led_strip_receiver): 接收 ESP-NOW 消息并控制 WS2812 灯带显示相应颜色

## 硬件要求

### 发送端
- **rotate_ctrl**: 
  - ESP32 开发板（ESP-SPOT-C5、ESP-SPOT-S3、ESP-ASTOM-S3 等）
  - BMI270 Toy 传感器
  - I2C 连接线
  - 模式切换按钮（可选）
  - 状态 LED（可选）
- **tap_ctrl**:
  - ESP32 开发板（ESP-SPOT-C5、ESP-SPOT-S3、ESP-ASTOM-S3 等）
  - BMI270 Circle 传感器
  - I2C 连接线

### 接收端
- **led_strip_receiver**: 
  - ESP32-C6 开发板（或其他支持的 ESP32 开发板）
  - WS2812 可编程 LED 灯带
  - 5V 电源（用于 LED 灯带）

## 引脚连接

### 发送端引脚连接
发送端的引脚配置可通过 menuconfig 进行配置，或使用默认配置：
- **I2C SCL**: 默认 GPIO 1（S3）或 GPIO 26（C5）
- **I2C SDA**: 默认 GPIO 2（S3）或 GPIO 25（C5）
- **3.3V**: 传感器电源正极
- **GND**: 电源地

详细引脚配置请参考各发送端目录下的 README 文件。

### 接收端引脚连接
- **LED 灯带 GPIO**: GPIO 8（可在代码中配置）
- **电源控制**: GPIO 19（低电平有效）
- **5V**: LED 灯带电源正极
- **GND**: 电源地

详细引脚配置请参考接收端目录下的 README 文件。

## 编译和烧录

### 发送端
```bash
# rotate_ctrl 发送端
cd rotate_ctrl
idf.py set-target esp32c5  # 或 esp32s3
idf.py -p <PORT> flash monitor

# tap_ctrl 发送端
cd tap_ctrl
idf.py set-target esp32c5  # 或 esp32s3
idf.py -p <PORT> flash monitor
```

### 接收端
```bash
# led_strip_receiver 接收端
cd led_strip_receiver
idf.py set-target esp32c6  # 或根据硬件平台选择
idf.py -p <PORT> flash monitor
```

## 使用方法

### 基本使用流程
1. **启动接收端**: 先启动接收端例程（led_strip_receiver），等待 "ESP-NOW ready on channel 1" 消息
2. **启动发送端**: 启动发送端例程（rotate_ctrl 或 tap_ctrl）
3. **控制灯带**: 
   - **rotate_ctrl**: 旋转传感器控制灯带亮度或颜色
     - **亮度模式**: 旋转角度控制亮度（90°=0%，270°=100%，0°/180°=50%）
     - **渐变色模式**: 旋转角度控制颜色（HSV 色环，360° 连续循环）
   - **tap_ctrl**: 快速连续敲击传感器三次，循环切换颜色（粉色、橙色、绿色、青色、关闭）

### 接收端选择
- **led_strip_receiver**: 接收 RGB 颜色命令并控制 WS2812 灯带显示，兼容 rotate_ctrl 和 tap_ctrl 两个发送端

## 工作模式详解

### rotate_ctrl 发送端

#### 亮度模式 (Brightness Mode)
旋转角度映射到亮度百分比：
- **90°**: 亮度 0%
- **0° / 180°**: 亮度 50%
- **270°**: 亮度 100%
- **360° 循环**: 无缝循环，无边界跳跃

**特点**:
- 平滑过渡算法（0.75x 调整率）
- 自动处理循环边界
- 最小变化阈值（2%）避免频繁更新

#### 渐变色模式 (Gradient Mode)
旋转角度映射到 HSV 色环：
- **0°**: 红色 (H=0°)
- **120°**: 绿色 (H=120°)
- **240°**: 蓝色 (H=240°)
- **360°**: 回到红色，连续循环

**特点**:
- 全饱和度 (S=100%)
- 全亮度 (V=100%)
- 360° 连续色环，无角度限制
- 角度变化超过 2° 才更新颜色

#### 模式切换
- 通过按钮切换亮度和渐变色模式
- 状态 LED 提供视觉反馈（白色双闪）

### tap_ctrl 发送端

#### 三击检测
- **检测方式**: 传感器在短时间内被连续敲击三次
- **检测轴**: 支持 X、Y、Z 三轴检测
- **冷却期**: 检测到三击后等待 3 秒再进行下一次检测，防止误触发

#### RGB 颜色模式
每次三击循环切换以下 5 种颜色模式：
- **模式 0**: 粉色 (255, 20, 147)
- **模式 1**: 橙色 (255, 165, 0)
- **模式 2**: 绿色 (32, 255, 0)
- **模式 3**: 青色 (0, 255, 255)
- **模式 4**: 关闭 (0, 0, 0)

**切换顺序**: 粉色 → 橙色 → 绿色 → 青色 → 关闭 → 粉色（循环）

## 预期输出

### rotate_ctrl 发送端日志（亮度模式）
```
I (1234) MAIN: === BMI270 TOY Rotation LED Control Example ===
I (1234) MAIN: Mode switched to: Brightness
I (1234) MAIN: Set brightness to 50%
I (1234) MAIN: Sent RGB: 127,127,127
```

### rotate_ctrl 发送端日志（渐变色模式）
```
I (1234) MAIN: Mode switched to: Gradient
I (1234) MAIN: Set gradient color: H=120.0°, RGB=(0,255,0)
I (1234) MAIN: Sent RGB: 0,255,0
```

### tap_ctrl 发送端日志
```
I (1234) MAIN: === BMI270 Triple Tap Detection Example ===
I (2345) MAIN: Triple Tap Detected!
I (2345) MAIN: Switch color mode -> 1
I (2345) MAIN: Sent RGB: 255,165,0
```

### led_strip_receiver 接收端日志
```
I (1234) example: ESP-NOW ready on channel 1
I (1234) example: Waiting for RGB via ESP-NOW...
I (5678) example: Received RGB: 127,127,127
I (5678) example: Setting LED strip color...
```

## 配置选项

### 修改 GPIO 引脚
通过 menuconfig 配置发送端：
```
Component config -> BMI270 Sensor -> Board Selection
Component config -> BMI270 Sensor -> Custom Pin Configuration
```

接收端在代码中修改：
```c
#define RMT_LED_STRIP_GPIO_NUM 8  // 改为你的 GPIO 引脚
```

### 修改 LED 数量
在 `led_strip_receiver/main/led_strip_example_main.c` 中修改：
```c
#define EXAMPLE_LED_NUMBERS 25  // 改为你的灯带数量
```

### 修改 ESP-NOW 信道
发送端和接收端都需要修改为相同信道：
```c
#define EXAMPLE_ESPNOW_CHANNEL 1  // 改为你的信道
```

### 调整旋转检测灵敏度
在 `rotate_ctrl/main/main.c` 的 `adjust_rotation_parameter()` 函数中：
```c
// 桌面放置（敏感）
uint16_t static_threshold = 0x0014;

// 手持使用（稳定）
uint16_t static_threshold = 0x0080;
```

### 修改亮度平滑调整率
在 `rotate_ctrl/main/main.c` 中修改：
```c
int smooth_adjustment = (int)(brightness_diff * 0.75f);  // 改为你的调整率
```

详细配置选项请参考各例程目录下的 README 文件。

## 故障排除

### 常见问题

1. **灯带不亮**
   - 检查 GPIO 连接
   - 确认电源供应（5V）
   - 检查 LED 数量配置
   - 确认电源使能 GPIO19 已拉低

2. **无线通信失败**
   - 确认发送端和接收端使用相同信道
   - 检查 Wi-Fi 初始化
   - 确认 ESP-NOW 初始化成功
   - 查看发送端是否有 "ESP-NOW send failed" 错误

3. **旋转检测不灵敏或不准确**
   - 调整传感器位置
   - 检查 I2C 连接
   - 确认传感器固件版本（Toy 固件）
   - 调整 `static_threshold` 参数

4. **三击检测不工作**
   - 确保敲击动作有足够的速度和力度
   - 检查传感器固件版本（Circle 固件）
   - 验证冷却期是否正常工作

5. **模式切换不工作**
   - 检查按钮连接（S3 板 GPIO12）
   - 确认按钮为高电平有效
   - 检查状态 LED 是否显示双闪

6. **亮度变化不平滑**
   - 检查平滑调整率设置
   - 确认最小变化阈值设置
   - 查看串口日志确认更新频率

### 调试建议

- 使用串口监视器查看详细日志
- 检查 ESP-NOW 发送/接收状态
- 验证 RGB 消息格式正确性
- 监控传感器数据变化
- 观察状态 LED 指示是否正常
- 参考各例程目录下的 README 文件获取更多调试信息

## 技术参数

- **通信协议**: ESP-NOW
- **工作信道**: 1 (可配置)
- **LED 类型**: WS2812
- **传感器**: BMI270 Toy / BMI270 Circle
- **通信距离**: 约 100-200 米（视环境而定）
- **采样频率**: 200Hz (rotate_ctrl) / 50Hz (tap_ctrl)
- **角度范围**: ±360°（连续，rotate_ctrl）
- **亮度范围**: 0-100% (rotate_ctrl)
- **颜色范围**: HSV 360° 色环 (rotate_ctrl) / 5 种预设颜色 (tap_ctrl)
- **通信接口**: I2C (100kHz)

## 更多信息

各例程的详细说明、配置选项和使用方法请参考：
- **rotate_ctrl**: 参考 `rotate_ctrl/README_cn.md`
- **tap_ctrl**: 参考 `tap_ctrl/README_cn.md`
- **led_strip_receiver**: 参考 `led_strip_receiver/README_cn.md`

## 许可证

本项目基于 Apache 2.0 许可证开源。
