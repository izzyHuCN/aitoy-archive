# BMI270 Circle Gesture Recognition Example

## Overview

This example demonstrates how to use the BMI270 Circle sensor for circular gesture recognition. Through dedicated circle firmware and optimized algorithms, it enables high-precision circular gesture detection suitable for various application scenarios.

## Features

- **Multi-axis Detection**: Supports X, Y, Z three-axis accelerometer and gyroscope data
- **Adjustable Sensitivity**: Supports sensitivity adjustment through code
- **Real-time Processing**: Low-latency gesture recognition response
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
- BMI270 Circle sensor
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
// XYZ axis configuration
#define X_AXIS_ENABLE    1    // X axis enable
#define Y_AXIS_ENABLE    1    // Y axis enable  
#define Z_AXIS_ENABLE    1    // Z axis enable

// Sensitivity configuration
#define SENSITIVITY_LEVEL 2    // Sensitivity level (1-5)
```

## Pin Connections

| ESP32 Pin | BMI270 Pin | Description |
|-----------|------------|-------------|
| GPIO 1    | SCL        | I2C clock line |
| GPIO 2    | SDA        | I2C data line |
| 3.3V      | VCC        | Power positive |
| GND       | GND        | Power ground |

## Axis Configuration

### Detection Axis Selection
- **X-axis**: Detects circular gestures in left-right direction
- **Y-axis**: Detects circular gestures in forward-backward direction  
- **Z-axis**: Detects circular gestures in vertical direction

### Sensitivity Adjustment
- **Level 1**: Highest sensitivity, suitable for fine gestures
- **Level 2**: High sensitivity, suitable for general applications
- **Level 3**: Medium sensitivity, balances performance and power consumption
- **Level 4**: Low sensitivity, suitable for large motion detection
- **Level 5**: Lowest sensitivity, suitable for rough gestures

## ESP-NOW Communication

This example uses the ESP-NOW protocol to wirelessly send gesture recognition results to the receiver. When a circular gesture is detected, it automatically sends corresponding control commands via ESP-NOW.

### Gesture to Command Mapping

| Gesture Action | Command Sent | Description |
|----------------|--------------|-------------|
| Clockwise circular gesture | `esp_hi_trun_left` | Sends turn left command when rotating sensor clockwise |
| Counter-clockwise circular gesture | `esp_hi_trun_right` | Sends turn right command when rotating sensor counter-clockwise |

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
- **Reliability**: Sends 5 packets per gesture detection to improve reliability
- **Data Format**: Contains command string and counter

## Usage

1. **Build and Flash**:
   ```bash
   idf.py build
   idf.py flash monitor
   ```

2. **Run Test**:
   - Perform circular gestures above the sensor
   - Observe serial output for detection results and ESP-NOW transmission logs
   - Adjust sensitivity according to actual needs
   - Ensure receiver is properly configured and running

## Output Example

```
I (1234) BMI270: Circle gesture detected!
I (1234) BMI270: Axis: X, Sensitivity: 2
I (1234) BMI270: Gesture confidence: 85%
I (1234) MAIN: Sending ESP-NOW command: esp_hi_trun_left, counter: 0
```

## Testing Methods

### Basic Testing
1. Perform circular gestures 5-10cm above the sensor
2. Maintain continuity of gesture trajectory
3. Observe serial output for detection results

### Performance Testing
1. Test circular gestures of different sizes
2. Test gestures at different speeds
3. Test gestures in different axis directions

## Notes

- Ensure sensor is securely installed to avoid vibration interference
- Gesture trajectory should maintain continuity, avoid interruption
- Adjust sensitivity parameters according to actual application
- Ensure receiver is properly configured and running

## Troubleshooting

### Common Issues
1. **I2C communication failure**: Check I2C pin connections and pull-up resistors
2. **Inaccurate detection**: Adjust sensitivity parameters or check gesture trajectory
3. **Response delay**: Check system load and interrupt configuration
4. **ESP-NOW transmission failure**: Check Wi-Fi channel configuration and receiver status

### Debugging Suggestions
- Use oscilloscope to check I2C signal quality
- Check power supply voltage stability
- Verify sensor firmware version
- Test different gesture modes
- Check serial logs to confirm ESP-NOW transmission status

## Application Scenarios

- **Smart Watch**: Gesture control interface
- **Wearable Devices**: Sports mode switching
- **Smart Home**: Gesture control devices
- **Game Controller**: Gesture input
- **Industrial Control**: Gesture operation interface

## Technical Parameters

- **Detection Accuracy**: ±5°
- **Response Time**: < 100ms
- **Power Consumption**: < 2mA (operating mode)
- **Operating Temperature**: -40°C to +85°C
- **Communication Interface**: I2C (400kHz)

## Changelog

- v1.0.0: Initial version, supports basic circular gesture detection
- v1.1.0: Added multi-axis support and sensitivity adjustment
- v1.2.0: Optimized detection algorithm, improved accuracy
- v1.3.0: Added ESP-NOW communication functionality

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
