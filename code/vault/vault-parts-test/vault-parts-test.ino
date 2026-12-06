/*
  Switchyard: Vault parts test
  Written for Switchyard.

  What it does:
    1. Shows a message on the OLED screen.
    2. Lights the 4 red LEDs one at a time, then the 4 green LEDs one at a time.
    3. Shows on the screen whether the knob button is pushed.

  Board: Arduino Nano, Processor: ATmega328P (Old Bootloader)
  Library needed: U8g2 (by oliver), BSD 2-clause license.
*/

#include <stdio.h>
#include <U8x8lib.h>

// ---------- Pins (change a number here if you wire a part to a different pin) ----------
const byte RED_LED_PINS[4]   = {3, 4, 5, 6};    // top left, top right, bottom left, bottom right
const byte GREEN_LED_PINS[4] = {7, 8, 10, 11};  // top left, top right, bottom left, bottom right
const byte ENCODER_BUTTON_PIN = 2;              // the knob button (SW pin on the KY-040)
// The OLED uses the Nano's fixed I2C pins: A4 is SDA and A5 is SCL. You cannot change these.

const byte LED_COUNT = 4;
const int LED_ON_MS = 400;   // how long each LED stays lit

// The OLED screen object. It writes letters only, so it uses very little memory.
U8X8_SSD1306_128X64_NONAME_HW_I2C screen(U8X8_PIN_NONE);

void showButton();   // tells the Arduino this function exists below

void setup() {
  // Set every LED pin as an output and switch it off.
  for (byte i = 0; i < LED_COUNT; i++) {
    pinMode(RED_LED_PINS[i], OUTPUT);
    pinMode(GREEN_LED_PINS[i], OUTPUT);
    digitalWrite(RED_LED_PINS[i], LOW);
    digitalWrite(GREEN_LED_PINS[i], LOW);
  }
  // The knob button connects the pin to ground when pushed. INPUT_PULLUP keeps it HIGH otherwise.
  pinMode(ENCODER_BUTTON_PIN, INPUT_PULLUP);

  screen.begin();
  screen.setFont(u8x8_font_chroma48medium8_r);
  screen.clear();
  screen.drawString(0, 0, "VAULT PARTS TEST");
  screen.drawString(0, 2, "Screen works");
}

void loop() {
  // Light each red LED, one at a time.
  for (byte i = 0; i < LED_COUNT; i++) {
    showButton();
    digitalWrite(RED_LED_PINS[i], HIGH);
    delay(LED_ON_MS);
    digitalWrite(RED_LED_PINS[i], LOW);
  }
  // Light each green LED, one at a time.
  for (byte i = 0; i < LED_COUNT; i++) {
    showButton();
    digitalWrite(GREEN_LED_PINS[i], HIGH);
    delay(LED_ON_MS);
    digitalWrite(GREEN_LED_PINS[i], LOW);
  }
}

// Writes the button state on screen line 5.
void showButton() {
  if (digitalRead(ENCODER_BUTTON_PIN) == LOW) {
    screen.drawString(0, 5, "Button: PUSHED  ");
  } else {
    screen.drawString(0, 5, "Button: not push");
  }
}
