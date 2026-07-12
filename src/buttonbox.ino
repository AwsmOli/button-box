/* This example shows basic usage of the
MultiTrellis object controlling an array of
NeoTrellis boards

As is this example shows use of two NeoTrellis boards
connected together with the leftmost board having the
default I2C address of 0x2E, and the rightmost board
having the address of 0x2F (the A0 jumper is soldered)
*/
#include <Joystick.h>

#include "Adafruit_NeoTrellis.h"

#define Y_DIM 4 //number of rows of key
#define X_DIM 8 //number of columns of keys

#define TRELLIS_BUTTON_COUNT (Y_DIM * X_DIM)

#define NUM_ENCODERS 4

// Encoder pin definitions (avoid GPIO 15, 16, 19, 20)
// Strapping Pins: 0, 3, 46, 45
const int encoder_btn_pins[5] = {0,   6, 9, 10}; // SW (button) pins
const int encoder_dt_pins[5]  = {1,   5,  8, 16};      // DT pins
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
    Serial.print("Button "); Serial.print(evt.bit.NUM); Serial.println(": PRESSED");
    Joystick.setButton(evt.bit.NUM, HIGH);
  }

  else if(evt.bit.EDGE == SEESAW_KEYPAD_EDGE_FALLING) {
    // trellis.setPixelColor(evt.bit.NUM, 0x111111); //off falling
    Serial.print("Button "); Serial.print(evt.bit.NUM); Serial.println(": RELEASED");
    Joystick.setButton(evt.bit.NUM, LOW);
  }

  trellis.show();
  return 0;
}

void setup() {
  Joystick.begin();
  setupButtons();
  setupEncoders();
  Serial.begin(9600);
  //while(!Serial) delay(1);

  if(!trellis.begin()){
    Serial.println("failed to begin trellis");
    while(1) delay(1);
  }


  /* the array can be addressed as x,y or with the key number */
  for(int i=0; i<Y_DIM*X_DIM; i++){
      trellis.setPixelColor(i, Wheel(map(i, 0, TRELLIS_BUTTON_COUNT, 0, 255))); //addressed with keynum
      trellis.activateKey(i, SEESAW_KEYPAD_EDGE_RISING, true);
      trellis.activateKey(i, SEESAW_KEYPAD_EDGE_FALLING, true);
      trellis.registerCallback(i, blink);
      trellis.show();
      delay(10);
  }

  setTrellisColors(inCarButtons, 6, 0x22FF22);
  setTrellisColors(pitStopButtons, 6, 0x2222FF);
  setTrellisColors(chatButtons, 8, 0xFF2222);
  setTrellisColors(bbControlButtons, 5, 0xFF22FF);
  setTrellisColors(seatButtons, 6, 0xFFFF22);
  setTrellisColors(chiefButtons, 1, 0x22FFFF);

  trellis.show(); //show all LEDs

}
int c = 0;

void setTrellisColors(int buttons[], int size, uint32_t color) {
   for(int i = 0; i < size; i++) {
    Serial.print(buttons[i]);
    Serial.print(" : ");
    Serial.println(color);
    trellis.setPixelColor(buttons[i], Wheel(map(c++, 0, X_DIM*Y_DIM, 0, 255))); //addressed with x,y
  }
}

void loop() {
  trellis.read();
  readButtons();
  readEncoders();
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
          Serial.print("Button "); Serial.print(i); Serial.println(": PRESSED");
          Joystick.setButton(i + TRELLIS_BUTTON_COUNT, HIGH);
        } else {
          Serial.print("Button "); Serial.print(i); Serial.println(": RELEASED");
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
        int button_cw = 10 + (i * 3);   // Clockwise button (starting from button 11)
        int button_ccw = 11 + (i * 3);  // Counter-clockwise button
        
        // Clear any previous rotation button before setting new one
        if (encoder_states[i].active_rotation_button >= 0) {
          Joystick.setButton(encoder_states[i].active_rotation_button + TRELLIS_BUTTON_COUNT + buttonCount, LOW);
        }
        
        if (encoder_states[i].pending_direction == 1) {
          // Clockwise rotation complete
          Joystick.setButton(button_cw + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
          encoder_states[i].active_rotation_button = button_cw;
          encoder_states[i].rotation_clear_time = current_time + encoder_states[i].rotation_pulse_ms;
          Serial.print("Encoder "); Serial.print(i); Serial.print(": CW (BTN"); Serial.print(button_cw + 1); Serial.println(")");
        } else {
          // Counter-clockwise rotation complete
          Joystick.setButton(button_ccw + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
          encoder_states[i].active_rotation_button = button_ccw;
          encoder_states[i].rotation_clear_time = current_time + encoder_states[i].rotation_pulse_ms;
          Serial.print("Encoder "); Serial.print(i); Serial.print(": CCW (BTN"); Serial.print(button_ccw + 1); Serial.println(")");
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
      
      int button_press = 12 + (i * 3);  // Button press (starting from button 13)
      
      if (btn_state == LOW) {
        // Button pressed
        Joystick.setButton(button_press + TRELLIS_BUTTON_COUNT + buttonCount, HIGH);
        Serial.print("Encoder "); Serial.print(i); Serial.print(": PRESSED (BTN"); Serial.print(button_press + 1); Serial.println(")");
      } else {
        // Button released
        Joystick.setButton(button_press + TRELLIS_BUTTON_COUNT + buttonCount, LOW);
        Serial.print("Encoder "); Serial.print(i); Serial.print(": RELEASED (BTN"); Serial.print(button_press + 1); Serial.println(")");
      }
    }
  }
}