/* This example shows basic usage of the
MultiTrellis object controlling an array of
NeoTrellis boards

As is this example shows use of two NeoTrellis boards
connected together with the leftmost board having the
default I2C address of 0x2E, and the rightmost board
having the address of 0x2F (the A0 jumper is soldered)
*/
#include <Wire.h>
#include <Joystick.h>

#include "Adafruit_NeoTrellis.h"

#define Y_DIM 4 //number of rows of key
#define X_DIM 8 //number of columns of keys

#define TRELLIS_BUTTON_COUNT (Y_DIM * X_DIM)

#define NUM_ENCODERS 4

// NeoPixel brightness, 0-255 (255 = full)
#define NEOTRELLIS_BRIGHTNESS 64

#define NEOTRELLIS_ADDR_1 0x2E
#define NEOTRELLIS_ADDR_2 0x2F

// Debug logging over Serial. MUST stay 0 whenever SimHub is connected: its
// protocol (below) is binary and shares this same USB-serial connection, and
// stray debug text would corrupt its packet framing/CRC. Flip to 1 only for
// standalone testing without SimHub attached.
#define DEBUG_SERIAL 0
#if DEBUG_SERIAL
  #define DBG_PRINT(...) Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)
  #define DBG_PRINTLN(...)
#endif

// Encoder pin definitions (avoid GPIO 15, 16, 19, 20)
// Strapping Pins: 0, 3, 46, 45
const int encoder_btn_pins[5] = {1,   6, 9, 10}; // SW (button) pins
const int encoder_dt_pins[5]  = {0,   5,  8, 16};      // DT pins
const int encoder_clk_pins[5] = {15,  4,  7, 14};      // CLK pins

// Encoder state tracking
struct EncoderState {
  int last_clk;
  int last_dt;
  int last_btn;
  bool rotation_detected;              // True when rotation is in progress
  int pending_direction;               // Direction waiting to be reported: 1=CW, -1=CCW, 0=none
  unsigned long last_change_time;
  unsigned long last_btn_time;
  unsigned long rotation_clear_time;  // Time to clear rotation button
  int active_rotation_button;         // Which rotation button is active (-1 = none)
  const unsigned long debounce_ms = 5;       // Debounce time for state changes
  const unsigned long btn_debounce_ms = 50; // Debounce time for button
  const unsigned long rotation_pulse_ms = 50; // How long rotation buttons stay active
};

EncoderState encoder_states[NUM_ENCODERS];

// Gamepad button state: 32-bit for buttons
// uint32_t gamepad_buttons = 0;

int SW_1 = 18;
int SW_2 = 19;
int SW_3 = 20;
int SW_4 = 21;

int buttonPins[] = {SW_1, SW_2, SW_3, SW_4};
int buttonCount = 4;
int buttonStates[4] = {HIGH, HIGH, HIGH, HIGH}; // Track previous button states
unsigned long buttonLastChangeTimes[4] = {0, 0, 0, 0}; // Track last change time for debouncing
const unsigned long buttonDebounceMs = 500; // 500ms debounce time

// On/off switch cuts the +5V rail feeding the NeoTrellis boards and the
// encoders' pull-ups (the Pro Micro itself stays powered over USB and keeps
// running). There's no free GPIO left to read the switch directly, so
// instead the code detects the outage indirectly: it probes the NeoTrellis
// boards on I2C every loop (trellisI2CPresent()) and reacts to them going
// missing/coming back (see loop(), initTrellis(), releaseTrellisAndEncoderButtons()).
// Note the panel buttons (SW1-4) are unaffected by this switch and keep
// working, since they only need GND, not this VCC rail.

int inCarButtons[] = {
  4, 5, 12, 13, 20, 21
};
int chatButtons[] = {
  0,1,2,3,28,29,30,31
};
int bbControlButtons[] = {
  8,9,16,17,24
};
int pitStopButtons[] = {
  6,7,14,15,22,23
};
int seatButtons[] = {
  10,11,18,19,26,27
};
int chiefButtons[] = {
  25
};


// Create the Joystick
Joystick_ Joystick(0x3, JOYSTICK_TYPE_GAMEPAD, TRELLIS_BUTTON_COUNT + 4 + (NUM_ENCODERS * 3), 0, 0, false, false, false, false, false, false, false, false, false, false);

//create a matrix of trellis panels
Adafruit_NeoTrellis t_array[Y_DIM/4][X_DIM/4] = {
  
  { Adafruit_NeoTrellis(0x2E), Adafruit_NeoTrellis(0x2F) }
  
};

