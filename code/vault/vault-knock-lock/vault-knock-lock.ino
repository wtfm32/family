/*
  Switchyard: Secret-knock vault
  Written for Switchyard.

  The idea and method (listen for knocks, measure the time between them,
  compare the rhythm to a saved rhythm) are by Steve Hoefer, http://grathio.com
  "Secret Knock Detecting Door Lock":
  https://grathio.com/2009/11/secret_knock_detecting_door_lock
  Licensed under Creative Commons Attribution-Noncommercial-Share Alike 3.0
  http://creativecommons.org/licenses/by-nc-sa/3.0/us/
  (In short: share it the same way, credit Steve Hoefer, and do not sell it.)
  This sketch is a new program written for this project. It is shared under the
  same license (CC BY-NC-SA).

  What the vault does:
    - LOCKED: the 4 red LEDs are lit. Knock the secret rhythm on the box to open it.
    - A knock that is heard makes one green LED blink.
    - Right rhythm: the latch opens and the 4 green LEDs light.
    - Wrong rhythm: the 4 red LEDs flash 3 times.
    - UNLOCKED: push the knob button quickly to lock again.
    - UNLOCKED: push and hold the knob button for 2 seconds to record a new knock.
      You knock the new rhythm twice. If both match, it is saved in EEPROM
      (memory that keeps its data when the power is off).
    - The OLED screen shows the status.

  Board: Arduino Nano, Processor: ATmega328P (Old Bootloader)
  Libraries: Servo and EEPROM (come with Arduino IDE), U8g2 (by oliver, BSD 2-clause)
*/

#include <stdio.h>
#include <Servo.h>
#include <EEPROM.h>
#include <U8x8lib.h>

// ======================= PINS (one place to change them) =======================
const byte KNOCK_PIN = A0;                        // piezo red wire + 1 megaohm resistor
const byte ENCODER_BUTTON_PIN = 2;                // knob button (SW on the KY-040)
const byte SERVO_PIN = 9;                         // latch servo signal wire (orange)
const byte RED_LED_PINS[4]   = {3, 4, 5, 6};      // top left, top right, bottom left, bottom right
const byte GREEN_LED_PINS[4] = {7, 8, 10, 11};    // top left, top right, bottom left, bottom right
// The OLED uses the Nano's fixed I2C pins: A4 is SDA, A5 is SCL.
const byte LED_COUNT = 4;

// ======================= NUMBERS YOU CAN TUNE =======================
const int OPEN_ANGLE   = 45;      // servo angle that pulls the latch back (find it with the servo test)
const int LOCKED_ANGLE = 135;     // servo angle that pushes the latch out (find it with the servo test)
const bool DETACH_SERVO_AFTER_MOVE = true;  // true = servo goes quiet after it moves (no buzzing, less power)
const unsigned long SERVO_MOVE_MS = 700;    // time we give the servo to finish moving
const unsigned long SETTLE_MS = 1000;       // ignore knocks this long after the latch moves (it shakes the box)

const int KNOCK_THRESHOLD = 12;             // smallest piezo reading (0 to 1023) that counts as a knock
const unsigned long KNOCK_FADE_MS = 150;    // wait after a knock so one tap is not counted twice
const unsigned long KNOCK_END_MS = 1200;    // this much quiet time means the knocking is finished
const byte MAX_KNOCKS = 20;                 // most knocks we listen for
const byte MIN_KNOCKS = 3;                  // fewest knocks a new secret may have
const int REJECT_EACH_PERCENT = 25;         // one gap may be this far off before the knock is wrong
const int REJECT_AVERAGE_PERCENT = 15;      // all gaps together may be this far off on average

const byte STEADY_LED_COUNT = 4;            // LEDs that stay lit while locked or unlocked (1 to 4). Use 1 to save battery.

const unsigned long HOLD_TO_RECORD_MS = 2000;   // how long to hold the button to record
const unsigned long RECORD_WAIT_MS = 8000;      // how long we wait for you to start knocking when recording

// Set this to true, upload, then set it back to false and upload again.
// It erases the saved knock and puts back the default "shave and a haircut" rhythm.
const bool ERASE_SAVED_KNOCK_ON_START = false;

// ======================= SAVED MEMORY LAYOUT (EEPROM) =======================
const int ADDR_MAGIC = 0;          // 1 byte: a marker that says "this memory was set up by this sketch"
const int ADDR_COUNT = 1;          // 1 byte: how many knocks the secret has
const int ADDR_GAPS = 2;           // 19 bytes: the gaps between knocks (0 to 100)
const int ADDR_LOCKED = 21;        // 1 byte: 1 = locked, 0 = unlocked
const byte MAGIC_VALUE = 0x4B;

