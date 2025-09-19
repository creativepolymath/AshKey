# BLE HID Keyboard with ESP32

This project implements a Bluetooth Low Energy (BLE) Human Interface Device (HID) keyboard using an ESP32 microcontroller. The device can send keyboard inputs to a connected client, such as a computer or smartphone, using six buttons to trigger different key combinations.

## Features

- BLE HID keyboard functionality
- Six configurable buttons for sending key combinations
- Predefined key combinations: Ctrl+C, Ctrl+V, Spacebar, Ctrl+F10, Ctrl+F11, Ctrl+F12
- Debouncing implemented for button presses
- Serial output for debugging and status messages

## Hardware Requirements

- ESP32 development board
- Six push buttons
- Resistors for pull-up configuration (if not using internal pull-ups)
- Breadboard and jumper wires for connections

## Software Requirements

- Arduino IDE with ESP32 board support
- Required libraries: `BLEDevice`, `BLEHIDDevice`, `HIDTypes`, `HIDKeyboardTypes`

## Setup Instructions

1. **Hardware Setup:**
   - Connect six push buttons to the specified GPIO pins on the ESP32: 0, 1, 2, 3, 5, 6.
   - Use internal pull-up resistors or external resistors as needed.

2. **Software Setup:**
   - Install the Arduino IDE and add ESP32 board support.
   - Install the required libraries for BLE HID functionality.
   - Open the `src/main.cpp` file in the Arduino IDE.

3. **Upload the Code:**
   - Connect the ESP32 to your computer via USB.
   - Select the correct board and port in the Arduino IDE.
   - Upload the code to the ESP32.

## Usage

- Once the ESP32 is powered and the code is running, it will advertise as a BLE HID keyboard named "AshKey 1.2".
- Pair the ESP32 with a BLE-capable device (e.g., computer, smartphone).
- Press the buttons to send the corresponding key combinations to the connected device.
- Monitor the serial output for connection status and button press messages.

## License

This project is licensed under the MIT License. See the LICENSE file for more details.

## Contributing

Contributions are welcome! Please fork the repository and submit a pull request for any improvements or bug fixes.

## Acknowledgments

- This project is inspired by the Maker Community and utilizes open-source libraries for BLE HID functionality.
