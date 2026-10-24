# BMI270 Any-Motion Wakeup Example

## Overview

This example demonstrates how to use the BMI270 sensor's any-motion functionality to implement low-power wakeup. When the device is in deep sleep mode, the BMI270 continuously monitors motion, and once any motion is detected, it wakes up the ESP32 through a GPIO interrupt. This example shows how to combine ESP32's deep sleep functionality with BMI270's motion detection to achieve ultra-low-power wakeup mechanisms.

## Features

- **Deep Sleep**: ESP32 enters ultra-low-power deep sleep mode
- **Any-Motion Wakeup**: BMI270 detects motion and wakes up device through interrupt
- **Multiple Wakeup Sources**: Supports button (KEY_PIN) and IMU interrupt (IMU_INT_PIN) wakeup
- **GPIO Hold**: Maintains GPIO configuration during deep sleep using `gpio_hold_en()`
- **LED Indication**: System status display through LED
- **Auto Sleep**: Automatically enters deep sleep after 10 seconds of inactivity
- **Board Support**: Configurable GPIO pins through Kconfig for different development boards
- **Software I2C**: Supports software I2C implementation for flexible pin configuration

## Hardware Requirements

- ESP32 development board (supports the following models):
  - ESP32-S3 (ESP SPOT S3)
  - ESP32-C5 (ESP SPOT C5)
- BMI270 sensor module with Toy firmware
- Buttons and LED indicators
- Battery power supply (optional)

## Board Configuration

This example supports multiple development boards through Kconfig configuration:

- **ESP SPOT C5**: Default for ESP32-C5 target
- **ESP SPOT S3**: Default for ESP32-S3 target
- **Custom Board**: Configure GPIO pins manually through Kconfig

To configure the board, run `idf.py menuconfig` and navigate to "Example Configuration" → "Select Development Board".

## Pin Configuration

### ESP SPOT S3 Pin Definitions
```c
#define POWER_CTRL_GPIO  GPIO_NUM_4
#define BOOT_PIN         GPIO_NUM_0   // BOOT button (pull-up, low when pressed)
#define KEY_PIN          GPIO_NUM_12   // User button (pull-down, high when pressed)
#define LED_PIN          GPIO_NUM_11   // LED indicator
#define IMU_INT_PIN      5            // IMU interrupt pin
#define I2C_MASTER_SCL_IO 1           // I2C SCL pin (software I2C)
#define I2C_MASTER_SDA_IO 2           // I2C SDA pin (software I2C)
```

### ESP SPOT C5 Pin Definitions
```c
#define POWER_CTRL_GPIO  GPIO_NUM_2
#define BOOT_PIN         GPIO_NUM_28  // BOOT button (pull-up, low when pressed)
#define KEY_PIN          GPIO_NUM_5    // User button (pull-down, high when pressed)
#define LED_PIN          GPIO_NUM_27   // LED indicator
#define IMU_INT_PIN      3            // IMU interrupt pin
#define I2C_MASTER_SCL_IO 26          // I2C SCL pin (software I2C)
#define I2C_MASTER_SDA_IO 25          // I2C SDA pin (software I2C)
```

### Wakeup Pin Configuration
- **KEY_PIN**: User button, pull-down enabled, triggers wakeup on HIGH level
- **IMU_INT_PIN**: BMI270 interrupt pin, pull-down enabled, triggers wakeup on HIGH level
- Both pins are configured with `gpio_hold_en()` to maintain configuration during deep sleep

## Working Principle

### Deep Sleep Mechanism

1. **Sleep Preparation**: Configure GPIO, enable wakeup sources
2. **Enter Sleep**: ESP32 enters deep sleep mode
3. **Wakeup Detection**: BMI270 continuously monitors motion
4. **Interrupt Wakeup**: Wake up through GPIO interrupt when motion is detected

### Any-Motion Configuration

```c
// Any-Motion detection parameters
config.cfg.any_motion.duration = 4;      // Duration: 80ms
config.cfg.any_motion.threshold = 0x68;  // Threshold: ~50mg

// Interrupt pin configuration
pin_config.pin_cfg[0].lvl = BMI2_INT_ACTIVE_HIGH;  // Active high
pin_config.pin_cfg[0].od = BMI2_INT_PUSH_PULL;     // Push-pull output
pin_config.int_latch = BMI2_INT_NON_LATCH;         // Non-latch mode
```

