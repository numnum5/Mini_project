# Client Requirements

- The device should flash the LED at 1 Hz by default.
- The device should flash the LED at 2 Hz following a button press.

## Functional Requirements

- The LED must initially be OFF following a system reset.
- The device must enter the 1 Hz flashing mode following initialisation.
- Pressing the button while the LED is flashing at 1 Hz must transition the device to the 2 Hz flashing mode.
- Pressing the button while the LED is flashing at 2 Hz must transition the device to the 1 Hz flashing mode.
- A single physical button press must result in exactly one transition between flashing modes.
- Pressing the button should reliably transition from one flashing mode to another.

## Hardware Requirements

- Use the STM32F411CEU6 microcontroller.
- Use the onboard user button (KEY), connected to PA0.
- Use only a single LED, connected to PC13.
- Use hardware timers to control the LED flashing frequency.
- Detect button presses through GPIO polling.

## Software Requirements

- Use the C programming language.
- Use Arm CMSIS HAL for register-level peripheral access.
- Keep the source code clean, readable and well documented.

## Development Environment

- Use Visual Studio Code as the primary development environment.
- Use PlatformIO for building and uploading the firmware.

## Deliverables

All project deliverables, including documentation and source code, must be uploaded to the following GitHub repository: [https://github.com/numnum5/Mini_project](https://github.com/numnum5/Mini_project)
