# Workout Push-Pull Detection

## Overview

This example demonstrates how to use the BMI270 Toy sensor to detect push-pull actions for fitness workout counting. It monitors X and Y axis movements, counts push-pull pairs, and tracks workout cycles. This is ideal for tracking exercises like push-ups, pull-ups, and other push-pull movements.

## Features

- **Push-Pull Detection**: Detects push-pull actions on X and Y axes using BMI270 Toy sensor
- **Action Counting**: Automatically counts push-pull pairs and single actions
- **Cycle Tracking**: Tracks workout cycles (10 push-pull actions per cycle)
- **Real-time Monitoring**: Real-time detection and counting of workout movements
- **Multi-axis Support**: Monitors both X and Y axes simultaneously
- **Interrupt-based Detection**: Uses sensor interrupts for efficient motion detection
- **Board Support**: Configurable GPIO pins through Kconfig for different development boards
- **Software I2C**: Supports software I2C implementation for flexible pin configuration

## Hardware Requirements

- ESP32 development board (supports the following models):
  - ESP32-S3 (ESP SPOT S3)
  - ESP32-C5 (ESP SPOT C5)
- BMI270 sensor module with Toy firmware
- Buttons and LED indicators (optional)
- Battery power supply (optional, for portable use)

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
#define KEY_PIN          GPIO_NUM_12  // User button (pull-down, high when pressed)
#define LED_PIN          GPIO_NUM_11  // LED indicator
#define IMU_INT_PIN      5            // IMU interrupt pin
#define I2C_MASTER_SCL_IO 1           // I2C SCL pin (software I2C)
#define I2C_MASTER_SDA_IO 2           // I2C SDA pin (software I2C)
```

### ESP SPOT C5 Pin Definitions
```c
#define POWER_CTRL_GPIO  GPIO_NUM_2
#define BOOT_PIN         GPIO_NUM_28  // BOOT button (pull-up, low when pressed)
#define KEY_PIN          GPIO_NUM_5   // User button (pull-down, high when pressed)
#define LED_PIN          GPIO_NUM_27  // LED indicator
#define IMU_INT_PIN      3            // IMU interrupt pin
#define I2C_MASTER_SCL_IO 26          // I2C SCL pin (software I2C)
#define I2C_MASTER_SDA_IO 25          // I2C SDA pin (software I2C)
```

## Working Principle

### Push-Pull Detection Mechanism

1. **Sensor Configuration**: BMI270 Toy sensor configured to detect push actions on X and Y axes
2. **Interrupt Detection**: Sensor triggers interrupt when push action is detected
3. **Direction Tracking**: Tracks push direction (+X, -X, +Y, -Y) for each axis
4. **Pair Matching**: Matches opposite directions to form push-pull pairs
5. **Counting**: Counts push-pull pairs and single actions
6. **Cycle Calculation**: Calculates workout cycles (10 push-pull actions = 1 cycle)

### Detection Algorithm

- **X-axis Tracking**: Monitors +X and -X push directions
- **Y-axis Tracking**: Monitors +Y and -Y push directions
- **Pair Formation**: A push-pull pair is formed when opposite directions are detected sequentially
- **Single Action**: If same direction is detected twice, it counts as a single action

### Sensor Configuration

```c
// Accelerometer configuration
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_200HZ;        // 200Hz sampling rate
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_16G;      // ±16G range

// Gyroscope configuration
config[BMI2_GYRO].cfg.gyr.odr = BMI2_GYR_ODR_200HZ;         // 200Hz sampling rate
config[BMI2_GYRO].cfg.gyr.range = BMI2_GYR_RANGE_2000;      // ±2000dps range

