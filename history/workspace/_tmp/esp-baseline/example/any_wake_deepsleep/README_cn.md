# BMI270 Any-Motion 唤醒示例

## 概述

这个示例演示了如何使用BMI270传感器的any-motion功能来实现低功耗唤醒。当设备处于深度睡眠模式时，BMI270会持续监测运动，一旦检测到任何运动就会通过GPIO中断唤醒ESP32。该例程展示了如何结合ESP32的深度睡眠功能和BMI270的运动检测来实现超低功耗的唤醒机制。

## 功能特性

- **深度睡眠**：ESP32进入超低功耗的深度睡眠模式
- **Any-Motion唤醒**：BMI270检测运动并通过中断唤醒设备
- **多唤醒源**：支持按键（KEY_PIN）和IMU中断（IMU_INT_PIN）唤醒
- **GPIO保持**：使用 `gpio_hold_en()` 在深度睡眠期间保持GPIO配置
- **LED指示**：通过LED显示系统状态
- **自动休眠**：10秒无活动后自动进入深度睡眠
- **板型支持**：通过Kconfig为不同开发板配置GPIO引脚
- **软件I2C**：支持软件I2C实现，提供灵活的引脚配置

## 硬件要求

- ESP32开发板（支持以下型号）：
  - ESP32-S3 (ESP SPOT S3)
  - ESP32-C5 (ESP SPOT C5)
- BMI270传感器模块（需使用 Toy 固件）
- 按键和LED指示灯
- 电池电源（可选）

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
#define IMU_INT_PIN      5           // IMU中断引脚
#define I2C_MASTER_SCL_IO 1          // I2C SCL引脚（软件I2C）
#define I2C_MASTER_SDA_IO 2          // I2C SDA引脚（软件I2C）
```

### ESP SPOT C5 引脚定义
```c
#define POWER_CTRL_GPIO  GPIO_NUM_2
#define BOOT_PIN         GPIO_NUM_28 // BOOT按钮（上拉，按下为低电平）
#define KEY_PIN          GPIO_NUM_5  // 用户按键（下拉，按下为高电平）
#define LED_PIN          GPIO_NUM_27  // LED指示灯
#define IMU_INT_PIN      3           // IMU中断引脚
#define I2C_MASTER_SCL_IO 26         // I2C SCL引脚（软件I2C）
#define I2C_MASTER_SDA_IO 25         // I2C SDA引脚（软件I2C）
```

### 唤醒引脚配置
- **KEY_PIN**：用户按键，启用下拉，高电平时触发唤醒
- **IMU_INT_PIN**：BMI270中断引脚，启用下拉，高电平时触发唤醒
- 两个引脚都使用 `gpio_hold_en()` 配置，以在深度睡眠期间保持配置

## 工作原理

### 深度睡眠机制

1. **睡眠准备**：配置GPIO、启用唤醒源
2. **进入睡眠**：ESP32进入深度睡眠模式
3. **唤醒检测**：BMI270持续监测运动
4. **中断唤醒**：检测到运动时通过GPIO中断唤醒

### Any-Motion配置

```c
// Any-Motion检测参数
config.cfg.any_motion.duration = 4;      // 持续时间：80ms
config.cfg.any_motion.threshold = 0x68;  // 阈值：约50mg

// 中断引脚配置
pin_config.pin_cfg[0].lvl = BMI2_INT_ACTIVE_HIGH;  // 高电平有效
pin_config.pin_cfg[0].od = BMI2_INT_PUSH_PULL;     // 推挽输出
pin_config.int_latch = BMI2_INT_NON_LATCH;         // 非锁存模式
```

### 唤醒源配置

```c
// 配置EXT1唤醒源（按键和IMU中断）
esp_sleep_enable_ext1_wakeup((1ULL << KEY_PIN) | (1ULL << IMU_INT_PIN), ESP_EXT1_WAKEUP_ANY_HIGH);