// Default secret: "shave and a haircut, two bits" = 7 knocks, 6 gaps.
// Gap numbers are percentages of the longest gap, like Steve Hoefer's version.
const byte DEFAULT_COUNT = 7;
const byte DEFAULT_GAPS[6] = {50, 25, 25, 50, 100, 50};

// ======================= PARTS AND VARIABLES =======================
Servo latch;
U8X8_SSD1306_128X64_NONAME_HW_I2C screen(U8X8_PIN_NONE);

bool isLocked = false;                 // true when the latch is out
byte savedCount = DEFAULT_COUNT;       // knocks in the saved secret
byte savedGaps[MAX_KNOCKS];            // gaps of the saved secret
unsigned long ignoreKnocksUntil = 0;   // time before which we do not listen

// ======================= FUNCTION LIST (so the order below does not matter) =======================
void setAllLeds(bool redOn, bool greenOn);
void showLockLeds();
void showScreen(const char* big, const char* line1, const char* line2);
void moveLatch(int angle);
void lockVault();
void unlockVault();
byte captureKnocks(unsigned long* times);
bool makeGaps(const unsigned long* times, byte count, byte* gapsOut);
bool sameRhythm(const byte* gapsA, byte countA, const byte* gapsB, byte countB);
void flashWrong();
void recordNewKnock();
void saveSecret();
void loadSecret();
void handleButton();
void handleKnocking();

// ======================= SETUP =======================
void setup() {
  Serial.begin(9600);

  for (byte i = 0; i < LED_COUNT; i++) {
    pinMode(RED_LED_PINS[i], OUTPUT);
    pinMode(GREEN_LED_PINS[i], OUTPUT);
  }
  setAllLeds(false, false);
  pinMode(ENCODER_BUTTON_PIN, INPUT_PULLUP);   // pushed = LOW

  screen.begin();
  screen.setFont(u8x8_font_chroma48medium8_r);

  loadSecret();                                 // get the saved knock and the saved lock state

  // Put the latch where the saved state says it should be.
  if (isLocked) {
    moveLatch(LOCKED_ANGLE);
  } else {
    moveLatch(OPEN_ANGLE);
  }
  showLockLeds();
  if (isLocked) {
    showScreen("LOCKED", "Knock to open", "");
  } else {
    showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
  }
  ignoreKnocksUntil = millis() + SETTLE_MS;
  Serial.println("Vault ready.");
}

// ======================= MAIN LOOP =======================
void loop() {
  handleButton();
  if (isLocked && millis() > ignoreKnocksUntil) {
    handleKnocking();
  }
}

// ======================= LEDS AND SCREEN =======================
// Switch all red LEDs and all green LEDs on or off together.
void setAllLeds(bool redOn, bool greenOn) {
  for (byte i = 0; i < LED_COUNT; i++) {
    digitalWrite(RED_LED_PINS[i], redOn ? HIGH : LOW);
    digitalWrite(GREEN_LED_PINS[i], greenOn ? HIGH : LOW);
  }
}

// Locked = red lit. Unlocked = green lit. STEADY_LED_COUNT says how many.
void showLockLeds() {
  for (byte i = 0; i < LED_COUNT; i++) {
    bool lit = (i < STEADY_LED_COUNT);
    digitalWrite(RED_LED_PINS[i], (isLocked && lit) ? HIGH : LOW);
    digitalWrite(GREEN_LED_PINS[i], (!isLocked && lit) ? HIGH : LOW);
  }
}

// Draws a big word and up to two small lines on the OLED screen.
// The big word can have 8 letters. Small lines can have 16 letters.
void showScreen(const char* big, const char* line1, const char* line2) {
  screen.clear();
  screen.draw2x2String(0, 1, big);
  screen.drawString(0, 5, line1);
  screen.drawString(0, 6, line2);
}

// ======================= LATCH =======================
// Moves the servo to an angle and waits for it to finish.
void moveLatch(int angle) {
  latch.attach(SERVO_PIN);
  latch.write(angle);
  delay(SERVO_MOVE_MS);
  if (DETACH_SERVO_AFTER_MOVE) {
    latch.detach();
  }
}

void lockVault() {
  moveLatch(LOCKED_ANGLE);
  isLocked = true;
  EEPROM.update(ADDR_LOCKED, 1);
  showLockLeds();
  showScreen("LOCKED", "Knock to open", "");
  ignoreKnocksUntil = millis() + SETTLE_MS;
  Serial.println("Locked.");
}

void unlockVault() {
  moveLatch(OPEN_ANGLE);
  isLocked = false;
  EEPROM.update(ADDR_LOCKED, 0);
  showLockLeds();
  showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
  ignoreKnocksUntil = millis() + SETTLE_MS;
  Serial.println("Unlocked.");
}

