/*
  Switchyard: Vault servo test
  Written for Switchyard.

  What it does:
    Moves the latch servo to the OPEN angle, waits 3 seconds,
    moves it to the LOCKED angle, waits 3 seconds, and repeats.
    The screen shows which angle it is going to.

  Use it to find the two angle numbers that work for your latch.
  Change OPEN_ANGLE and LOCKED_ANGLE below, upload again, and watch.
  Angles go from 0 to 180. Change them by 5 or 10 at a time.

  PARK MODE: set ONLY_GO_TO_OPEN to true, upload, and the servo moves to the
  OPEN angle and stays there. Use this when you push the horn onto the shaft.
  Set it back to false when you are done.

  Board: Arduino Nano, Processor: ATmega328P (Old Bootloader)
  Libraries: Servo (comes with Arduino IDE), U8g2 (by oliver)
*/

#include <Servo.h>
#include <U8x8lib.h>

// ---------- Pins ----------
const byte SERVO_PIN = 9;        // servo signal wire (orange)

// ---------- Angles you can change ----------
const int OPEN_ANGLE   = 45;     // latch pulled back, door can open
const int LOCKED_ANGLE = 135;    // latch pushed out, door cannot open

const int WAIT_MS = 3000;        // how long to wait at each angle
const bool ONLY_GO_TO_OPEN = false;   // true = move to OPEN and stay there (for fitting the horn)

Servo latch;
U8X8_SSD1306_128X64_NONAME_HW_I2C screen(U8X8_PIN_NONE);

void setup() {
  screen.begin();
  screen.setFont(u8x8_font_chroma48medium8_r);
  screen.clear();
  screen.drawString(0, 0, "SERVO TEST");
  latch.attach(SERVO_PIN);
  if (ONLY_GO_TO_OPEN) {
    screen.drawString(0, 3, "PARK AT OPEN   ");
    latch.write(OPEN_ANGLE);
  }
}

void loop() {
  if (ONLY_GO_TO_OPEN) {
    return;                      // stay parked, do not move again
  }
  screen.drawString(0, 3, "Going to OPEN  ");
  latch.write(OPEN_ANGLE);
  delay(WAIT_MS);

  screen.drawString(0, 3, "Going to LOCKED");
  latch.write(LOCKED_ANGLE);
  delay(WAIT_MS);
}