// 配置EXT0唤醒源（BOOT按键）仅供S3
esp_sleep_enable_ext0_wakeup(BOOT_PIN, 0);
```

## 使用方法

### 1. 编译和烧录

```bash
cd examples/power_management/anymotion_wakeup
idf.py set-target esp32s3  # 根据你的开发板选择目标
idf.py build
idf.py flash monitor
```

### 2. 测试唤醒功能

1. **系统启动**：设备启动后显示配置信息
2. **自动休眠**：10秒无活动后自动进入深度睡眠
3. **运动唤醒**：移动设备触发any-motion唤醒
4. **按键唤醒**：按下用户按键唤醒设备
5. **BOOT唤醒**：按下BOOT按键唤醒设备

## 输出示例

### 正常启动
```
I (283) main_task: Calling app_main()
I (283) DEEPSLEEP_WAKEUP: System starting...
I (283) DEEPSLEEP_WAKEUP: Normal startup (not from deep sleep)
I (293) DEEPSLEEP_WAKEUP: Configuring GPIOs for deep sleep wakeup...
I (293) DEEPSLEEP_WAKEUP: GPIOs configured. KEY_PIN=5, IMU_INT_PIN=3
I (303) DEEPSLEEP_WAKEUP: Any-motion feature enabled, result: 0
I (313) DEEPSLEEP_WAKEUP: No activity, going to sleep
I (313) DEEPSLEEP_WAKEUP: Setting up wakeup sources...
I (313) DEEPSLEEP_WAKEUP: Wakeup pins configured: KEY_PIN=5, IMU_INT_PIN=3
I (313) DEEPSLEEP_WAKEUP: Entering deep sleep...
```

### IMU 运动检测唤醒
```
I (283) main_task: Calling app_main()
I (283) DEEPSLEEP_WAKEUP: System starting...
I (283) DEEPSLEEP_WAKEUP: Wakeup from EXT1, pin mask: 0x8
I (283) DEEPSLEEP_WAKEUP: Wakeup from IMU_INT_PIN (3)
I (293) DEEPSLEEP_WAKEUP: Configuring GPIOs for deep sleep wakeup...
I (293) gpio: GPIO[3]| InputEn: 1| OutputEn: 0| OpenDrain: 0| Pullup: 0| Pulldown: 1| Intr:0 
I (303) DEEPSLEEP_WAKEUP: GPIOs configured. KEY_PIN=5, IMU_INT_PIN=3
I (313) DEEPSLEEP_WAKEUP: Any-motion feature enabled, result: 0
I (323) DEEPSLEEP_WAKEUP: IMU motion detected
I (823) DEEPSLEEP_WAKEUP: No activity, going to sleep
I (823) DEEPSLEEP_WAKEUP: Setting up wakeup sources...
I (823) DEEPSLEEP_WAKEUP: Wakeup pins configured: KEY_PIN=5, IMU_INT_PIN=3
I (823) DEEPSLEEP_WAKEUP: Entering deep sleep...
```

### 按键唤醒
```
I (283) main_task: Calling app_main()
I (283) DEEPSLEEP_WAKEUP: System starting...
I (283) DEEPSLEEP_WAKEUP: Wakeup from EXT1, pin mask: 0x20
I (283) DEEPSLEEP_WAKEUP: Wakeup from KEY_PIN (5)
I (293) DEEPSLEEP_WAKEUP: Configuring GPIOs for deep sleep wakeup...
I (303) DEEPSLEEP_WAKEUP: GPIOs configured. KEY_PIN=5, IMU_INT_PIN=3
I (313) DEEPSLEEP_WAKEUP: Any-motion feature enabled, result: 0
I (323) DEEPSLEEP_WAKEUP: KEY pressed
I (423) DEEPSLEEP_WAKEUP: No activity, going to sleep
I (423) DEEPSLEEP_WAKEUP: Setting up wakeup sources...
I (423) DEEPSLEEP_WAKEUP: Wakeup pins configured: KEY_PIN=5, IMU_INT_PIN=3
I (423) DEEPSLEEP_WAKEUP: Entering deep sleep...
```

## 功耗特性

### 深度睡眠功耗
- **ESP32深度睡眠**：约10μA
- **BMI270工作模式**：约1.5mA
- **总功耗**：约1.51mA（运动检测时）

### 唤醒时间
- **ESP32唤醒时间**：约1-2ms
- **BMI270响应时间**：约50-100ms
- **总唤醒延迟**：约100-200ms

## 参数调整

### 提高唤醒敏感度
```c
config.cfg.any_motion.threshold = 0x40;  // 降低阈值到约32mg
config.cfg.any_motion.duration = 2;      // 减少持续时间到40ms
```

### 降低唤醒敏感度
```c
config.cfg.any_motion.threshold = 0x80;  // 提高阈值到约64mg
config.cfg.any_motion.duration = 8;      // 增加持续时间到160ms
```

### 调整休眠超时
```c
const TickType_t sleep_timeout = pdMS_TO_TICKS(5000);  // 5秒后休眠
const TickType_t sleep_timeout = pdMS_TO_TICKS(30000); // 30秒后休眠
```

## GPIO保持机制

本示例使用GPIO保持功能在深度睡眠期间保持引脚配置：

```c
// 进入深度睡眠前保持唤醒GPIO
gpio_hold_en(KEY_PIN);
gpio_hold_en(IMU_INT_PIN);
gpio_hold_en(POWER_CTRL_GPIO);

// 唤醒后释放GPIO保持
gpio_hold_dis(KEY_PIN);
gpio_hold_dis(IMU_INT_PIN);
gpio_hold_dis(POWER_CTRL_GPIO);
```

这确保了：
- GPIO上拉/下拉配置在深度睡眠期间保持
- 唤醒源在深度睡眠期间保持功能
- GPIO状态在睡眠周期之间保持

## 注意事项

- 确保BMI270传感器正确连接到ESP32的I2C引脚
- 中断引脚需要正确连接到BMI270的INT1引脚
- BMI270必须配置为Toy固件才能进行any-motion检测
- 深度睡眠期间大部分外设会被关闭
- 唤醒后必须在重新配置引脚前释放GPIO保持
- 唤醒后需要重新初始化部分外设
- 根据实际应用调整运动检测参数
- 对于自定义板型，通过 `idf.py menuconfig` 配置GPIO引脚

## 故障排除

1. **无法唤醒**：检查中断引脚连接和配置
2. **误唤醒**：调整any-motion阈值和持续时间
3. **功耗过高**：检查是否有外设未正确关闭
4. **唤醒延迟**：优化中断响应时间

## 应用场景

- **智能手表**：运动检测唤醒显示
- **IoT设备**：低功耗运动监测
- **安全监控**：设备移动检测
- **可穿戴设备**：手势唤醒功能
- **工业传感器**：运动触发数据采集