// ======================= LISTENING FOR KNOCKS =======================
// Call this right after the first knock was heard.
// It writes the time of every knock into times[] and returns how many knocks it heard.
// It stops when there is KNOCK_END_MS of quiet or when MAX_KNOCKS is reached.
byte captureKnocks(unsigned long* times) {
  byte count = 0;
  times[count] = millis();
  count++;
  unsigned long lastKnock = times[0];
  byte blinkLed = 0;
  digitalWrite(GREEN_LED_PINS[blinkLed], HIGH);       // green blink: "I heard that"

  char line[17];
  snprintf(line, sizeof(line), "Knocks: %2d", count);
  screen.drawString(0, 7, line);

  while (count < MAX_KNOCKS && (millis() - lastKnock) < KNOCK_END_MS) {
    // Turn the green blink off a little after the knock.
    if ((millis() - lastKnock) > 80) {
      for (byte i = 0; i < LED_COUNT; i++) {
        digitalWrite(GREEN_LED_PINS[i], LOW);
      }
    }
    // Only listen again after the fade time, so one tap is not counted twice.
    if ((millis() - lastKnock) >= KNOCK_FADE_MS && analogRead(KNOCK_PIN) >= KNOCK_THRESHOLD) {
      lastKnock = millis();
      times[count] = lastKnock;
      count++;
      blinkLed = count % LED_COUNT;
      digitalWrite(GREEN_LED_PINS[blinkLed], HIGH);
      snprintf(line, sizeof(line), "Knocks: %2d", count);
      screen.drawString(0, 7, line);
    }
  }
  for (byte i = 0; i < LED_COUNT; i++) {
    digitalWrite(GREEN_LED_PINS[i], LOW);
  }
  return count;
}

// Turns knock times into gaps. Each gap is a percentage of the longest gap (0 to 100).
// This makes the rhythm count, not the speed: knocking slower or faster still works.
// Returns false if there are not enough knocks.
bool makeGaps(const unsigned long* times, byte count, byte* gapsOut) {
  if (count < 2) {
    return false;
  }
  unsigned long longest = 0;
  for (byte i = 0; i < count - 1; i++) {
    unsigned long gap = times[i + 1] - times[i];
    if (gap > longest) {
      longest = gap;
    }
  }
  if (longest == 0) {
    return false;
  }
  for (byte i = 0; i < count - 1; i++) {
    unsigned long gap = times[i + 1] - times[i];
    gapsOut[i] = (byte)((gap * 100UL) / longest);
  }
  return true;
}

// Compares two rhythms. They match when:
//   1. they have the same number of knocks,
//   2. no single gap is off by more than REJECT_EACH_PERCENT,
//   3. the average gap error is not more than REJECT_AVERAGE_PERCENT.
bool sameRhythm(const byte* gapsA, byte countA, const byte* gapsB, byte countB) {
  if (countA != countB || countA < 2) {
    return false;
  }
  int total = 0;
  for (byte i = 0; i < countA - 1; i++) {
    int difference = (int)gapsA[i] - (int)gapsB[i];
    if (difference < 0) {
      difference = -difference;
    }
    if (difference > REJECT_EACH_PERCENT) {
      return false;
    }
    total = total + difference;
  }
  int average = total / (countA - 1);
  return average <= REJECT_AVERAGE_PERCENT;
}

// ======================= WHEN THE VAULT IS LOCKED =======================
void handleKnocking() {
  if (analogRead(KNOCK_PIN) < KNOCK_THRESHOLD) {
    return;                                     // nothing heard
  }
  unsigned long times[MAX_KNOCKS];
  byte gaps[MAX_KNOCKS];
  byte count = captureKnocks(times);

  Serial.print("Heard knocks: ");
  Serial.println((int)count);

  bool good = makeGaps(times, count, gaps) && sameRhythm(gaps, count, savedGaps, savedCount);
  if (good) {
    Serial.println("Right rhythm.");
    unlockVault();
  } else {
    Serial.println("Wrong rhythm.");
    flashWrong();
  }
}

// Wrong knock: flash the 4 red LEDs 3 times, then show LOCKED again.
void flashWrong() {
  showScreen("WRONG", "Try again", "");
  for (byte flash = 0; flash < 3; flash++) {
    setAllLeds(false, false);
    delay(150);
    setAllLeds(true, false);
    delay(150);
  }
  showLockLeds();
  showScreen("LOCKED", "Knock to open", "");
  ignoreKnocksUntil = millis() + SETTLE_MS;
}

