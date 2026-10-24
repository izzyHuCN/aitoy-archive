# ESP-NOW LED Strip Receiver Example

## Overview

This example demonstrates how to receive ESP-NOW messages and control WS2812 LED strips. It receives RGB color control commands from gesture sensors (rotate_ctrl and tap_ctrl) and displays the corresponding colors on the LED strip.

## Features

- **ESP-NOW Message Reception**: Receives ESP-NOW broadcast messages from sender
- **RGB Color Control**: Parses received RGB color values and displays them on LED strip
- **WS2812 Support**: Controls WS2812 addressable LED strips
- **Real-time Display**: Low-latency color updates
- **Multi-platform Support**: Supports ESP32-C6 and other ESP32 development boards

## Hardware Requirements

- ESP32 development board:
  - ESP32-C6 (default configuration, recommended)
  - Other ESP32 series boards (ESP32, ESP32-S3, etc.)
- WS2812 addressable LED strip
- Connection cables
- 5V power supply for LED strip

## Pin Connections

| ESP32-C6 Pin | WS2812 Pin | Description |
|--------------|------------|-------------|
| GPIO 8        | DI         | Data input |
| GPIO 19       | Power Control | Power enable (low active) |
| 5V            | VCC        | Power positive |
| GND           | GND        | Power ground |

**Note**: The GPIO number can be changed in the code via `RMT_LED_STRIP_GPIO_NUM` macro.

## Configuration

### Code Configuration

The following parameters can be adjusted in `main/led_strip_example_main.c`:

```c
// LED strip GPIO pin
#define RMT_LED_STRIP_GPIO_NUM 8  // Change to your GPIO pin

// Number of LEDs
#define EXAMPLE_LED_NUMBERS 25  // Change to your LED strip length
```

### ESP-NOW Channel Configuration

Ensure the receiver uses the same Wi-Fi channel as the sender (default channel 1):

```c
#define EXAMPLE_ESPNOW_CHANNEL 1  // Change to your channel
```

## Usage

1. **Build and Flash**:
   ```bash
   idf.py set-target esp32c6  # 或根据硬件平台选择
   idf.py build
   idf.py flash monitor
   ```

2. **Run Test**:
   - Ensure sender (rotate_ctrl or tap_ctrl) is configured and running
   - Receiver will automatically receive ESP-NOW messages and control LED strip
   - When sender sends RGB color commands, receiver will display the corresponding colors

## Integration with Senders

This receiver is designed to work with:
- **rotate_ctrl**: Receives rotation-based RGB color commands
  - Brightness mode: RGB values (R=G=B, representing white light brightness)
  - Gradient mode: RGB values converted from HSV color space
- **tap_ctrl**: Receives tap-based RGB color commands
  - Triple tap cycles through 5 color modes: pink, orange, green, cyan, and off

Both senders use the same ESP-NOW communication protocol and RGB data format, making this receiver compatible with both.

## Output Example

```
I (1234) example: ESP-NOW ready on channel 1
I (1234) example: Waiting for RGB via ESP-NOW...
I (5678) example: Received RGB: 127,127,127
I (5678) example: Setting LED strip color...
```

## Supported Commands

The receiver accepts RGB color values via ESP-NOW:
- **Format**: RGB values (R, G, B each 8 bits, 0-255)
- **Brightness Mode** (from rotate_ctrl): R=G=B values representing white light brightness
- **Gradient Mode** (from rotate_ctrl): RGB values representing colors from HSV color space
- **Color Mode** (from tap_ctrl): RGB values for predefined colors (pink, orange, green, cyan, off)

## Notes

1. **Channel Matching**: Ensure receiver and sender use the same Wi-Fi channel (default channel 1)
2. **Power Supply**: LED strips require 5V power supply, ensure sufficient current capacity
3. **LED Count**: Configure the correct number of LEDs to match your LED strip length
4. **GPIO Selection**: Choose appropriate GPIO pin that supports RMT peripheral
5. **Power Control**: GPIO19 is used for power enable control (low active)

## Troubleshooting

1. **LED strip not lighting**: 
   - Check GPIO connection
   - Verify 5V power supply
   - Check LED count configuration
   - Confirm power enable GPIO19 is pulled low

2. **No messages received**: 
   - Check Wi-Fi channel configuration (must match sender)
   - Verify ESP-NOW initialization
   - Check serial output for connection status

3. **Colors not displaying correctly**:
   - Verify RGB message format
   - Check LED strip connection
   - Confirm LED count matches actual strip length

4. **Power issues**:
   - Ensure sufficient 5V power supply current
   - Check power enable GPIO configuration
   - Verify power control circuit

## Technical Parameters

- **Communication Protocol**: ESP-NOW
- **Working Channel**: 1 (configurable)
- **LED Type**: WS2812
- **Communication Distance**: ~100-200 meters (depending on environment)
- **Update Rate**: Real-time (depends on sender update frequency)
- **Color Depth**: 24-bit RGB (8 bits per channel)

## Application Scenarios

- **Smart Lighting**: Wireless control of ambient lighting
- **Color Display**: Display colors based on sensor input
- **Home Automation**: Gesture-controlled lighting
- **Decorative Lighting**: Dynamic color effects
- **Status Indication**: Visual feedback for system status

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
