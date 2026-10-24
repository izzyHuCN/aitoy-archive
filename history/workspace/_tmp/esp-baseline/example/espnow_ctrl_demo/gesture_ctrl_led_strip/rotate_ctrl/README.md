# BMI270 Rotation LED Control Example

## Overview

This example demonstrates how to use the BMI270 Toy sensor for rotation angle detection and control LED strips through sensor rotation. It supports two control modes: rotation brightness control mode and rotation gradient color mode, which can be switched by button click.

## Features

- **Rotation Detection**: Uses BMI270 Toy firmware for precise rotation angle measurement
- **Dual Modes**: 
  - **Brightness Mode**: Rotate sensor to control white light brightness (360° cycle: 90°=0%, 270°=100%, 0°/180°=50%)
  - **Gradient Mode**: Rotate sensor to control colorful LED colors (continuous cycling)
- **Mode Switching**: Button click to switch between brightness and gradient modes
- **Smooth Transitions**: 0.75x adjustment rate for smooth brightness changes
- **ESP-NOW Communication**: Wirelessly control LED strips via ESP-NOW protocol
- **Status LED**: WS2812 LED provides visual feedback (white double blink) for mode switching
- **Multi-platform Support**: Supports multiple ESP32 development boards

## Hardware Requirements

- ESP32 development board (supports the following models):
  - ESP-SPOT-C5
  - ESP-SPOT-S3
  - ESP-ASTOM-S3
  - ESP-ECHOEAR-S3
  - Custom development board
- BMI270 Toy sensor
- I2C connection cables
- Mode switch button (high active, optional)
- WS2812 LED strip (for status indication, optional)
- Power control GPIOs (optional)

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
#define ACCEL_ODR        BMI2_ACC_ODR_200HZ    // Sampling rate 200Hz
#define ACCEL_RANGE      BMI2_ACC_RANGE_16G     // Range ±16G

// Gyroscope configuration
#define GYRO_ODR         BMI2_GYR_ODR_200HZ     // Sampling rate 200Hz
#define GYRO_RANGE       BMI2_GYR_RANGE_2000    // Range ±2000dps
```

## Pin Connections

| ESP32 Pin | Peripheral | Description |
|-----------|------------|-------------|
| GPIO 1 (S3) / GPIO 26 (C5) | SCL | I2C clock line |
| GPIO 2 (S3) / GPIO 25 (C5) | SDA | I2C data line |
| GPIO 12 (S3) / GPIO 5 (C5) | Button | Mode switch button (high active) |
| GPIO 11 (S3) / GPIO 27 (C5) | LED | WS2812 status LED |
| 3.3V | VCC | Power positive |
| GND | GND | Power ground |

## Function Description

### Brightness Mode (Default)

Rotate sensor to control white light brightness. Brightness mapping:
- **0°**: 50% brightness
- **90°**: 0% brightness
- **180°**: 50% brightness
- **270°**: 100% brightness

Smooth transitions are achieved with a 0.75x adjustment rate, ensuring natural and smooth brightness changes.

### Gradient Mode

In gradient mode, the rotation angle directly maps to HSV hue:
- **0°**: Red
- **60°**: Yellow
- **120°**: Green
- **180°**: Cyan
- **240°**: Blue
- **300°**: Magenta

Colors cycle continuously with no angle limits, achieving colorful LED effects.

### Mode Switching

- **Button Click**: Switch between brightness mode and gradient mode
- **Visual Feedback**: Status LED will white double blink when switching modes
- **State Preservation**: After switching modes, the brightness or color corresponding to the current rotation angle is immediately applied

## ESP-NOW Communication

This example uses the ESP-NOW protocol to wirelessly send control commands to the receiver LED strip.

### Communication Parameters

- **Communication Channel**: 1 (can be modified in code via `EXAMPLE_ESPNOW_CHANNEL`)
- **Transmission Mode**: Broadcast mode (MAC address: FF:FF:FF:FF:FF:FF)
- **Data Format**:
  - Brightness mode: Send RGB values (R=G=B, representing white light brightness)
  - Gradient mode: Send RGB values (converted from HSV)

### Receiver Configuration

**Important**: This example requires a receiver LED strip. The receiver needs to be flashed with the `led_strip_receiver` firmware to receive and control the LED strip.

Receiver configuration steps:
1. Navigate to the `led_strip_receiver` directory
2. Build and flash the firmware to receiver hardware (ESP32-C6 or other supported boards):
   ```bash
   idf.py set-target esp32c6  # 或根据硬件平台选择
   idf.py build
   idf.py flash monitor
   ```
3. Ensure both sender and receiver use the same Wi-Fi channel (default channel 1)
4. The receiver will receive and process RGB control commands sent by the sender

## Usage

1. **Build and Flash**:
   ```bash
   idf.py build
   idf.py flash monitor
   ```

2. **Run Test**:
   - Rotate sensor to control LED brightness or color
   - Click button to switch between brightness mode and gradient mode
   - Observe status LED white double blink feedback
   - Ensure receiver is properly configured and running

## Output Example

```
I (1234) MAIN: === BMI270 TOY Rotation LED Control Example ===
I (1234) MAIN: Mode switched to: Brightness
I (1234) MAIN: Set brightness to 50%
I (1234) MAIN: Sent RGB: 127,127,127
I (2345) MAIN: Mode switched to: Gradient
I (2345) MAIN: Set gradient color: H=120.0°, RGB=(0,255,0)
```

## Testing Methods

### Basic Testing
1. Rotate sensor and observe LED brightness or color changes
2. Click button to switch modes and observe status LED feedback
3. Verify ESP-NOW commands are sent correctly

### Performance Testing
1. Test response at different rotation speeds
2. Test mode switching response time
3. Test smoothness of continuous rotation

## Notes

- Ensure sensor is securely installed to avoid false triggers
- Rotation actions should maintain continuity for smooth control effects
- Button is high active and requires pull-down resistor configuration
- Ensure receiver is properly configured and running
- Status LED is optional, related code can be removed if not needed

## Troubleshooting

### Common Issues
1. **I2C communication failure**: Check I2C pin connections and pull-up resistors
2. **Inaccurate rotation detection**: Check sensor installation and rotation parameter configuration
3. **Button not responding**: Check button wiring and GPIO configuration
4. **ESP-NOW transmission failure**: Check Wi-Fi channel configuration and receiver status
5. **LED not working**: Verify WS2812 connection and GPIO configuration

### Debugging Suggestions
- Use oscilloscope to check I2C signal quality
- Check power supply voltage stability
- Verify sensor firmware version (requires Toy firmware)
- Check serial logs to confirm ESP-NOW transmission status
- Test different rotation angles and speeds

## Application Scenarios

- **Smart Dimming**: Rotate to control light brightness
- **Ambient Light Control**: Rotate to control colorful lights
- **Smart Home**: Gesture control devices
- **Wearable Devices**: Rotation input control
- **Industrial Control**: Rotation operation interface

## Technical Parameters

- **Detection Accuracy**: ±2°
- **Response Time**: < 100ms
- **Sampling Rate**: 200Hz (accelerometer and gyroscope)
- **Range**: ±16G (accelerometer), ±2000dps (gyroscope)
- **Operating Temperature**: -40°C to +85°C
- **Communication Interface**: I2C (100kHz)

## Changelog

- v1.0.0: Initial version, supports basic rotation detection and brightness control
- v1.1.0: Added gradient mode and button switching functionality
- v1.2.0: Optimized detection algorithm, improved accuracy and smoothness
- v1.3.0: Added status LED feedback functionality

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
