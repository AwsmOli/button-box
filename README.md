# Button Box

A DIY sim racing button box — an Arduino-based control panel that shows up to the PC as a plain USB gamepad, no special drivers required.

> Status: early idea, not fleshed out yet. This repo holds the working prototype code and CAD files so far.

## What's here

- **`code/buttonbox/buttonbox.ino`** — firmware for the button box itself. Drives a 4×8 [Adafruit NeoTrellis](https://www.adafruit.com/product/3954) key matrix (32 illuminated buttons) plus 4 rotary encoders with push-switches, and exposes everything as HID gamepad buttons via the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary). Buttons are grouped and color-coded by function (in-car, pit stop, chat, seat, chief, box control).
- **`code/vantage_wheel.ino`** — an early ESP32-S3 sketch for the companion [Vantage Wheel](../Vantage%20Wheel) project, using USB host mode to read a physical keyboard and re-emit it as a USB HID keyboard device.
- **`3d print/`** — STEP files for the enclosure: back plate, face plate, mount face, and a Neotalis-specific backplate.
- **`ArduinoJoystickLibrary-master.zip`** — vendored copy of the joystick library dependency.

## Hardware

- Adafruit NeoTrellis 4×4 boards (two, chained over I2C) for the illuminated button matrix
- 4 rotary encoders with integrated push-button switches
- Arduino/ESP32-class microcontroller running the HID joystick stack
- 3D printed enclosure (PLA), designed in the included STEP files

## Status

Prototype firmware and enclosure design exist, but the project isn't fully built, wired, or documented yet. No build guide, wiring diagram, or full BOM yet — that's the next step.

## License

MIT
