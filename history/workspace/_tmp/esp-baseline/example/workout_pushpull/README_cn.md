# 健身推拉动作计数示例

## 概述

本示例演示了如何使用 BMI270 Toy 传感器检测推拉动作，用于健身运动计数。它监测 X 和 Y 轴的运动，计数推拉动作对，并跟踪运动周期。非常适合跟踪俯卧撑、引体向上等推拉类运动。

## 功能特点

- **推拉检测**：使用 BMI270 Toy 传感器检测 X 和 Y 轴的推拉动作
- **动作计数**：自动计数推拉动作对和单个动作
- **周期跟踪**：跟踪运动周期（每 10 个推拉动作为一个周期）
- **实时监测**：实时检测和计数运动动作
- **多轴支持**：同时监测 X 和 Y 轴
- **中断检测**：使用传感器中断进行高效的运动检测
- **板型支持**：通过 Kconfig 为不同开发板配置 GPIO 引脚
- **软件 I2C**：支持软件 I2C 实现，提供灵活的引脚配置

## 硬件要求

- ESP32 开发板（支持以下型号）：
  - ESP32-S3 (ESP SPOT S3)
  - ESP32-C5 (ESP SPOT C5)
- BMI270 传感器模块（需使用 Toy 固件）
- 按键和 LED 指示灯（可选）
- 电池电源（可选，用于便携使用）

## 开发板配置

本示例通过 Kconfig 配置支持多种开发板：

- **ESP SPOT C5**：ESP32-C5 目标的默认配置
- **ESP SPOT S3**：ESP32-S3 目标的默认配置
- **自定义板型**：通过 Kconfig 手动配置 GPIO 引脚

要配置开发板，运行 `idf.py menuconfig` 并导航到 "Example Configuration" → "Select Development Board"。

## 引脚配置

### ESP SPOT S3 引脚定义
```c
#define POWER_CTRL_GPIO  GPIO_NUM_4
#define BOOT_PIN         GPIO_NUM_0   // BOOT按钮（上拉，按下为低电平）
#define KEY_PIN          GPIO_NUM_12  // 用户按键（下拉，按下为高电平）
#define LED_PIN          GPIO_NUM_11  // LED指示灯
#define IMU_INT_PIN      5            // IMU中断引脚
#define I2C_MASTER_SCL_IO 1           // I2C SCL引脚（软件I2C）
#define I2C_MASTER_SDA_IO 2           // I2C SDA引脚（软件I2C）
```

### ESP SPOT C5 引脚定义
```c
#define POWER_CTRL_GPIO  GPIO_NUM_2
#define BOOT_PIN         GPIO_NUM_28  // BOOT按钮（上拉，按下为低电平）
#define KEY_PIN          GPIO_NUM_5   // 用户按键（下拉，按下为高电平）
#define LED_PIN          GPIO_NUM_27  // LED指示灯
#define IMU_INT_PIN      3            // IMU中断引脚
#define I2C_MASTER_SCL_IO 26          // I2C SCL引脚（软件I2C）
#define I2C_MASTER_SDA_IO 25          // I2C SDA引脚（软件I2C）
```

## 工作原理

### 推拉检测机制

1. **传感器配置**：配置 BMI270 Toy 传感器检测 X 和 Y 轴的推拉动作
2. **中断检测**：传感器检测到推拉动作时触发中断
3. **方向跟踪**：跟踪每个轴的推拉方向（+X、-X、+Y、-Y）
4. **配对匹配**：匹配相反方向形成推拉动作对
5. **计数**：计数推拉动作对和单个动作
6. **周期计算**：计算运动周期（10 个推拉动作 = 1 个周期）

### 检测算法

- **X 轴跟踪**：监测 +X 和 -X 推拉方向
- **Y 轴跟踪**：监测 +Y 和 -Y 推拉方向
- **配对形成**：当顺序检测到相反方向时，形成推拉动作对
- **单个动作**：如果检测到相同方向两次，则计为单个动作

### 传感器配置

```c
// 加速度计配置
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_200HZ;        // 200Hz 采样率
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_16G;      // ±16G 量程

// 陀螺仪配置
config[BMI2_GYRO].cfg.gyr.odr = BMI2_GYR_ODR_200HZ;         // 200Hz 采样率
config[BMI2_GYRO].cfg.gyr.range = BMI2_GYR_RANGE_2000;      // ±2000dps 量程

// 中断配置
uint8_t data = BMI270_TOY_INT_PUSH_MASK;  // 使能推拉检测中断
```

## 使用方法

### 1. 编译和烧录

```bash
cd examples/workout_pushpull
idf.py set-target esp32s3  # 根据你的开发板选择目标
idf.py build
idf.py flash monitor
```

### 2. 开始运动检测

