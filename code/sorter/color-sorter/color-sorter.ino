/*
  Written for Switchyard: M&M color sorter.

  What this sketch does, over and over:
    1. The FEED servo picks up one M&M.
    2. The FEED servo carries it to the color sensor.
    3. The sensor reads red, green and blue numbers.
    4. The sketch compares those numbers with YOUR numbers for 6 colors.
    5. The CHUTE servo turns to the cup for that color.
    6. The FEED servo moves on and the M&M drops into the chute.
    7. The Serial Monitor shows what it saw and how many of each color so far.

  Before you run this sketch:
    A. Run sorter-calibrate and write down the sensor numbers for each color.
    B. Type your numbers into the ONE PLACE TO EDIT section below.
    C. Change NUMBERS_ARE_MINE from false to true.

  Serial Monitor settings: speed 9600 baud.

  Credit: the way this sketch reads the TCS3200 sensor and moves two servos to
  sort candy follows the approach in the HowToMechatronics Arduino Color Sorter
  project by Dejan Nedelkovski. The pin layout matches the wiring diagram of the
  Carlos 3D "Color Sorting Machine" on Printables. All code here was written fresh.
*/

#include <Servo.h>

// ---------- Pins (Nano) ----------
const int PIN_S0 = 2;            // Sensor S0
const int PIN_S1 = 3;            // Sensor S1
const int PIN_S2 = 4;            // Sensor S2
const int PIN_S3 = 5;            // Sensor S3
const int PIN_SENSOR_OUT = 6;    // Sensor OUT
const int PIN_FEED_SERVO = 9;    // Top servo, carries each M&M to the sensor
const int PIN_CHUTE_SERVO = 11;  // Bottom servo, aims the chute at a cup

// =====================================================================
// ONE PLACE TO EDIT: your numbers
// =====================================================================

// Change this to true after you type in your own numbers below.
const bool NUMBERS_ARE_MINE = false;

// Feed servo angles. These start as the numbers in the Carlos 3D code.
// Your machine can need different numbers. Find yours with sorter-calibrate.
const int FEED_PICKUP_ANGLE = 165;   // Where the servo picks up an M&M
const int FEED_SENSOR_ANGLE = 92;    // Where the M&M sits under the sensor
const int FEED_DROP_ANGLE = 12;      // Where the M&M falls into the chute

// Number of colors the sorter knows.
const int NUM_COLORS = 6;

// Color names, in this order: 0 Red, 1 Orange, 2 Yellow, 3 Green, 4 Blue, 5 Brown.
// Chute servo angle for each color's cup. These are only starting guesses.
const int CHUTE_ANGLE[NUM_COLORS] = {14, 44, 74, 104, 134, 164};

// Chute angle for an M&M the sorter does not recognize.
// It starts at the same angle as the last color. Change it if you have a spare cup.
const int CHUTE_UNKNOWN_ANGLE = 164;

// Your sensor numbers for each color, from sorter-calibrate (the middle of your readings).
// Same order as above: Red, Orange, Yellow, Green, Blue, Brown.
const int REF_RED[NUM_COLORS]   = {0, 0, 0, 0, 0, 0};
const int REF_GREEN[NUM_COLORS] = {0, 0, 0, 0, 0, 0};
const int REF_BLUE[NUM_COLORS]  = {0, 0, 0, 0, 0, 0};

// How far a reading may be from your numbers and still count.
// Bigger = fewer "unknown" M&Ms but more wrong ones. Smaller = the opposite.
const int MAX_DISTANCE = 40;

// =====================================================================
// End of the section you edit. The rest runs the machine.
// =====================================================================

const char* const COLOR_NAME[NUM_COLORS] = {"Red", "Orange", "Yellow", "Green", "Blue", "Brown"};

const int MOVE_STEP_DELAY_MS = 15;               // Wait after each 1 degree step. Bigger is slower.
const int PICKUP_WAIT_MS = 700;                  // Wait for an M&M to drop into the feed servo pocket
const int SENSOR_WAIT_MS = 800;                  // Wait for the M&M to stop moving under the sensor
const int CHUTE_WAIT_MS = 500;                   // Wait for the chute servo to arrive
const int DROP_WAIT_MS = 700;                    // Wait for the M&M to fall
const int SENSOR_SETTLE_MS = 30;                 // Wait after switching the color filter
const int READS_PER_CHANNEL = 5;                 // Average this many readings
const unsigned long PULSE_TIMEOUT_US = 30000UL;  // Give up on a reading after 30 ms

Servo feedServo;
Servo chuteServo;
int feedAngle = FEED_PICKUP_ANGLE;      // Where the feed servo is now
int chuteAngle = CHUTE_UNKNOWN_ANGLE;   // Where the chute servo is now
int colorCount[NUM_COLORS];             // How many of each color so far
int unknownCount = 0;                   // How many were not recognized