// ======================= THE KNOB BUTTON =======================
// Quick push when unlocked = lock. Hold 2 seconds when unlocked = record a new knock.
// When locked, the button does nothing, so nobody can change the secret without opening the vault.
void handleButton() {
  if (digitalRead(ENCODER_BUTTON_PIN) != LOW) {
    return;
  }
  delay(30);                                    // wait for the contact to settle
  if (digitalRead(ENCODER_BUTTON_PIN) != LOW) {
    return;
  }
  unsigned long pushedAt = millis();
  bool recorded = false;
  while (digitalRead(ENCODER_BUTTON_PIN) == LOW) {
    if (!isLocked && !recorded && (millis() - pushedAt) >= HOLD_TO_RECORD_MS) {
      recordNewKnock();
      recorded = true;
    }
  }
  delay(30);
  if (!recorded && !isLocked) {
    lockVault();                                // it was a quick push
  }
}

// ======================= RECORDING A NEW KNOCK =======================
// You knock the new rhythm twice. It is saved only if both knocks match.
void recordNewKnock() {
  unsigned long times[MAX_KNOCKS];
  byte firstGaps[MAX_KNOCKS];
  byte secondGaps[MAX_KNOCKS];

  setAllLeds(false, false);
  showScreen("RECORD", "Knock new rhythm", "");
  unsigned long startWait = millis();
  while (analogRead(KNOCK_PIN) < KNOCK_THRESHOLD) {
    if (millis() - startWait > RECORD_WAIT_MS) {
      showScreen("NO KNOCK", "Old knock kept", "");
      delay(1500);
      showLockLeds();
      showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
      return;
    }
  }
  byte firstCount = captureKnocks(times);
  if (firstCount < MIN_KNOCKS || !makeGaps(times, firstCount, firstGaps)) {
    showScreen("TOO FEW", "Old knock kept", "");
    delay(1500);
    showLockLeds();
    showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
    return;
  }

  showScreen("AGAIN", "Knock it again", "");
  delay(1000);
  startWait = millis();
  while (analogRead(KNOCK_PIN) < KNOCK_THRESHOLD) {
    if (millis() - startWait > RECORD_WAIT_MS) {
      showScreen("NO KNOCK", "Old knock kept", "");
      delay(1500);
      showLockLeds();
      showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
      return;
    }
  }
  byte secondCount = captureKnocks(times);
  bool matches = makeGaps(times, secondCount, secondGaps) &&
                 sameRhythm(firstGaps, firstCount, secondGaps, secondCount);
  if (matches) {
    savedCount = firstCount;
    for (byte i = 0; i < firstCount - 1; i++) {
      savedGaps[i] = firstGaps[i];
    }
    saveSecret();
    showScreen("SAVED", "New knock saved", "");
    Serial.println("New knock saved.");
  } else {
    showScreen("NO MATCH", "Old knock kept", "");
    Serial.println("Two knocks did not match. Old knock kept.");
  }
  delay(1500);
  showLockLeds();
  showScreen("UNLOCKED", "Push knob: lock", "Hold: new knock");
  ignoreKnocksUntil = millis() + SETTLE_MS;
}

// ======================= SAVE AND LOAD (EEPROM) =======================
void saveSecret() {
  EEPROM.update(ADDR_MAGIC, MAGIC_VALUE);
  EEPROM.update(ADDR_COUNT, savedCount);
  for (byte i = 0; i < MAX_KNOCKS - 1; i++) {
    byte value = 0;
    if (i < savedCount - 1) {
      value = savedGaps[i];
    }
    EEPROM.update(ADDR_GAPS + i, value);
  }
}

void loadSecret() {
  bool setUp = (EEPROM.read(ADDR_MAGIC) == MAGIC_VALUE);
  byte storedCount = EEPROM.read(ADDR_COUNT);
  bool countOk = (storedCount >= MIN_KNOCKS && storedCount <= MAX_KNOCKS);

  if (ERASE_SAVED_KNOCK_ON_START || !setUp || !countOk) {
    // First start (or erase requested): save the default secret. The vault starts unlocked.
    savedCount = DEFAULT_COUNT;
    for (byte i = 0; i < DEFAULT_COUNT - 1; i++) {
      savedGaps[i] = DEFAULT_GAPS[i];
    }
    saveSecret();
    EEPROM.update(ADDR_LOCKED, 0);
    isLocked = false;
    Serial.println("Default knock saved.");
    return;
  }

  savedCount = storedCount;
  for (byte i = 0; i < savedCount - 1; i++) {
    savedGaps[i] = EEPROM.read(ADDR_GAPS + i);
  }
  isLocked = (EEPROM.read(ADDR_LOCKED) == 1);
}
