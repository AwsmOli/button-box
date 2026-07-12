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

int talisButtonCount = Y_DIM * X_DIM;

int ENC_4_SW = 0;
int ENC_4_A = 1; //figure
int ENC_4_B = 15;

int ENC_3_SW = 6;
int ENC_3_A = 5;
int ENC_3_B = 4;

int ENC_2_SW = 9;
int ENC_2_A = 8;
int ENC_2_B = 7;

int ENC_1_SW = 10;
int ENC_1_A = 16;
int ENC_1_B = 14;

int SW_1 = 18;
int SW_2 = 19;
int SW_3 = 20;
int SW_4 = 21;

int buttonPins[] = {SW_1, SW_2, SW_3, SW_4, ENC_1_SW, ENC_2_SW, ENC_3_SW, ENC_4_SW};
int buttonCount = 8;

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

int encoderAPins[] = {ENC_1_A, ENC_2_A, ENC_3_A, ENC_4_A};
int encoderBPins[] = {ENC_1_B, ENC_2_B, ENC_3_B, ENC_4_B};
int encoderCount = 4;
int encoderStates[4];
// Create the Joystick
Joystick_ Joystick(0x3, JOYSTICK_TYPE_GAMEPAD, talisButtonCount + buttonCount + (encoderCount * 2), 0, 0, false, false, false, false, false, false, false, false, false, false);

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
    Joystick.setButton(evt.bit.NUM, HIGH);
  }

  else if(evt.bit.EDGE == SEESAW_KEYPAD_EDGE_FALLING) {
    // trellis.setPixelColor(evt.bit.NUM, 0x111111); //off falling
    Joystick.setButton(evt.bit.NUM, LOW);
  }

  trellis.show();
  return 0;
}

void setup() {
  Joystick.begin();
  setupButtons();
  Serial.begin(9600);
  //while(!Serial) delay(1);

  if(!trellis.begin()){
    Serial.println("failed to begin trellis");
    while(1) delay(1);
  }


  /* the array can be addressed as x,y or with the key number */
  for(int i=0; i<Y_DIM*X_DIM; i++){
      trellis.setPixelColor(i, Wheel(map(i, 0, talisButtonCount, 0, 255))); //addressed with keynum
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
  for(byte i = 0; i < encoderCount; i = i +1 ) {
    int aPin = encoderAPins[i];
    int bPin = encoderBPins[i];

    pinMode(aPin, INPUT);
    pinMode(bPin, INPUT);
    encoderStates[i] = digitalRead(aPin);
  }
}

void readButtons() {
  for (byte i = 0; i < buttonCount; i = i + 1) {
      int state = digitalRead(buttonPins[i]);
      if(state == LOW) {
    	  Joystick.setButton(i + talisButtonCount, HIGH);
      } else {
        Joystick.setButton(i + talisButtonCount, LOW);
      }

  }
}

void readEncoders() {
  for(byte i = 0; i < encoderCount; i = i +1 ) {
    int aPin = encoderAPins[i];
    int bPin = encoderBPins[i];
    int state = digitalRead(aPin);

    // If last and current state of CLK are different, then pulse occurred
    // React to only 1 state change to avoid double count
    if (state != encoderStates[i] && state == 1) {
      // If the DT state is different than the CLK state then
      // the encoder is rotating CCW so decrement
      if (digitalRead(bPin) != state) {
        Joystick.setButton(i + talisButtonCount + buttonCount + encoderCount, HIGH);
      } else {
        // Encoder is rotating CW so increment
        Joystick.setButton(i + talisButtonCount + buttonCount, HIGH);
      }
    } 

    if(state == encoderStates[i]) {
      Joystick.setButton(i + talisButtonCount + buttonCount, LOW);
      Joystick.setButton(i + talisButtonCount + buttonCount + encoderCount, LOW);
    }

    // Remember last CLK state
    encoderStates[i] = state;
   }
}