// Move a servo to a new angle, 1 degree at a time, so it moves smoothly.
void moveSlowly(Servo &servo, int &currentAngle, int targetAngle) {
  targetAngle = constrain(targetAngle, 0, 180);
  while (currentAngle != targetAngle) {
    if (currentAngle < targetAngle) {
      currentAngle++;
    } else {
      currentAngle--;
    }
    servo.write(currentAngle);
    delay(MOVE_STEP_DELAY_MS);
  }
}

// Read one color channel. A smaller number means MORE of that color.
// S2 and S3 choose the filter: red = LOW LOW, blue = LOW HIGH, green = HIGH HIGH.
int readChannel(int s2Level, int s3Level) {
  digitalWrite(PIN_S2, s2Level);
  digitalWrite(PIN_S3, s3Level);
  delay(SENSOR_SETTLE_MS);

  unsigned long total = 0;
  for (int i = 0; i < READS_PER_CHANNEL; i++) {
    unsigned long pulse = pulseIn(PIN_SENSOR_OUT, LOW, PULSE_TIMEOUT_US);
    if (pulse == 0) {
      pulse = PULSE_TIMEOUT_US;   // No pulse arrived: use the largest number
    }
    total += pulse;
  }
  return (int)(total / READS_PER_CHANNEL);
}

// Make a positive number out of any number.
int positive(int value) {
  if (value < 0) {
    return -value;
  }
  return value;
}

// Compare a reading with your numbers. Return the color number (0 to 5),
// or -1 when no color is close enough.
int pickColor(int red, int green, int blue) {
  int bestColor = -1;
  int bestDistance = 32000;
  for (int i = 0; i < NUM_COLORS; i++) {
    // Distance = how far the three numbers are from your three numbers, added up.
    int distance = positive(red - REF_RED[i]) + positive(green - REF_GREEN[i]) + positive(blue - REF_BLUE[i]);
    if (distance < bestDistance) {
      bestDistance = distance;
      bestColor = i;
    }
  }
  if (bestDistance > MAX_DISTANCE) {
    return -1;
  }
  return bestColor;
}

void printTally() {
  Serial.print(F("Totals:"));
  for (int i = 0; i < NUM_COLORS; i++) {
    Serial.print(F("  "));
    Serial.print(COLOR_NAME[i]);
    Serial.print(F(" "));
    Serial.print(colorCount[i]);
  }
  Serial.print(F("  Unknown "));
  Serial.println(unknownCount);
}

void setup() {
  pinMode(PIN_S0, OUTPUT);
  pinMode(PIN_S1, OUTPUT);
  pinMode(PIN_S2, OUTPUT);
  pinMode(PIN_S3, OUTPUT);
  pinMode(PIN_SENSOR_OUT, INPUT);

  // 20 percent scaling: S0 HIGH, S1 LOW
  digitalWrite(PIN_S0, HIGH);
  digitalWrite(PIN_S1, LOW);

  // Write the start angles first, then attach, so the servos go straight there.
  feedServo.write(FEED_PICKUP_ANGLE);
  chuteServo.write(CHUTE_UNKNOWN_ANGLE);
  feedServo.attach(PIN_FEED_SERVO);
  chuteServo.attach(PIN_CHUTE_SERVO);

  for (int i = 0; i < NUM_COLORS; i++) {
    colorCount[i] = 0;
  }

  Serial.begin(9600);
  Serial.println(F("M&M color sorter ready."));
  if (!NUMBERS_ARE_MINE) {
    Serial.println(F("NUMBERS_ARE_MINE is false. Only reading colors. Nothing will be sorted."));
  }
}

void loop() {
  // 1. Pick up one M&M.
  moveSlowly(feedServo, feedAngle, FEED_PICKUP_ANGLE);
  delay(PICKUP_WAIT_MS);

  // 2. Carry it to the sensor.
  moveSlowly(feedServo, feedAngle, FEED_SENSOR_ANGLE);
  delay(SENSOR_WAIT_MS);

  // 3. Read red, green and blue.
  int red = readChannel(LOW, LOW);
  int green = readChannel(HIGH, HIGH);
  int blue = readChannel(LOW, HIGH);
  Serial.print(F("R="));
  Serial.print(red);
  Serial.print(F("  G="));
  Serial.print(green);
  Serial.print(F("  B="));
  Serial.print(blue);

  // 4. Decide the color.
  int color = -1;
  if (NUMBERS_ARE_MINE) {
    color = pickColor(red, green, blue);
  }

  // 5. Turn the chute to that color's cup.
  if (color >= 0) {
    Serial.print(F("  ->  "));
    Serial.println(COLOR_NAME[color]);
    moveSlowly(chuteServo, chuteAngle, CHUTE_ANGLE[color]);
    colorCount[color]++;
  } else {
    Serial.println(F("  ->  Unknown"));
    moveSlowly(chuteServo, chuteAngle, CHUTE_UNKNOWN_ANGLE);
    unknownCount++;
  }
  delay(CHUTE_WAIT_MS);

  // 6. Move the M&M on so it drops into the chute.
  moveSlowly(feedServo, feedAngle, FEED_DROP_ANGLE);
  delay(DROP_WAIT_MS);

  // 7. Show the totals.
  printTally();
}