/*
If you were using a 2x2 array of NeoTrellis boards, the above lines would be:

#define Y_DIM 8 //number of rows of key
#define X_DIM 8 //number of columns of keys

//create a matrix of trellis panels
Adafruit_NeoTrellis t_array[Y_DIM/4][X_DIM/4] = {
  
  { Adafruit_NeoTrellis(0x2E), Adafruit_NeoTrellis(0x2F) },

  { Adafruit_NeoTrellis(LOWER_LEFT_I2C_ADDR), Adafruit_NeoTrellis(LOWER_RIGHT_I2C_ADDR) }
  
};
*/

//pass this matrix to the multitrellis object
Adafruit_MultiTrellis trellis((Adafruit_NeoTrellis *)t_array, Y_DIM/4, X_DIM/4);

// Input a value 0 to 255 to get a color value.
// The colors are a transition r - g - b - back to r.
uint32_t Wheel(byte WheelPos) {
  if(WheelPos < 85) {
   return seesaw_NeoPixel::Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  } else if(WheelPos < 170) {
   WheelPos -= 85;
   return seesaw_NeoPixel::Color(255 - WheelPos * 3, 0, WheelPos * 3);
  } else {
   WheelPos -= 170;
   return seesaw_NeoPixel::Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  return 0;
}

//define a callback for key presses
TrellisCallback blink(keyEvent evt){
  
  if(evt.bit.EDGE == SEESAW_KEYPAD_EDGE_RISING) {
    // trellis.setPixelColor(evt.bit.NUM, Wheel(map(evt.bit.NUM, 0, X_DIM*Y_DIM, 0, 255))); //on rising
    DBG_PRINT("Button "); DBG_PRINT(evt.bit.NUM); DBG_PRINTLN(": PRESSED");
    Joystick.setButton(evt.bit.NUM, HIGH);
  }

  else if(evt.bit.EDGE == SEESAW_KEYPAD_EDGE_FALLING) {
    // trellis.setPixelColor(evt.bit.NUM, 0x111111); //off falling
    DBG_PRINT("Button "); DBG_PRINT(evt.bit.NUM); DBG_PRINTLN(": RELEASED");
    Joystick.setButton(evt.bit.NUM, LOW);
  }

  trellis.show();
  return 0;
}

// Whether the NeoTrellis boards currently ACK on I2C. Used to detect the
// on/off switch cutting their power rail (see comment above buttonDebounceMs).
bool trellisPowered = true;
int trellisPresenceStreak = 0;
const int TRELLIS_PRESENCE_DEBOUNCE = 5; // consecutive agreeing reads before acting

// ============================================================================
// SimHub RGB Matrix integration
// ============================================================================
// Implements enough of SimHub's "Standard Serial Protocol" for this device to
// be recognized as an 8x8 WS2812B RGB Matrix (SimHub -> Devices -> add
// Arduino; auto-detected on the same USB-serial port used for programming).
// This was reverse-engineered from a SimHub-generated reference sketch's
// actual source (ArqSerial.h / SHCommands.h / SHRGBLedsBase.h), not guessed.
//
// SimHub's matrix is fixed at 8x8 (64 cells, row-major), but our board only
// has 32 physical LEDs (4x8), so only SimHub's rows 4-7 are live - see
// simhubApplyMatrixPixel() for the exact transform (determined empirically
// by testing individual cells against the real hardware).
//
// Runs fully non-blocking, a few bytes at a time, interleaved with our own
// loop() - unlike SimHub's own reference firmware, which blocks for up to
// 400ms per read. This keeps button/encoder polling responsive no matter
// what SimHub is doing on the wire.
//
// Once SimHub has been actively sending data, it "owns" the LEDs; if it goes
// quiet for 5s (closed/disconnected), we fall back to our own static default
// colors (applyDefaultColors()) so the box doesn't just go dark.

#define SIMHUB_DEVICE_NAME "Buttonbox"
#define SIMHUB_UNIQUE_ID "b7e2f9a0-4c1d-4e2a-9b3a-8f2b6c1d0a77" // fixed/arbitrary - keep stable across reflashes
#define SIMHUB_MATRIX_CELLS 64   // SimHub's fixed 8x8 grid
#define SIMHUB_IDLE_TIMEOUT_MS 5000

const uint8_t simhubCrc8Table[256] PROGMEM = {
  0,213,127,170,254,43,129,84,41,252,86,131,215,2,168,125,82,135,45,248,172,121,211,6,123,174,4,209,133,80,250,47,
  164,113,219,14,90,143,37,240,141,88,242,39,115,166,12,217,246,35,137,92,8,221,119,162,223,10,160,117,33,244,94,139,
  157,72,226,55,99,182,28,201,180,97,203,30,74,159,53,224,207,26,176,101,49,228,78,155,230,51,153,76,24,205,103,178,
  57,236,70,147,199,18,184,109,16,197,111,186,238,59,145,68,107,190,20,193,149,64,234,63,66,151,61,232,188,105,195,22,
  239,58,144,69,17,196,110,187,198,19,185,108,56,237,71,146,189,104,194,23,67,150,60,233,148,65,235,62,106,191,21,192,
  75,158,52,225,181,96,202,31,98,183,29,200,156,73,227,54,25,204,102,179,231,50,152,77,48,229,79,154,206,27,177,100,
  114,167,13,216,140,89,243,38,91,142,36,241,165,112,218,15,32,245,95,138,222,11,161,116,9,220,118,163,247,34,136,93,
  214,3,169,124,40,253,87,130,255,42,128,85,1,212,126,171,132,81,251,46,122,175,5,208,173,120,210,7,83,134,44,249
};

uint8_t simhubCrc8(uint8_t crc, uint8_t value) {
  return pgm_read_byte(&simhubCrc8Table[crc ^ value]);
}

// ---- Reliable-transport (ARQ) receive layer: 0x01 0x01 packetId length payload[length] crc8 ----
enum SimHubArqState { ARQ_WAIT_H1, ARQ_WAIT_H2, ARQ_WAIT_PACKETID, ARQ_WAIT_LENGTH, ARQ_READ_PAYLOAD, ARQ_WAIT_CRC };
SimHubArqState simhubArqState = ARQ_WAIT_H1;
uint8_t simhubArqPacketId = 0;
uint8_t simhubArqLength = 0;
uint8_t simhubArqPayload[32];
uint8_t simhubArqPayloadPos = 0;
int simhubLastValidPacket = 255;
unsigned long simhubLastActivity = 0;
bool simhubActive = false;

// Reassembled application-layer byte stream, drained by the command layer below.
uint8_t simhubRxBuf[48];
uint8_t simhubRxHead = 0, simhubRxTail = 0;

void simhubRxPush(uint8_t b) {
  uint8_t next = (simhubRxHead + 1) % sizeof(simhubRxBuf);
  if (next == simhubRxTail) return; // full: drop rather than corrupt state
  simhubRxBuf[simhubRxHead] = b;
  simhubRxHead = next;
}
uint8_t simhubRxAvailable() {
  return (simhubRxHead + sizeof(simhubRxBuf) - simhubRxTail) % sizeof(simhubRxBuf);
}
uint8_t simhubRxPop() {
  uint8_t b = simhubRxBuf[simhubRxTail];
  simhubRxTail = (simhubRxTail + 1) % sizeof(simhubRxBuf);
  return b;
}

// Pumps whatever raw serial bytes are currently available through the ARQ
// packet state machine and ACKs/NACKs as needed. Never blocks.
void simhubArqPoll() {
  while (Serial.available() > 0) {
    uint8_t b = Serial.read();
    switch (simhubArqState) {
      case ARQ_WAIT_H1:
        if (b == 0x01) simhubArqState = ARQ_WAIT_H2;
        break;
      case ARQ_WAIT_H2:
        simhubArqState = (b == 0x01) ? ARQ_WAIT_PACKETID : ARQ_WAIT_H1;
        break;
      case ARQ_WAIT_PACKETID:
        simhubArqPacketId = b;
        simhubArqState = ARQ_WAIT_LENGTH;
        break;
      case ARQ_WAIT_LENGTH:
        if (b == 0 || b > 32) {
          simhubArqState = ARQ_WAIT_H1; // malformed, resync on next header
          break;
        }
        simhubArqLength = b;
        simhubArqPayloadPos = 0;
        simhubArqState = ARQ_READ_PAYLOAD;
        break;
      case ARQ_READ_PAYLOAD:
        simhubArqPayload[simhubArqPayloadPos++] = b;
        if (simhubArqPayloadPos >= simhubArqLength) simhubArqState = ARQ_WAIT_CRC;
        break;
      case ARQ_WAIT_CRC: {
        uint8_t crc = 0;
        crc = simhubCrc8(crc, simhubArqPacketId);
        crc = simhubCrc8(crc, simhubArqLength);
        for (uint8_t i = 0; i < simhubArqLength; i++) crc = simhubCrc8(crc, simhubArqPayload[i]);

        if (crc == b) {
          int nextExpected = (simhubLastValidPacket > 127) ? 0 : simhubLastValidPacket + 1;
          if (simhubArqPacketId == nextExpected || simhubArqPacketId == 255) {
            for (uint8_t i = 0; i < simhubArqLength; i++) simhubRxPush(simhubArqPayload[i]);
            simhubLastValidPacket = simhubArqPacketId;
          }
          Serial.write((uint8_t)0x03);
          Serial.write(simhubArqPacketId);
          simhubLastActivity = millis();
          simhubActive = true;
        } else {
          Serial.write((uint8_t)0x04);
          Serial.write((uint8_t)simhubLastValidPacket);
          Serial.write((uint8_t)0x04);
        }
        simhubArqState = ARQ_WAIT_H1;
        break;
      }
    }
  }
}

// ---- Reply helpers (match ArqSerial.h's Write()/Print() wire framing) ----
void simhubWriteByte(uint8_t data) {
  Serial.write((uint8_t)0x08);
  Serial.write(data);
}
void simhubPrint(const char *str) {
  uint8_t len = strlen(str);
  Serial.write((uint8_t)0x06);
  Serial.write(len);
  Serial.write((const uint8_t *)str, len);
  Serial.write((uint8_t)0x20);
}
void simhubPrintLn(const char *str) {
  uint8_t len = strlen(str);
  Serial.write((uint8_t)0x06);
  Serial.write((uint8_t)(len + 1));
  Serial.write((const uint8_t *)str, len);
  Serial.write((uint8_t)'\n');
  Serial.write((uint8_t)0x20);
}

// ---- Command dispatch + RGB matrix pixel apply ----
enum SimHubCmdState {
  CMD_WAIT_HEADER, CMD_WAIT_COMMAND, CMD_HELLO_WAIT_BYTE, CMD_SKIP_ONE_BYTE, CMD_X_WAIT_ACTION,
  CMD_CUSTOM_PROTOCOL_READ,
  CMD_MATRIX_WAIT_MODE, CMD_MATRIX_WAIT_START, CMD_MATRIX_WAIT_COUNT,
  CMD_MATRIX_MODE1_RGB, CMD_MATRIX_MODE2_RGB, CMD_MATRIX_MODE3_RGB
};
SimHubCmdState simhubCmdState = CMD_WAIT_HEADER;
uint8_t simhubMatrixMode, simhubMatrixIndex, simhubMatrixCount, simhubMatrixStart;
bool simhubMatrixDirty = false;
char simhubXAction[16];
uint8_t simhubXActionLen = 0;

// Per-column base key number for physical row 0, left to right - read
// straight off the real button layout (evt.bit.NUM), confirmed against
// physical presses. Adafruit_MultiTrellis does NOT number keys simple
// row-major; each physical row's key is this base plus its row number.
const uint8_t simhubColKeyBase[8] PROGMEM = {24, 16, 8, 0, 28, 20, 12, 4};

// Maps SimHub's linear 0-63 index (row-major over its fixed 8x8 canvas) onto
// our physical trellis key number. Determined empirically: only SimHub rows
// 4-7 have physical LEDs (rows 0-3 are ignored), mapped one-to-one onto our
// 4 physical rows, inverted (SimHub row 7 -> our top row); columns are
// mirrored. Design your SimHub layout using only rows 4-7.
void simhubApplyMatrixPixel(uint8_t simhubIndex, uint8_t r, uint8_t g, uint8_t b) {
  if (!trellisPowered) return;
  uint8_t sRow = simhubIndex / 8;
  uint8_t sCol = simhubIndex % 8;
  if (sRow < 4) return; // SimHub's top 4 rows have no physical LEDs
  uint8_t myRow = 7 - sRow;   // 0-3, inverted
  uint8_t myCol = 7 - sCol;   // 0-7, mirrored

  uint8_t key = pgm_read_byte(&simhubColKeyBase[myCol]) + myRow;
  trellis.setPixelColor(key, seesaw_NeoPixel::Color(r, g, b));
  simhubMatrixDirty = true;
}

void simhubHandleXAction() {
  if (strcmp(simhubXAction, "list") == 0) {
    // SimHub calls this during device detection to discover supported
    // expanded commands - the reference firmware always replies with at
    // least these two, terminated by an empty line, regardless of hardware.
    simhubPrintLn("mcutype");
    simhubPrintLn("keepalive");
    simhubWriteByte((uint8_t)'\n');
  } else if (strcmp(simhubXAction, "mcutype") == 0) {
    simhubWriteByte(0x1E); simhubWriteByte(0x95); simhubWriteByte(0x87); // ATmega32U4 signature bytes
  }
  // "encoderscount"/anything else: encoders+buttons are handled entirely via
  // our own Joystick HID, not SimHub, so no reply (matches how the reference
  // firmware behaves when that feature isn't compiled in).
}

// Consumes whatever's available in the reassembled byte stream and advances
// the command state machine. Only acts once enough bytes for the current
// step are available; otherwise returns untouched to resume next loop().
void simhubCmdPoll() {
  for (;;) {
    switch (simhubCmdState) {
      case CMD_WAIT_HEADER:
        if (simhubRxAvailable() < 1) return;
        if (simhubRxPop() == 0x03) simhubCmdState = CMD_WAIT_COMMAND;
        break;

      case CMD_WAIT_COMMAND: {
        if (simhubRxAvailable() < 1) return;
        char cmd = (char)simhubRxPop();
        switch (cmd) {
          case '1': simhubCmdState = CMD_HELLO_WAIT_BYTE; break;                   // Hello
          case '8': simhubCmdState = CMD_SKIP_ONE_BYTE; break;                     // SetBaudrate: no-op on native USB
          case '0':                                                                // Features - G/N/I/J/P/X are always
            simhubPrint("G"); simhubPrint("N"); simhubPrint("I"); simhubPrint("J"); // advertised by the reference
            simhubPrint("P"); simhubPrint("X"); simhubPrint("R"); simhubPrint("\n"); // firmware regardless of hardware
            simhubCmdState = CMD_WAIT_HEADER;
            break;
          case 'N': simhubPrint(SIMHUB_DEVICE_NAME); simhubPrint("\n"); simhubCmdState = CMD_WAIT_HEADER; break;
          case 'I': simhubPrint(SIMHUB_UNIQUE_ID); simhubPrint("\n"); simhubCmdState = CMD_WAIT_HEADER; break;
          case 'J': simhubWriteByte(0); simhubCmdState = CMD_WAIT_HEADER; break;   // buttons: handled via our own HID
          case '2': simhubWriteByte(0); simhubCmdState = CMD_WAIT_HEADER; break;   // TM1638 count
          case 'B': simhubWriteByte(0); simhubCmdState = CMD_WAIT_HEADER; break;   // simple modules count
          case '4': simhubWriteByte(0); simhubCmdState = CMD_WAIT_HEADER; break;   // plain WS2812B strip count
          case 'A': simhubWriteByte(0x03); simhubCmdState = CMD_WAIT_HEADER; break;// keepalive ack
          case 'G': simhubCmdState = CMD_SKIP_ONE_BYTE; break;                     // gear char: no display hardware, discard
          case 'P': simhubCmdState = CMD_CUSTOM_PROTOCOL_READ; break;              // custom protocol: unused, drain + ack
          case 'R': simhubCmdState = CMD_MATRIX_WAIT_MODE; break;                  // RGB matrix data
          case 'X': simhubXActionLen = 0; simhubCmdState = CMD_X_WAIT_ACTION; break;
          default: simhubCmdState = CMD_WAIT_HEADER; break; // unsupported, ignore
        }
        break;
      }

      case CMD_HELLO_WAIT_BYTE:
        if (simhubRxAvailable() < 1) return;
        simhubRxPop(); // discard version-check byte SimHub sends
        simhubWriteByte('j');
        simhubCmdState = CMD_WAIT_HEADER;
        break;

      case CMD_SKIP_ONE_BYTE:
        if (simhubRxAvailable() < 1) return;
        simhubRxPop();
        simhubCmdState = CMD_WAIT_HEADER;
        break;

      case CMD_CUSTOM_PROTOCOL_READ:
        if (simhubRxAvailable() < 1) return;
        if (simhubRxPop() == '\n') {
          simhubWriteByte(0x15);
          simhubCmdState = CMD_WAIT_HEADER;
        }
        // otherwise discard and keep reading until the terminator
        break;

      case CMD_X_WAIT_ACTION: {
        if (simhubRxAvailable() < 1) return;
        uint8_t b = simhubRxPop();
        if (b == ' ' || b == '\n' || simhubXActionLen >= sizeof(simhubXAction) - 1) {
          simhubXAction[simhubXActionLen] = 0;
          simhubHandleXAction();
          simhubCmdState = CMD_WAIT_HEADER;
        } else {
          simhubXAction[simhubXActionLen++] = (char)b;
        }
        break;
      }

      case CMD_MATRIX_WAIT_MODE: {
        if (simhubRxAvailable() < 1) return;
        uint8_t mode = simhubRxPop();
        if (mode == 0) {
          if (simhubMatrixDirty) { trellis.show(); simhubMatrixDirty = false; }
          simhubWriteByte(0x15);
          simhubCmdState = CMD_WAIT_HEADER;
        } else if (mode == 1) {
          simhubMatrixIndex = 0;
          simhubMatrixCount = SIMHUB_MATRIX_CELLS;
          simhubCmdState = CMD_MATRIX_MODE1_RGB;
        } else if (mode == 2 || mode == 3) {
          simhubMatrixMode = mode;
          simhubCmdState = CMD_MATRIX_WAIT_START;
        } else {
          simhubCmdState = CMD_WAIT_HEADER; // unexpected, resync
        }
        break;
      }

      case CMD_MATRIX_WAIT_START:
        if (simhubRxAvailable() < 1) return;
        simhubMatrixStart = simhubRxPop();
        simhubCmdState = CMD_MATRIX_WAIT_COUNT;
        break;

      case CMD_MATRIX_WAIT_COUNT:
        if (simhubRxAvailable() < 1) return;
        simhubMatrixCount = simhubRxPop();
        simhubMatrixIndex = 0;
        simhubCmdState = (simhubMatrixMode == 2) ? CMD_MATRIX_MODE2_RGB : CMD_MATRIX_MODE3_RGB;
        break;

      case CMD_MATRIX_MODE1_RGB:
        if (simhubMatrixIndex >= simhubMatrixCount) { simhubCmdState = CMD_MATRIX_WAIT_MODE; break; }
        if (simhubRxAvailable() < 3) return;
        {
          uint8_t r = simhubRxPop(), g = simhubRxPop(), b = simhubRxPop();
          simhubApplyMatrixPixel(simhubMatrixIndex, r, g, b);
          simhubMatrixIndex++;
        }
        break;

      case CMD_MATRIX_MODE2_RGB:
        if (simhubMatrixIndex >= simhubMatrixCount) { simhubCmdState = CMD_MATRIX_WAIT_MODE; break; }
        if (simhubRxAvailable() < 3) return;
        {
          uint8_t r = simhubRxPop(), g = simhubRxPop(), b = simhubRxPop();
          simhubApplyMatrixPixel(simhubMatrixStart + simhubMatrixIndex, r, g, b);
          simhubMatrixIndex++;
        }
        break;

      case CMD_MATRIX_MODE3_RGB:
        if (simhubRxAvailable() < 3) return;
        {
          uint8_t r = simhubRxPop(), g = simhubRxPop(), b = simhubRxPop();
          for (uint8_t j = 0; j < simhubMatrixCount; j++) {
            simhubApplyMatrixPixel(simhubMatrixStart + j, r, g, b);
          }
        }
        simhubCmdState = CMD_MATRIX_WAIT_MODE;
        break;
    }
  }
}

// Falls back to our own default colors, and resyncs the protocol state, if
// SimHub goes quiet for a while (closed/disconnected) - mirrors the 5s
// shutdown-detection threshold in SimHub's own reference firmware.
void simhubIdleWatchdog() {
  if (simhubActive && (millis() - simhubLastActivity > SIMHUB_IDLE_TIMEOUT_MS)) {
    simhubActive = false;
    simhubCmdState = CMD_WAIT_HEADER;
    simhubRxHead = simhubRxTail = 0;
    if (trellisPowered) applyDefaultColors();
  }
}

void setup() {
  Joystick.begin();
  setupButtons();
  setupEncoders();
  Serial.begin(9600);
  //while(!Serial) delay(1);

  // If the I2C bus locks up (e.g. a NeoTrellis board loses power mid-transaction),
  // this aborts the stuck transaction after 25ms instead of hanging forever.
  Wire.setWireTimeout(25000, true);

  if (!initTrellis()) {
    DBG_PRINTLN("failed to begin trellis");
    while(1) delay(1);
  }
}
int c = 0;

void setTrellisColors(int buttons[], int size, uint32_t color) {
   for(int i = 0; i < size; i++) {
    DBG_PRINT(buttons[i]);
    DBG_PRINT(" : ");
    DBG_PRINTLN(color);
    trellis.setPixelColor(buttons[i], Wheel(map(c++, 0, X_DIM*Y_DIM, 0, 255))); //addressed with x,y
  }
}

// Paints our own default rainbow/group colors (the ones this box has always
// shipped with). Used at boot, and as a fallback whenever SimHub isn't
// actively driving the LEDs (see simhubIdleWatchdog()), so the box doesn't
// just go dark without SimHub running.
void applyDefaultColors() {
  c = 0;
  for(int i=0; i<Y_DIM*X_DIM; i++){
      trellis.setPixelColor(i, Wheel(map(i, 0, TRELLIS_BUTTON_COUNT, 0, 255))); //addressed with keynum
  }

  setTrellisColors(inCarButtons, 6, 0x22FF22);
  setTrellisColors(pitStopButtons, 6, 0x2222FF);
  setTrellisColors(chatButtons, 8, 0xFF2222);
  setTrellisColors(bbControlButtons, 5, 0xFF22FF);
  setTrellisColors(seatButtons, 6, 0xFFFF22);
  setTrellisColors(chiefButtons, 1, 0x22FFFF);

  trellis.show(); //show all LEDs
}

// (Re)initializes the NeoTrellis boards: begins the I2C connection, sets
// brightness, activates/colors every key. Used at boot and again whenever
// the boards come back after losing power, since they forget all of this
// state (colors, key activation, brightness) when unpowered.
bool initTrellis() {
  if (!trellis.begin()) {
    return false;
  }

  for (int y = 0; y < Y_DIM/4; y++) {
    for (int x = 0; x < X_DIM/4; x++) {
      t_array[y][x].pixels.setBrightness(NEOTRELLIS_BRIGHTNESS);
    }
  }

  /* the array can be addressed as x,y or with the key number */
  for(int i=0; i<Y_DIM*X_DIM; i++){
      trellis.activateKey(i, SEESAW_KEYPAD_EDGE_RISING, true);
      trellis.activateKey(i, SEESAW_KEYPAD_EDGE_FALLING, true);
      trellis.registerCallback(i, blink);
      delay(10);
  }

  applyDefaultColors();
  return true;
}

// Quick, safe I2C probe (address + ACK, no data phase) for whether both
// NeoTrellis boards are currently powered and responding.
bool trellisI2CPresent() {
  Wire.beginTransmission(NEOTRELLIS_ADDR_1);
  bool present = (Wire.endTransmission() == 0);
  Wire.beginTransmission(NEOTRELLIS_ADDR_2);
  present = present && (Wire.endTransmission() == 0);
  return present;
}

// Releases every trellis-key and encoder-mapped joystick button, so a press
// that was in progress when power dropped doesn't get stuck held down.
void releaseTrellisAndEncoderButtons() {
  for (int i = 0; i < TRELLIS_BUTTON_COUNT; i++) {
    Joystick.setButton(i, LOW);
  }

  int encoderButtonsStart = TRELLIS_BUTTON_COUNT + buttonCount;
  for (int i = 0; i < NUM_ENCODERS * 3; i++) {
    Joystick.setButton(encoderButtonsStart + i, LOW);
  }

  for (int i = 0; i < NUM_ENCODERS; i++) {
    encoder_states[i].active_rotation_button = -1;
  }
}

void loop() {
  simhubArqPoll();
  simhubCmdPoll();
  simhubIdleWatchdog();

  bool present = trellisI2CPresent();

  if (present == trellisPowered) {
    trellisPresenceStreak = 0;
  } else if (++trellisPresenceStreak >= TRELLIS_PRESENCE_DEBOUNCE) {
    trellisPresenceStreak = 0;
    if (present) {
      DBG_PRINTLN("NeoTrellis power restored, reinitializing");
      setupEncoders(); // CLK/DT/SW were floating while unpowered; get a clean read
      trellisPowered = initTrellis();
    } else {
      DBG_PRINTLN("NeoTrellis lost power");
      trellisPowered = false;
      releaseTrellisAndEncoderButtons();
    }
  }

  if (trellisPowered) {
    trellis.read();
    readEncoders();
  }

  readButtons();
}

void setupButtons() {
  for (byte i = 0; i < buttonCount; i = i + 1) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }
}

