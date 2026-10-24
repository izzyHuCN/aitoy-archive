# BMI270 Triple Tap RGB Color Switching Example

## Overview

This example demonstrates how to use the BMI270 Circle sensor for triple tap detection and switch different RGB colors through triple tap actions. Each triple tap cycles through 5 color modes: pink, orange, green, cyan, and off.

## Features

- **Triple Tap Detection**: Uses BMI270 Circle firmware to detect when the sensor is tapped three times in quick succession
- **RGB Color Switching**: Triple tap cycles through 5 color modes
- **ESP-NOW Communication**: Wirelessly sends RGB color control commands via ESP-NOW protocol
- **Interrupt Handling**: Uses ESP32 GPIO interrupts for efficient event detection
- **Multiple Board Support**: Supports various ESP32 development boards
- **False Trigger Prevention**: 3-second cooling period to prevent false triggers

## Hardware Requirements

- ESP32 development board (supports the following models):
  - ESP-SPOT-C5
  - ESP-SPOT-S3
  - ESP-ASTOM-S3
  - ESP-ECHOEAR-S3
  - Custom development board
- BMI270 Circle sensor
- I2C connection cables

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

## Pin Connections

| ESP32 Pin | BMI270 Pin | Description |
|-----------|------------|-------------|
| GPIO 1 (S3) / GPIO 26 (C5) | SCL | I2C clock line |
| GPIO 2 (S3) / GPIO 25 (C5) | SDA | I2C data line |
| GPIO 5 (S3) / GPIO 3 (C5) | INT | Interrupt pin |
| 3.3V | VCC | Power positive |
| GND | GND | Power ground |

## Function Description

### Triple Tap Detection

- **Detection Method**: Sensor is tapped three times in quick succession
- **Detection Axes**: Supports X, Y, Z three-axis detection
- **Cooling Period**: Waits 3 seconds after triple tap detection before next detection to prevent false triggers

### RGB Color Modes

Each triple tap cycles through the following 5 color modes:

| Mode | Color | RGB Values | Description |
|------|-------|------------|-------------|
| 0 | Pink | (255, 20, 147) | Pink color |
| 1 | Orange | (255, 165, 0) | Orange color |
| 2 | Green | (32, 255, 0) | Bright green |
| 3 | Cyan | (0, 255, 255) | Cyan color |
| 4 | Off | (0, 0, 0) | LED off |

**Switching Order**: Pink → Orange → Green → Cyan → Off → Pink (cycle)

## ESP-NOW Communication

This example uses the ESP-NOW protocol to wirelessly send RGB color control commands to the receiver LED strip.

### Communication Parameters

- **Communication Channel**: 1 (can be modified in code via `EXAMPLE_ESPNOW_CHANNEL`)
- **Transmission Mode**: Broadcast mode (MAC address: FF:FF:FF:FF:FF:FF)
- **Data Format**: RGB color values (R, G, B each 8 bits)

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
   - Quickly tap the sensor three times in succession (triple tap)
   - Observe serial output for detection results and color switching logs
   - Verify ESP-NOW commands are sent correctly
   - Ensure receiver is properly configured and running

## Output Example

```
I (1234) MAIN: === BMI270 Triple Tap Detection Example ===
I (1234) MAIN: Tap the board to detect triple tap
I (2345) MAIN: Interrupt detected!
I (2345) MAIN: Tap interrupt detected!
I (2345) MAIN: Tap output: 0x04
I (2345) MAIN: Triple Tap Detected!
I (2345) MAIN: Switch color mode -> 1
I (2345) MAIN: Sent RGB: 255,165,0
I (2345) MAIN: Waiting 3 seconds before next detection...
I (5345) MAIN: Ready for next tap detection...
```

## Testing Methods

### Basic Testing
1. Quickly tap the sensor three times to test triple tap detection
2. Observe serial output for detection results and color switching information
3. Verify ESP-NOW commands are sent correctly
4. Check if receiver LED strip switches colors as expected

### Performance Testing
1. Test tap actions with different forces
2. Test triple tap actions at different speeds
3. Test response time for continuous triple taps
4. Verify cooling period works correctly

## Notes

- Ensure sensor is securely installed to avoid false triggers
- Triple tap actions must be completed within a short time window (defined by sensor firmware)
- Waits 3 seconds after triple tap detection before next detection (debounce)
- Ensure receiver is properly configured and running
- Tap actions require sufficient force to trigger detection

## Troubleshooting

### Common Issues
1. **I2C communication failure**: Check I2C pin connections and pull-up resistors
2. **Inaccurate triple tap detection**: Ensure tap actions have sufficient speed and force
3. **Response delay**: Check system load and interrupt configuration
4. **ESP-NOW transmission failure**: Check Wi-Fi channel configuration and receiver status
5. **Color switching not working**: Check if receiver is running properly

### Debugging Suggestions
- Use oscilloscope to check I2C signal quality
- Check power supply voltage stability
- Verify sensor firmware version (requires Circle firmware)
- Test tap actions with different forces
- Check serial logs to confirm ESP-NOW transmission status
- Verify receiver LED strip connection

## Application Scenarios

- **Smart Light Control**: Triple tap to switch different colored ambient lights
- **Smart Home**: Gesture control device colors
- **Wearable Devices**: Tap to switch modes
- **Game Controller**: Tap input control
- **Industrial Control**: Tap operation interface

## Technical Parameters

- **Detection Type**: Triple tap detection (only detects triple tap, ignores single and double taps)
- **Response Time**: < 100ms
- **Sampling Rate**: 50Hz (accelerometer)
- **Cooling Period**: 3 seconds
- **Operating Temperature**: -40°C to +85°C
- **Communication Interface**: I2C (100kHz)

## Changelog

- v1.0.0: Initial version, supports basic triple tap detection
- v1.1.0: Added RGB color switching functionality
- v1.2.0: Optimized detection algorithm, improved reliability
- v1.3.0: Added ESP-NOW communication functionality

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
