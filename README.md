# Button Box

A DIY sim racing button box — a PlatformIO/Arduino project that shows up to the PC as a plain USB gamepad, no special drivers required.

> Status: prototype firmware and enclosure CAD exist and work. The project isn't fully built, wired, or documented yet — no build guide, wiring diagram, or full BOM.

## What's here

- **`src/buttonbox.ino`** — firmware for the button box. Drives a 4×8 [Adafruit NeoTrellis](https://www.adafruit.com/product/3954) key matrix (32 illuminated buttons) plus 4 rotary encoders with debounced push-switches, and exposes everything as HID gamepad buttons via the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary). Buttons are grouped and color-coded by function (in-car, pit stop, chat, seat, chief, box control), with a proper encoder state machine (full-detent rotation detection) and debounced button/encoder reads.
- **`3d print/`** — STEP files for the enclosure: back plate, face plate, mount face, and a Neotalis-specific backplate.

An earlier draft of the [Vantage Wheel](https://github.com/AwsmOli/vantage-wheel) sketch used to live in this repo; it's now split out into its own independent project.

## Hardware

- Adafruit NeoTrellis 4×4 boards (two, chained over I2C) for the illuminated button matrix
- 4 rotary encoders with integrated push-button switches
- SparkFun Pro Micro (ATmega32U4) running the HID joystick stack
- 3D printed enclosure (PLA), designed in the included STEP files

## Building & Flashing

Requires [PlatformIO](https://platformio.org/) (CLI or the VS Code extension) and the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary) installed under `~/Documents/Arduino/libraries` (referenced via `lib_extra_dirs` in `platformio.ini`).

```bash
pio run                    # build
pio run --target upload    # flash over USB
pio device monitor -b 9600 # serial monitor (button/encoder debug prints)
```

The board target is `sparkfun_promicro16` (SparkFun Pro Micro, ATmega32U4) — see `platformio.ini`.

### Pin Configuration

| Signal | Pins |
|---|---|
| NeoTrellis (I2C) | SDA/SCL, board default — left board `0x2E`, right board `0x2F` |
| Panel buttons (SW 1–4) | 18, 19, 20, 21 (`INPUT_PULLUP`) |
| Encoder 1 — CLK / DT / SW | 15 / 1 / 0 |
| Encoder 2 — CLK / DT / SW | 4 / 5 / 6 |
| Encoder 3 — CLK / DT / SW | 7 / 8 / 9 |
| Encoder 4 — CLK / DT / SW | 14 / 16 / 10 |

Pins are defined at the top of `src/buttonbox.ino` (`encoder_clk_pins`, `encoder_dt_pins`, `encoder_btn_pins`, `SW_1`–`SW_4`) if they need to change for a different wiring layout.

## Design Files

- [CAD model (Onshape)](https://cad.onshape.com/documents/05c8dea166e61a5bd338e681/w/9b249b2661dc7c3190149073/e/6085fb5984376436df2593fb) — the enclosure, in progress

## License

MIT