// Interrupt configuration
uint8_t data = BMI270_TOY_INT_PUSH_MASK;  // Enable push detection interrupt
```

## Usage

### 1. Compile and Flash

```bash
cd examples/workout_pushpull
idf.py set-target esp32s3  # Select target according to your development board
idf.py build
idf.py flash monitor
```

### 2. Start Workout Detection

1. **System Startup**: Device initializes BMI270 sensor and starts monitoring
2. **Attach Sensor**: Attach the device to your body or equipment for workout tracking
3. **Perform Exercises**: Perform push-pull movements (push-ups, pull-ups, etc.)
4. **View Counts**: Monitor serial output for push-pull counts and cycles

## Output Example

### Normal Startup
```
I (283) PUSHPULL_DETECTION: System starting...
I (293) PUSHPULL_DETECTION: BMI270 sensor initialized
I (303) PUSHPULL_DETECTION: Push-pull detection enabled
I (313) PUSHPULL_DETECTION: Ready for workout detection...
```

### Push-Pull Detection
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

### Single Action Detection
```
I (1234) PUSHPULL_DETECTION: PushPull #11 axis x: +X (single)
I (2345) PUSHPULL_DETECTION: PushPull #12 axis y: +Y (single)
```

## Configuration Options

### Adjust Push-Pull Actions Per Cycle

In `main/main.c`, modify:
```c
#define PUSH_PULLS_PER_CYCLE 10  // Change to your desired cycle size
```

### Modify GPIO Pins

For custom boards, configure GPIO pins through `idf.py menuconfig`:
```
Example Configuration → Select Development Board
```

### Adjust Sensor Sensitivity

In `main/main.c`, modify sensor configuration:
```c
// Increase sensitivity (detect smaller movements)
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_8G;   // ±8G range

// Decrease sensitivity (detect larger movements)
config[BMI2_ACCEL].cfg.acc.range = BMI2_ACC_RANGE_16G;   // ±16G range
```

### Change Sampling Rate

```c
// Higher sampling rate (more responsive)
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_400HZ;    // 400Hz

// Lower sampling rate (lower power)
config[BMI2_ACCEL].cfg.acc.odr = BMI2_ACC_ODR_100HZ;    // 100Hz
```

## Application Scenarios

- **Push-up Counter**: Count push-up repetitions during workouts
- **Pull-up Tracker**: Track pull-up exercises
- **Fitness Equipment**: Integrate into fitness equipment for automatic counting
- **Wearable Fitness Tracker**: Wearable device for workout tracking
- **Gym Equipment**: Smart gym equipment with automatic rep counting
- **Rehabilitation**: Track rehabilitation exercises with push-pull movements

## Technical Parameters

- **Detection Axes**: X and Y axes
- **Sampling Rate**: 200Hz (accelerometer and gyroscope)
- **Accelerometer Range**: ±16G
- **Gyroscope Range**: ±2000dps
- **Cycle Size**: 10 push-pull actions per cycle (configurable)
- **Response Time**: < 50ms
- **Communication Interface**: I2C (100kHz)

## Notes

- Ensure the BMI270 sensor is correctly connected to the ESP32 I2C pins
- The interrupt pin needs to be correctly connected to the BMI270 INT1 pin
- BMI270 must be configured with Toy firmware for push detection
- Device should be securely attached to body or equipment for accurate detection
- X and Y axes are monitored independently
- Only opposite direction pairs are counted as push-pull pairs
- Single actions (same direction twice) are also counted separately
- For custom boards, configure GPIO pins through `idf.py menuconfig`

## Troubleshooting

1. **No Detection**: 
   - Check sensor connection and I2C communication
   - Verify interrupt pin connection
   - Check sensor firmware version (must be Toy firmware)

2. **Inaccurate Counting**:
   - Adjust sensor sensitivity and range
   - Ensure device is securely attached
   - Check movement amplitude and speed

3. **Missing Pairs**:
   - Ensure complete push-pull movements are performed
   - Check that opposite directions are detected sequentially
   - Verify sensor orientation and mounting

4. **False Detections**:
   - Adjust sensor sensitivity
   - Filter out small movements by increasing threshold
   - Check for vibration or interference

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