void setupEncoders() {
  // Initialize encoder pins
  for (int i = 0; i < NUM_ENCODERS; i++) {
    // Configure input pins
    // CLK/DT use no pull resistors (encoder has pull-ups), but SW needs pull-up
    pinMode(encoder_clk_pins[i], INPUT);
    pinMode(encoder_dt_pins[i], INPUT);
    pinMode(encoder_btn_pins[i], INPUT_PULLUP);  // SW pin needs pull-up
    
    encoder_states[i].last_clk = digitalRead(encoder_clk_pins[i]);
    encoder_states[i].last_dt = digitalRead(encoder_dt_pins[i]);
    encoder_states[i].last_btn = digitalRead(encoder_btn_pins[i]);
    encoder_states[i].rotation_detected = false;
    encoder_states[i].pending_direction = 0;
    encoder_states[i].last_change_time = 0;
    encoder_states[i].last_btn_time = 0;
    encoder_states[i].rotation_clear_time = 0;
    encoder_states[i].active_rotation_button = -1;
  }
}

void readButtons() {
  unsigned long current_time = millis();
  for (byte i = 0; i < buttonCount; i = i + 1) {
      int state = digitalRead(buttonPins[i]);
      if(state != buttonStates[i] && (current_time - buttonLastChangeTimes[i]) > buttonDebounceMs) {
        buttonStates[i] = state;
        buttonLastChangeTimes[i] = current_time;
        if(state == LOW) {
          DBG_PRINT("Button "); DBG_PRINT(i); DBG_PRINTLN(": PRESSED");
          Joystick.setButton(i + TRELLIS_BUTTON_COUNT, HIGH);
        } else {
          DBG_PRINT("Button "); DBG_PRINT(i); DBG_PRINTLN(": RELEASED");
          Joystick.setButton(i + TRELLIS_BUTTON_COUNT, LOW);
        }
      }
  }
}