1. **系统启动**：设备初始化 BMI270 传感器并开始监测
2. **固定传感器**：将设备固定在身体或运动器材上用于运动跟踪
3. **进行运动**：进行推拉类运动（俯卧撑、引体向上等）
4. **查看计数**：通过串口输出查看推拉计数和周期数

## 输出示例

### 正常启动
```
I (283) PUSHPULL_DETECTION: System starting...
I (293) PUSHPULL_DETECTION: BMI270 sensor initialized
I (303) PUSHPULL_DETECTION: Push-pull detection enabled
I (313) PUSHPULL_DETECTION: Ready for workout detection...
```

### 推拉检测
```
I (1234) PUSHPULL_DETECTION: PushPull #1 axis x: +X -> -X
I (2345) PUSHPULL_DETECTION: PushPull #2 axis y: +Y -> -Y
I (3456) PUSHPULL_DETECTION: PushPull #3 axis x: +X -> -X
I (4567) PUSHPULL_DETECTION: PushPull #4 axis y: +Y -> -Y
I (5678) PUSHPULL_DETECTION: PushPull #5 axis x: +X -> -X
I (6789) PUSHPULL_DETECTION: PushPull #6 axis y: +Y -> -Y
I (7890) PUSHPULL_DETECTION: PushPull #7 axis x: +X -> -X
I (8901) PUSHPULL_DETECTION: PushPull #8 axis y: +Y -> -Y
I (9012) PUSHPULL_DETECTION: PushPull #9 axis x: +X -> -X
I (10123) PUSHPULL_DETECTION: PushPull #10 axis y: +Y -> -Y
I (10123) PUSHPULL_DETECTION: Completed 1 push-pull cycles (10 events each)
```

### 单个动作检测
```
I (1234) PUSHPULL_DETECTION: PushPull #11 axis x: +X (single)
I (2345) PUSHPULL_DETECTION: PushPull #12 axis y: +Y (single)
```

## 配置选项

### 调整每个周期的推拉动作数

在 `main/main.c` 中修改：
```c
#define PUSH_PULLS_PER_CYCLE 10  // 改为你期望的周期大小
```

### 修改 GPIO 引脚

对于自定义板型，通过 `idf.py menuconfig` 配置 GPIO 引脚：
```
Example Configuration → Select Development Board
```

### 调整传感器灵敏度

在 `main/main.c` 中修改传感器配置：
```c
// 提高灵敏度（检测更小的运动）
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_8G;   // ±8G 量程

// 降低灵敏度（检测更大的运动）
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_16G;   // ±16G 量程
```

### 更改采样率

```c
// 更高采样率（更灵敏）
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_400HZ;    // 400Hz

// 更低采样率（更低功耗）
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_100HZ;    // 100Hz
```

## 应用场景

- **俯卧撑计数**：在运动过程中计数俯卧撑次数
- **引体向上跟踪**：跟踪引体向上运动
- **健身器材**：集成到健身器材中实现自动计数
- **可穿戴健身追踪器**：用于运动跟踪的可穿戴设备
- **智能健身器材**：具有自动次数计数功能的智能健身器材
- **康复训练**：跟踪包含推拉动作的康复训练

## 技术参数

- **检测轴**：X 和 Y 轴
- **采样率**：200Hz（加速度计和陀螺仪）
- **加速度计量程**：±16G
- **陀螺仪量程**：±2000dps
- **周期大小**：每周期 10 个推拉动作（可配置）
- **响应时间**：< 50ms
- **通信接口**：I2C (100kHz)

## 注意事项

- 确保 BMI270 传感器正确连接到 ESP32 的 I2C 引脚
- 中断引脚需要正确连接到 BMI270 的 INT1 引脚
- BMI270 必须配置为 Toy 固件才能进行推拉检测
- 设备应牢固固定在身体或器材上以确保准确检测
- X 和 Y 轴独立监测
- 只有相反方向的配对才计为推拉动作对
- 单个动作（相同方向两次）也会单独计数
- 对于自定义板型，通过 `idf.py menuconfig` 配置 GPIO 引脚

## 故障排除

1. **无检测**：
   - 检查传感器连接和 I2C 通信
   - 验证中断引脚连接
   - 检查传感器固件版本（必须是 Toy 固件）

2. **计数不准确**：
   - 调整传感器灵敏度和量程
   - 确保设备牢固固定
   - 检查运动幅度和速度

3. **缺少配对**：
   - 确保完成完整的推拉动作
   - 检查是否顺序检测到相反方向
   - 验证传感器方向和安装

4. **误检测**：
   - 调整传感器灵敏度
   - 通过增加阈值过滤小幅度运动
   - 检查是否有振动或干扰

## 许可证

本示例是 ESP-SPOT 项目的一部分，遵循项目的许可条款。