### Wakeup Source Configuration

```c
// Configure EXT1 wakeup source (button and IMU interrupt)
esp_sleep_enable_ext1_wakeup((1ULL << KEY_PIN) | (1ULL << IMU_INT_PIN), ESP_EXT1_WAKEUP_ANY_HIGH);

// Configure EXT0 wakeup source (BOOT button)
esp_sleep_enable_ext0_wakeup(BOOT_PIN, 0);
```

## Usage

### 1. Compile and Flash

```bash
cd examples/power_management/anymotion_wakeup
idf.py set-target esp32s3  # Select target according to your development board
idf.py build
idf.py flash monitor
```

### 2. Test Wakeup Function

1. **System Startup**: Device displays configuration information after startup
2. **Auto Sleep**: Automatically enters deep sleep after 10 seconds of inactivity
3. **Motion Wakeup**: Move device to trigger any-motion wakeup
4. **Button Wakeup**: Press user button to wake up device
5. **BOOT Wakeup**: Press BOOT button to wake up device

## Output Example

### Normal Startup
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

### Wakeup from IMU Motion Detection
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

### Wakeup from Button Press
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

## Power Characteristics

### Deep Sleep Power Consumption
- **ESP32 Deep Sleep**: ~10μA
- **BMI270 Active Mode**: ~1.5mA
- **Total Power**: ~1.51mA (during motion detection)

### Wakeup Time
- **ESP32 Wakeup Time**: ~1-2ms
- **BMI270 Response Time**: ~50-100ms
- **Total Wakeup Delay**: ~100-200ms

## Parameter Adjustment

### Increase Wakeup Sensitivity
```c
config.cfg.any_motion.threshold = 0x40;  // Lower threshold to ~32mg
config.cfg.any_motion.duration = 2;      // Reduce duration to 40ms
```

### Decrease Wakeup Sensitivity
```c
config.cfg.any_motion.threshold = 0x80;  // Increase threshold to ~64mg
config.cfg.any_motion.duration = 8;      // Increase duration to 160ms
```

### Adjust Sleep Timeout
```c
const TickType_t sleep_timeout = pdMS_TO_TICKS(5000);  // Sleep after 5 seconds
const TickType_t sleep_timeout = pdMS_TO_TICKS(30000); // Sleep after 30 seconds
```

## GPIO Hold Mechanism

The example uses GPIO hold functionality to maintain pin configuration during deep sleep:

```c
// Hold wakeup GPIOs before entering deep sleep
gpio_hold_en(KEY_PIN);
gpio_hold_en(IMU_INT_PIN);
gpio_hold_en(POWER_CTRL_GPIO);

// Release GPIO hold after wakeup
gpio_hold_dis(KEY_PIN);
gpio_hold_dis(IMU_INT_PIN);
gpio_hold_dis(POWER_CTRL_GPIO);
```

This ensures that:
- GPIO pull-up/pull-down configuration is maintained
- Wakeup sources remain functional during deep sleep
- GPIO state is preserved across sleep cycles

## Notes

- Ensure the BMI270 sensor is correctly connected to the ESP32 I2C pins
- The interrupt pin needs to be correctly connected to the BMI270 INT1 pin
- BMI270 must be configured with Toy firmware for any-motion detection
- Most peripherals are turned off during deep sleep
- GPIO hold must be released after wakeup before reconfiguring pins
- Some peripherals need to be reinitialized after wakeup
- Adjust motion detection parameters according to actual applications
- For custom boards, configure GPIO pins through `idf.py menuconfig`

## Troubleshooting

1. **Cannot Wake Up**: Check interrupt pin connections and configuration
2. **False Wakeup**: Adjust any-motion threshold and duration
3. **High Power Consumption**: Check if peripherals are not properly turned off
4. **Wakeup Delay**: Optimize interrupt response time

## Application Scenarios

- **Smart Watches**: Motion detection wakeup display
- **IoT Devices**: Low-power motion monitoring
- **Security Monitoring**: Device movement detection
- **Wearable Devices**: Gesture wakeup functionality
- **Industrial Sensors**: Motion-triggered data collection 