void readEncoders() {
  for (int i = 0; i < NUM_ENCODERS; i++) {
    int clk_state = digitalRead(encoder_clk_pins[i]);
    int dt_state = digitalRead(encoder_dt_pins[i]);
    int btn_state = digitalRead(encoder_btn_pins[i]);
    unsigned long current_time = millis();
    
    // Check if we need to clear a rotation button (non-blocking)
    if (encoder_states[i].active_rotation_button >= 0 && 
        current_time >= encoder_states[i].rotation_clear_time) {
      Joystick.setButton(encoder_states[i].active_rotation_button + TRELLIS_BUTTON_COUNT + buttonCount, LOW);
      encoder_states[i].active_rotation_button = -1;
    }
    
    // Encoder state machine: only trigger on complete detent (full click)
    // Detent complete when both CLK and DT return to HIGH after a rotation
    if ((current_time - encoder_states[i].last_change_time) > encoder_states[i].debounce_ms) {
      
      // Detect start of rotation: CLK goes LOW
      if (clk_state == LOW && encoder_states[i].last_clk == HIGH && !encoder_states[i].rotation_detected) {
        // Rotation started - determine direction from DT state
        encoder_states[i].pending_direction = (dt_state == HIGH) ? 1 : -1;
        encoder_states[i].rotation_detected = true;
        encoder_states[i].last_change_time = current_time;
      }
      // Detect end of rotation: both CLK and DT back to HIGH (detent position)
      else if (clk_state == HIGH && dt_state == HIGH && 
               encoder_states[i].rotation_detected && 
               (encoder_states[i].last_clk == LOW || encoder_states[i].last_dt == LOW)) {
        
        // Complete detent reached - trigger button
        int button_cw = (i * 3);       // Clockwise button, offset within the encoder block
        int button_ccw = 1 + (i * 3);  // Counter-clockwise button
        
        // Clear any previous rotation button before setting new one
        if (encoder_states[i].active_rotation_button >= 0) {
          Joystick.setButton(encoder_states[i].active_rotation_button + TRELLIS_BUTTON_COUNT + buttonCount, LOW);
        }
        
        if (encoder_states[i].pending_direction == 1) {
          // Clockwise rotation complete
          Joystick.setButton(button_cw + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
          encoder_states[i].active_rotation_button = button_cw;
          encoder_states[i].rotation_clear_time = current_time + encoder_states[i].rotation_pulse_ms;
          DBG_PRINT("Encoder "); DBG_PRINT(i); DBG_PRINT(": CW (BTN"); DBG_PRINT(button_cw + 1); DBG_PRINTLN(")");
        } else {
          // Counter-clockwise rotation complete
          Joystick.setButton(button_ccw + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
          encoder_states[i].active_rotation_button = button_ccw;
          encoder_states[i].rotation_clear_time = current_time + encoder_states[i].rotation_pulse_ms;
          DBG_PRINT("Encoder "); DBG_PRINT(i); DBG_PRINT(": CCW (BTN"); DBG_PRINT(button_ccw + 1); DBG_PRINTLN(")");
        }
        
        encoder_states[i].rotation_detected = false;
        encoder_states[i].pending_direction = 0;
        encoder_states[i].last_change_time = current_time;
      }
      
      encoder_states[i].last_clk = clk_state;
      encoder_states[i].last_dt = dt_state;
    }
    
    
    if (btn_state != encoder_states[i].last_btn &&
        (current_time - encoder_states[i].last_btn_time) > encoder_states[i].btn_debounce_ms) {
      
      encoder_states[i].last_btn_time = current_time;
      encoder_states[i].last_btn = btn_state;
      
      int button_press = 2 + (i * 3);  // Button press, offset within the encoder block
      
      if (btn_state == LOW) {
        // Button pressed
        Joystick.setButton(button_press + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
        DBG_PRINT("Encoder "); DBG_PRINT(i); DBG_PRINT(": PRESSED (BTN"); DBG_PRINT(button_press + 1); DBG_PRINTLN(")");
      } else {
        // Button released
        Joystick.setButton(button_press + TRELLIS_BUTTON_COUNT + buttonCount, LOW);
        DBG_PRINT("Encoder "); DBG_PRINT(i); DBG_PRINT(": RELEASED (BTN"); DBG_PRINT(button_press + 1); DBG_PRINTLN(")");
      }
    }
  }
}