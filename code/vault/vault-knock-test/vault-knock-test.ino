/*
  Switchyard: Vault knock sensor test
  Written for Switchyard.

  What it does:
    Listens to the piezo disc on pin A0. When you tap near it, the screen
    shows "KNOCK" and the strength number, one green LED lights, and the
    Serial Monitor prints the same number.

  Use it to find a good KNOCK_THRESHOLD for the main vault sketch:
    - Soft taps should show a number above KNOCK_THRESHOLD.
    - Setting the box down or walking by should NOT show a knock.

  The knock idea comes from Steve Hoefer's Secret Knock Detecting Door Lock
  (https://grathio.com/2009/11/secret_knock_detecting_door_lock),
  Creative Commons Attribution-Noncommercial-Share Alike 3.0 (CC BY-NC-SA).

  Board: Arduino Nano, Processor: ATmega328P (Old Bootloader)
  Library: U8g2 (by oliver)
*/

#include <stdio.h>
#include <U8x8lib.h>

// ---------- Pins ----------
const byte KNOCK_PIN = A0;        // piezo red wire (and one end of the 1 megaohm resistor)
const byte TEST_LED_PIN = 7;      // top left green LED

// ---------- Numbers you can change ----------
const int KNOCK_THRESHOLD = 12;          // smallest reading (0 to 1023) that counts as a knock
const unsigned long PEAK_WINDOW_MS = 10; // we look for the biggest reading for 10 ms
const unsigned long FADE_MS = 150;       // wait after a knock so one tap is not counted twice

U8X8_SSD1306_128X64_NONAME_HW_I2C screen(U8X8_PIN_NONE);

void setup() {
  pinMode(TEST_LED_PIN, OUTPUT);
  digitalWrite(TEST_LED_PIN, LOW);
  Serial.begin(9600);
  screen.begin();
  screen.setFont(u8x8_font_chroma48medium8_r);
  screen.clear();
  screen.drawString(0, 0, "KNOCK TEST");
  screen.drawString(0, 2, "Tap the box");
  Serial.println("Knock test ready. Tap the box.");
}

void loop() {
  int reading = analogRead(KNOCK_PIN);
  if (reading >= KNOCK_THRESHOLD) {
    // Find the biggest reading in the next few milliseconds.
    int biggest = reading;
    unsigned long start = millis();
    while (millis() - start < PEAK_WINDOW_MS) {
      int r = analogRead(KNOCK_PIN);
      if (r > biggest) {
        biggest = r;
      }
    }
    digitalWrite(TEST_LED_PIN, HIGH);
    char line[17];
    snprintf(line, sizeof(line), "KNOCK %4d     ", biggest);
    screen.drawString(0, 4, line);
    Serial.print("Knock strength: ");
    Serial.println(biggest);
    delay(FADE_MS);
    digitalWrite(TEST_LED_PIN, LOW);
  }
}
