# BMI270 Push Detection Example

## Overview

This example demonstrates how to use the BMI270 Toy sensor for push/pull action detection. Through dedicated Toy firmware and optimized algorithms, it enables high-precision push/pull action detection suitable for various application scenarios.

## Features

- **Multi-direction Detection**: Supports push detection in 6 directions (+x, -x, +y, -y, +z, -z)
- **Real-time Processing**: Low-latency action recognition response
- **Multi-platform Support**: Supports multiple ESP32 development boards
- **Flexible Configuration**: Supports pin configuration through menuconfig
- **ESP-NOW Communication**: Wirelessly sends control commands to receiver

## Hardware Requirements

- ESP32 development board (supports the following models):
  - ESP-SPOT-C5
  - ESP-SPOT-S3
  - ESP-ASTOM-S3
  - ESP-ECHOEAR-S3
  - Custom development board
- BMI270 Toy sensor
- Connection cables

## Configuration

### Menuconfig Configuration

1. **Board Selection**:
   ```
   Component config -> BMI270 Sensor -> Board Selection
   ```
   Select the corresponding development board model

2. **Custom Pin Configuration**:
   ```
   Component config -> BMI270 Sensor -> Custom Pin Configuration
   ```
   Configure I2C pins:
   - I2C SCL Pin
   - I2C SDA Pin

### Code Configuration

The following parameters can be adjusted in `main.c`:

```c
// Accelerometer configuration
#define ACCEL_ODR        BMI2_ACC_ODR_400HZ    // Sampling rate 400Hz
#define ACCEL_RANGE      BMI2_ACC_RANGE_4G     // Range ±4G

// Gyroscope configuration
#define GYRO_ODR         BMI2_GYR_ODR_400HZ    // Sampling rate 400Hz
#define GYRO_RANGE       BMI2_GYR_RANGE_500    // Range ±500dps
```

## Pin Connections

| ESP32 Pin | BMI270 Pin | Description |
|-----------|------------|-------------|
| GPIO 1    | SCL        | I2C clock line |
| GPIO 2    | SDA        | I2C data line |
| 3.3V      | VCC        | Power positive |
| GND       | GND        | Power ground |

## Push Direction Description

### Detection Directions
- **+x direction**: Push sensor to the right
- **-x direction**: Push sensor to the left
- **+y direction**: Push sensor forward
- **-y direction**: Push sensor backward
- **+z direction**: Push sensor upward
- **-z direction**: Push sensor downward

### Detection Principle
- Uses accelerometer and gyroscope to detect high acceleration changes
- Real-time response to push/pull actions via interrupt
- Automatically identifies push direction and sends corresponding commands

## ESP-NOW Communication

This example uses the ESP-NOW protocol to wirelessly send push/pull detection results to the receiver. When a push/pull action is detected, it automatically sends corresponding control commands via ESP-NOW.

### Action to Command Mapping

| Push Direction | Command Sent | Description |
|----------------|--------------|-------------|
| +y direction push | `esp_hi_turn_left` | Sends turn left command when pushing sensor forward |
| -y direction push | `esp_hi_turn_right` | Sends turn right command when pushing sensor backward |
| +x direction push | `esp_hi_forward` | Sends forward command when pushing sensor to the right |
| -x direction push | `esp_hi_sway` | Sends sway command when pushing sensor to the left |
| +z direction push | `esp_hi_forward` | Sends forward command when pushing sensor upward |
| -z direction push | `esp_hi_sway` | Sends sway command when pushing sensor downward |

### Receiver Configuration

**Important**: This example requires a receiver to receive and process ESP-NOW commands. Two receiver options are available:

1. **devkit_receiver** (for debugging and testing):
   - Receives ESP-NOW messages and prints logs
   - Suitable for ESP-SPOT-C5 or other ESP32 development boards
   - Navigate to the `devkit_receiver` directory and build/flash the firmware

2. **esphi_receiver** (for actual control):
   - Receives control commands and controls servo dog actions
   - Requires ESP-HI hardware platform
   - Navigate to the `esphi_receiver` directory and build/flash the firmware

Receiver configuration steps:
1. Navigate to the receiver directory (`devkit_receiver` or `esphi_receiver`)
2. Build and flash the firmware:
   ```bash
   idf.py build
   idf.py flash monitor
   ```
3. Ensure both sender and receiver use the same Wi-Fi channel (default channel 1)
4. The receiver will receive and process commands sent by the sender

### ESP-NOW Communication Parameters

- **Communication Channel**: 1 (can be modified in code via `EXAMPLE_ESPNOW_CHANNEL`)
- **Transmission Mode**: Broadcast mode (MAC address: FF:FF:FF:FF:FF:FF)
- **Reliability**: Sends 5 packets per push detection to improve reliability
- **Data Format**: Contains command string and counter
- **Debounce**: Waits 1 second after detection before next detection

## Usage

1. **Build and Flash**:
   ```bash
   idf.py build
   idf.py flash monitor
   ```

2. **Run Test**:
   - Perform push/pull actions on the sensor
   - Observe serial output for detection results and ESP-NOW transmission logs
   - Ensure receiver is properly configured and running

## Output Example

```
I (1234) MAIN: Push generated!
I (1234) MAIN: Push direction: +y
I (1234) MAIN: Sending ESP-NOW command: esp_hi_trun_left, counter: 0
I (1234) MAIN: ESP-NOW packet 1/5 sent successfully
```

## Testing Methods

### Basic Testing
1. Quickly push/pull the sensor to test detection in all directions
2. Observe serial output for detection results and direction information
3. Verify ESP-NOW commands are sent correctly

### Performance Testing
1. Test push/pull actions with different forces
2. Test push/pull actions at different speeds
3. Test response to continuous push/pull actions

## Notes

- Ensure sensor is securely installed to avoid false triggers
- Push/pull actions require sufficient speed and force to trigger detection
- Waits 1 second after detection before next detection (debounce)
- Ensure receiver is properly configured and running

## Troubleshooting

### Common Issues
1. **I2C communication failure**: Check I2C pin connections and pull-up resistors
2. **Inaccurate detection**: Ensure push/pull actions have sufficient speed and force
3. **Response delay**: Check system load and interrupt configuration
4. **ESP-NOW transmission failure**: Check Wi-Fi channel configuration and receiver status

### Debugging Suggestions
- Use oscilloscope to check I2C signal quality
- Check power supply voltage stability
- Verify sensor firmware version (requires Toy firmware)
- Test push/pull actions in different directions
- Check serial logs to confirm ESP-NOW transmission status

## Application Scenarios

- **Smart Remote Control**: Push/pull actions to control devices
- **Game Controller**: Action input
- **Smart Home**: Gesture control devices
- **Wearable Devices**: Sports mode switching
- **Industrial Control**: Action operation interface

## Technical Parameters

- **Detection Directions**: 6 directions (+x, -x, +y, -y, +z, -z)
- **Response Time**: < 100ms
- **Sampling Rate**: 400Hz (accelerometer and gyroscope)
- **Range**: ±4G (accelerometer), ±500dps (gyroscope)
- **Operating Temperature**: -40°C to +85°C
- **Communication Interface**: I2C (100kHz)

## Changelog

- v1.0.0: Initial version, supports basic push detection
- v1.1.0: Added ESP-NOW communication functionality
- v1.2.0: Optimized detection algorithm, improved reliability

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
