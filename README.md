# Button Box

A DIY sim racing button box — a PlatformIO/Arduino project that shows up to the PC as a plain USB gamepad, no special drivers required.

> Status: early idea, not fleshed out yet. This repo holds the working prototype firmware and CAD files so far.

## What's here

- **`src/buttonbox.ino`** — firmware for the button box. Drives a 4×8 [Adafruit NeoTrellis](https://www.adafruit.com/product/3954) key matrix (32 illuminated buttons) plus 4 rotary encoders with debounced push-switches, and exposes everything as HID gamepad buttons via the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary). Buttons are grouped and color-coded by function (in-car, pit stop, chat, seat, chief, box control), with a proper encoder state machine (full-detent rotation detection) and debounced button/encoder reads.
- **`3d print/`** — STEP files for the enclosure: back plate, face plate, mount face, and a Neotalis-specific backplate.

The companion [Vantage Wheel](https://github.com/AwsmOli/vantage-wheel) wheel base sketch used to live in this repo but now has its own.

## Hardware

- Adafruit NeoTrellis 4×4 boards (two, chained over I2C) for the illuminated button matrix
- 4 rotary encoders with integrated push-button switches
- SparkFun Pro Micro (ATmega32U4) running the HID joystick stack
- 3D printed enclosure (PLA), designed in the included STEP files

## Building

```bash
pio run              # build
pio run --target upload
```

Requires the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary) available via `lib_extra_dirs` (see `platformio.ini`).

## Status

Prototype firmware and enclosure design exist, but the project isn't fully built, wired, or documented yet. No build guide, wiring diagram, or full BOM yet — that's the next step.

## License

MIT
