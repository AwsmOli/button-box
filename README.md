# Button Box

A DIY sim racing button box — a PlatformIO/Arduino project that shows up to the PC as a plain USB gamepad, no special drivers required.

> Status: done, built, and in daily use.

## What's here

- **`src/buttonbox.ino`** — firmware for the button box. Drives a 4×8 [Adafruit NeoTrellis](https://www.adafruit.com/product/3954) key matrix (32 illuminated buttons) plus 4 rotary encoders with debounced push-switches, and exposes everything as HID gamepad buttons via the [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary). Buttons are grouped and color-coded by function (in-car, pit stop, chat, seat, chief, box control), with a proper encoder state machine (full-detent rotation detection) and debounced button/encoder reads. Also speaks enough of [SimHub](https://www.simhubdash.com/)'s Arduino protocol to be driven as an RGB matrix device — see [SimHub Integration](#simhub-integration).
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
| Encoder 1 — CLK / DT / SW | 15 / 0 / 1 |
| Encoder 2 — CLK / DT / SW | 4 / 5 / 6 |
| Encoder 3 — CLK / DT / SW | 7 / 8 / 9 |
| Encoder 4 — CLK / DT / SW | 14 / 16 / 10 |
| On/off switch | in-line with the +5V rail feeding the NeoTrellis boards + encoders |

Pins are defined at the top of `src/buttonbox.ino` (`encoder_clk_pins`, `encoder_dt_pins`, `encoder_btn_pins`, `SW_1`–`SW_4`) if they need to change for a different wiring layout. Every GPIO pin broken out on the Pro Micro's header is already used above, so there was no free pin left to read an on/off switch directly.

NeoPixel brightness (0–255) is set via `NEOTRELLIS_BRIGHTNESS` near the top of the sketch.

### On/off switch

The switch is spliced into the +5V rail that feeds the two NeoTrellis boards and the rotary encoders' pull-up resistors, in place of one of the jumpers that normally ties that rail to the Pro Micro's `VCC` pin. The Pro Micro itself stays powered over USB and keeps running the whole time — this switch only cuts power to what's on that rail, it doesn't reset or power off the board.

Since there's no free GPIO to read the switch position directly, the firmware detects the outage indirectly: every `loop()` it probes both NeoTrellis boards on I2C (`trellisI2CPresent()`), debounced over a few consecutive reads. When they stop responding it treats the box as "off" — releases any trellis/encoder joystick buttons that were held, and stops calling `trellis.read()`/`readEncoders()` (the encoders' `CLK`/`DT` lines float with no power to their pull-ups, so polling them while unpowered can otherwise register phantom rotation). When the boards start responding again it calls `initTrellis()` to reinitialize them from scratch (the seesaw chips forget their colors/key activation/brightness when they lose power) and resets encoder state for a clean read. `Wire.setWireTimeout()` is set at boot so that if the I2C bus locks up mid-transaction when a board loses power, it aborts and resets after 25ms instead of hanging the whole sketch.

The panel buttons (SW1–4) are unaffected by this switch and keep sending input the whole time, since they're wired straight to the Pro Micro with their own internal pull-ups and never needed this VCC rail.

## SimHub Integration

The box registers with [SimHub](https://www.simhubdash.com/) as a native Arduino device with an "8×8 WS2812B RGB Matrix" feature, so SimHub can drive per-key LED colors (e.g. blink a key when ABS is active, dim everything at night) entirely independently of the button/encoder/HID code — SimHub owns the LEDs, our own code keeps handling every input.

**Setup:** SimHub → Devices → Arduino → let it auto-detect the box on its COM port, then use the LED Editor to design the matrix. Two things to know:

- SimHub's canvas is a fixed 8×8 grid it doesn't let you resize, but this board only has 32 physical LEDs (4×8). Only SimHub's **rows 4–7** are live — design using those; rows 0–3 have no effect.
- If the layout looks mirrored or rotated on the box, use SimHub's own device rotation setting (0/90/180/270°) rather than expecting firmware changes — the exact row/column transform is documented above `simhubApplyMatrixPixel()` in `src/buttonbox.ino`, worked out empirically since SimHub doesn't publish the wire protocol.

**How it works:** SimHub doesn't publish protocol docs, so this was reverse-engineered from the actual source of a SimHub-generated reference sketch (their Standard Device Firmware Builder: `ArqSerial.h`, `SHCommands.h`, `SHRGBLedsBase.h`) rather than guessed — a non-blocking reimplementation of their transport (CRC8-checked ARQ packets) and command set (Hello/Features/DeviceName/UniqueId/MCUType, and `RGBMatrixData` for the actual pixel pushes), running byte-at-a-time inside `loop()` so it never stalls button/encoder polling. If SimHub goes quiet for 5s (closed/disconnected) the box falls back to its own static default colors.

Since this shares the same USB-serial connection as the firmware's debug prints, and SimHub's protocol is binary, `DEBUG_SERIAL` in `src/buttonbox.ino` defaults to `0` — flip it to `1` only for standalone serial-monitor debugging without SimHub connected, since stray debug text would otherwise corrupt SimHub's packet framing.

## Design Files

- [CAD model (Onshape)](https://cad.onshape.com/documents/05c8dea166e61a5bd338e681/w/9b249b2661dc7c3190149073/e/6085fb5984376436df2593fb) — the enclosure

## License

MIT
