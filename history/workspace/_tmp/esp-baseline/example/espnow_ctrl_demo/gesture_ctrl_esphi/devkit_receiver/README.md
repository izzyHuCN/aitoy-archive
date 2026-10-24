# ESP-NOW Receiver Example

## Overview

This example demonstrates how to receive ESP-NOW messages and print logs. It receives control commands from BMI270 gesture sensors (circle_ctrl and push_ctrl) and prints corresponding log information based on command types. This receiver is designed for debugging and testing purposes.

## Features

- **ESP-NOW Message Reception**: Receives ESP-NOW broadcast messages from sender
- **Command Parsing**: Parses received command strings
- **Log Printing**: Prints corresponding log information based on command types
- **100ms Interval Processing**: Processes at most one message per 100ms (meets receiver requirements)
- **ESP-SPOT-C5 Support**: Optimized for ESP-SPOT-C5 hardware

## Hardware Requirements

- ESP32 development board:
  - ESP-SPOT-C5 (default configuration)

## Configuration

### Menuconfig Configuration

1. **Board Selection**:
   ```
   Component config -> Board Selection -> ESP SPOT C5
   ```

## Usage

1. **Build and Flash**:
   ```bash
   idf.py build
   idf.py flash monitor
   ```

2. **Run Test**:
   - Ensure sender (circle_ctrl or push_ctrl) is configured and running
   - Receiver will automatically receive ESP-NOW messages and print logs
   - When sender detects circular gestures (circle_ctrl) or push/pull actions (push_ctrl), receiver will print corresponding command logs

## Output Example

```
I (1234) ESP_NOW_RECEIVER: === ESP-NOW Receiver Example ===
I (1234) ESP_NOW_RECEIVER: Board: ESP-SPOT-C5
I (1234) ESP_NOW_RECEIVER: Channel: 1
I (1234) ESP_NOW_RECEIVER: Message processing interval: 100 ms
I (1234) ESP_NOW_RECEIVER: ========================================
I (1234) ESP_NOW_RECEIVER: Waiting for ESP-NOW messages...
I (1234) ESP_NOW_RECEIVER: Supported commands:
I (1234) ESP_NOW_RECEIVER:   - esp_hi_trun_left  (turn left)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_trun_right (turn right)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_forward     (forward)
I (1234) ESP_NOW_RECEIVER:   - esp_hi_sway        (sway)
I (5678) ESP_NOW_RECEIVER: ========================================
I (5678) ESP_NOW_RECEIVER: Received ESP-NOW Message:
I (5678) ESP_NOW_RECEIVER:   Message: esp_hi_trun_left
I (5678) ESP_NOW_RECEIVER:   Counter: 0
I (5678) ESP_NOW_RECEIVER: ========================================
I (5678) ESP_NOW_RECEIVER: >>> Command: TURN LEFT (from +y push)
```

## Supported Commands

### From circle_ctrl (circular gestures):
- `esp_hi_trun_left`: Turn left (from clockwise circular gesture)
- `esp_hi_trun_right`: Turn right (from counter-clockwise circular gesture)

### From push_ctrl (push/pull actions):
- `esp_hi_trun_left`: Turn left (from +y direction push)
- `esp_hi_trun_right`: Turn right (from -y direction push)
- `esp_hi_forward`: Forward (from +x or +z direction push)
- `esp_hi_sway`: Sway (from -x or -z direction push)

## Notes

1. **Channel Matching**: Ensure receiver and sender use the same Wi-Fi channel (default channel 1)
2. **Message Interval**: Receiver processes at most one message per 100ms, which meets the receiver processing requirements
3. **Message Queue**: Uses queue to buffer received messages, avoiding complex logic processing in interrupt callbacks
4. **Memory Management**: Received messages are dynamically allocated in the queue and automatically freed after processing

## Integration with Senders

This receiver is designed to work with:
- **circle_ctrl**: Receives circular gesture detection commands (clockwise/counter-clockwise)
- **push_ctrl**: Receives push/pull detection commands (6 directions: +x, -x, +y, -y, +z, -z)

Both senders use the same ESP-NOW communication protocol and command format, making this receiver compatible with both. This receiver is primarily used for debugging and testing purposes. For actual servo dog control, use the `esphi_receiver` instead.

## Troubleshooting

1. **No messages received**: Check Wi-Fi channel configuration (must match sender)
2. **Messages not processed**: Check serial output for queue status
3. **Memory issues**: Monitor free heap size if processing many messages

## License

This example is part of the ESP-SPOT project and follows the project's licensing terms.
