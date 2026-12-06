/*
  Written for Switchyard: M&M color sorter, calibration sketch.

  What this sketch does:
    1. Moves both servos to 90 degrees when the Nano starts.
    2. Waits for letters you type in the Serial Monitor.
         r      Read the color sensor and print the raw numbers.
         f90    Move the FEED servo to 90 degrees (type any number from 0 to 180).
         c90    Move the CHUTE servo to 90 degrees (type any number from 0 to 180).
         h      Show this list again.
    3. You write the numbers down. The sorter sketch uses your numbers.

  Serial Monitor settings: speed 9600 baud, line ending "Newline".

  Credit: the way this sketch reads the TCS3200 sensor (switch the filter with
  S2 and S3, measure the pulse with pulseIn, use 20 percent scaling) follows the
  approach in the HowToMechatronics Arduino Color Sorter project by Dejan
  Nedelkovski. The pin layout matches the wiring diagram of the Carlos 3D
  "Color Sorting Machine" on Printables. All code here was written fresh.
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

// ---------- Settings ----------
const int START_ANGLE = 90;                         // Both servos start here
const int MOVE_STEP_DELAY_MS = 15;                  // Wait after each 1 degree step. Bigger is slower.
const int SENSOR_SETTLE_MS = 30;                    // Wait after switching the color filter
const int READS_PER_CHANNEL = 5;                    // Average this many readings
const unsigned long PULSE_TIMEOUT_US = 30000UL;     // Give up on a reading after 30 ms

Servo feedServo;
Servo chuteServo;
int feedAngle = START_ANGLE;    // Where the feed servo is now
int chuteAngle = START_ANGLE;   // Where the chute servo is now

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

void printHelp() {
  Serial.println(F("Commands: r = read color, f90 = move FEED servo, c90 = move CHUTE servo, h = help"));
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

  // Write the start angle first, then attach, so the servos go straight to 90.
  feedServo.write(START_ANGLE);
  chuteServo.write(START_ANGLE);
  feedServo.attach(PIN_FEED_SERVO);
  chuteServo.attach(PIN_CHUTE_SERVO);

  Serial.begin(9600);
  Serial.setTimeout(100);
  Serial.println(F("Sorter calibration ready. Both servos are at 90 degrees."));
  printHelp();
}

void loop() {
  if (Serial.available() == 0) {
    return;
  }

  char command = Serial.read();

  if (command == 'r') {
    int red = readChannel(LOW, LOW);
    int green = readChannel(HIGH, HIGH);
    int blue = readChannel(LOW, HIGH);
    Serial.print(F("R="));
    Serial.print(red);
    Serial.print(F("  G="));
    Serial.print(green);
    Serial.print(F("  B="));
    Serial.println(blue);
  } else if (command == 'f') {
    int angle = Serial.parseInt();
    moveSlowly(feedServo, feedAngle, angle);
    Serial.print(F("FEED servo is at "));
    Serial.println(feedAngle);
  } else if (command == 'c') {
    int angle = Serial.parseInt();
    moveSlowly(chuteServo, chuteAngle, angle);
    Serial.print(F("CHUTE servo is at "));
    Serial.println(chuteAngle);
  } else if (command == 'h') {
    printHelp();
  }
  // Any other character (like the Newline) is ignored.
}
