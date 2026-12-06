/*
  Claw machine: main program.
  Written for Switchyard.

  How it plays:
    - Push the joystick to move the gripper left, right, forward and back.
    - Press the push button (pin 3) to grab. The gripper opens, goes down,
      closes, and comes back up.
    - Press the joystick down (pin 2) and hold it to open the gripper by hand.
      Let go and the gripper closes.

  Two extras are switched OFF. To use them, wire them as shown in the guide
  and change false to true:
    USE_LIMIT_SWITCHES  stops the gantry at the ends and the winch at the top.
    USE_START_BUTTON    the game only runs after you press the start button.

  Pins and servo angles match the designer's published code
  (LucaDiLorenzo98/claw_machine on GitHub, no license). This program is
  written fresh and does not copy that code.
*/

#include <Servo.h>

// ================= Pins: where each wire goes on the Nano =================
const int PIN_Y1 = 6;          // spinning servo, front to back, left side
const int PIN_Y2 = 4;          // spinning servo, front to back, right side
const int PIN_X = 5;           // spinning servo, left to right
const int PIN_Z = 7;           // spinning servo, winch (lowers the gripper)
const int PIN_GRIPPER = 8;     // gripper servo (SG90)

const int PIN_JOY_X = A0;      // joystick left and right
const int PIN_JOY_Y = A1;      // joystick forward and back
const int PIN_JOY_PRESS = 2;   // joystick press: opens the gripper
const int PIN_GRAB_BUTTON = 3; // push button: grab

// Extra parts (only used when switched on below). Each switch goes between
// its pin and GND. Pressed reads LOW.
const int PIN_LIMIT_X = 9;     // limit switch at one end of the left-right track
const int PIN_LIMIT_Y = 10;    // limit switch at one end of the front-back track
const int PIN_LIMIT_Z_TOP = 11;// limit switch at the top of the winch
const int PIN_START_BUTTON = 12; // start (coin) button

// ================= Switches for the extras =================
const bool USE_LIMIT_SWITCHES = false;
const bool USE_START_BUTTON = false;

// ================= Numbers you can change =================
// Stop numbers: 90 should stop a spinning servo. Use the numbers you found
// with the servo check program.
const int STOP_Y1 = 90;
const int STOP_Y2 = 90;
const int STOP_X = 90;
const int STOP_Z = 90;

// How far from the stop number to go. 30 is slow, 90 is full speed.
const int XY_SPEED = 60;
const int Z_SPEED = 90;

// If the gripper moves the wrong way, change 1 to -1 (or -1 to 1).
const int X_DIRECTION = 1;
const int Y_DIRECTION = 1;
// Winch direction that LOWERS the gripper. Change the sign if it goes up.
const int Z_DOWN_DIRECTION = -1;

// The joystick reads 0 to 1023 and about 512 in the middle.
// Below LOW_LIMIT counts as pushed one way. Above HIGH_LIMIT, the other way.
const int JOY_LOW_LIMIT = 400;
const int JOY_HIGH_LIMIT = 600;

// Gripper angles (degrees).
const int GRIPPER_CLOSED_ANGLE = 0;
const int GRIPPER_OPEN_ANGLE = 140;

// Grab timing in milliseconds (1000 = 1 second). Tune these for your machine.
const unsigned long GRIPPER_MOVE_MS = 700;   // time for the gripper to open or close
const unsigned long Z_DOWN_MS = 1400;        // time the winch lowers the gripper
const unsigned long Z_PAUSE_MS = 500;        // pause at the bottom
const unsigned long Z_UP_MS = 2300;          // time the winch raises the gripper
const unsigned long Z_UP_MAX_MS = 4000;      // longest time up, if the top switch never presses

// Limit switch: the joystick direction that runs INTO each switch.
// 1 means joystick pushed high, -1 means pushed low. Change if it is wrong way.
const int LIMIT_X_BLOCKS = 1;
const int LIMIT_Y_BLOCKS = 1;

// Start button game length.
const unsigned long PLAY_SECONDS = 60;

// ================= Parts of the program =================
Servo servoY1;
Servo servoY2;
Servo servoX;
Servo servoZ;
Servo servoGripper;

bool gripperHeldOpen = false;  // true while the joystick press holds it open
bool playing = false;          // used only with the start button
unsigned long playEndTime = 0; // when the game ends, in milliseconds

// Turn a joystick number into a direction: -1, 0 or 1.
int joystickDirection(int value) {
  if (value > JOY_HIGH_LIMIT) {
    return 1;
  }
  if (value < JOY_LOW_LIMIT) {
    return -1;
  }
  return 0;
}

// True when a switch wired to GND is pressed.
bool isPressed(int pin) {
  return digitalRead(pin) == LOW;
}

// If a limit switch is pressed and we are moving into it, stop (return 0).
int applyLimit(int direction, int pin, int blockedDirection) {
  if (USE_LIMIT_SWITCHES && direction == blockedDirection && isPressed(pin)) {
    return 0;
  }
  return direction;
}

// Make every spinning servo stop.
void stopAll() {
  servoY1.write(STOP_Y1);
  servoY2.write(STOP_Y2);
  servoX.write(STOP_X);
  servoZ.write(STOP_Z);
}

// Move the winch. direction is -1, 0 or 1.
void driveZ(int direction) {
  servoZ.write(STOP_Z + direction * Z_SPEED);
}

// Do one grab: open, go down, close, come back up.
void runGrab() {
  stopAll();

  // 1. Open the gripper.
  servoGripper.write(GRIPPER_OPEN_ANGLE);
  delay(GRIPPER_MOVE_MS);

  // 2. Lower the gripper.
  driveZ(Z_DOWN_DIRECTION);
  delay(Z_DOWN_MS);
  driveZ(0);
  delay(Z_PAUSE_MS);

  // 3. Close the gripper.
  servoGripper.write(GRIPPER_CLOSED_ANGLE);
  delay(GRIPPER_MOVE_MS + 300);

  // 4. Raise the gripper. With the top switch, stop when it presses.
  driveZ(-Z_DOWN_DIRECTION);
  if (USE_LIMIT_SWITCHES) {
    unsigned long startTime = millis();
    while (!isPressed(PIN_LIMIT_Z_TOP) && (millis() - startTime) < Z_UP_MAX_MS) {
      delay(10);
    }
  } else {
    delay(Z_UP_MS);
  }
  driveZ(0);

  gripperHeldOpen = false;
}

void setup() {
  Serial.begin(9600);

  servoY1.attach(PIN_Y1);
  servoY2.attach(PIN_Y2);
  servoX.attach(PIN_X);
  servoZ.attach(PIN_Z);
  servoGripper.attach(PIN_GRIPPER);

  // INPUT_PULLUP: the pin reads HIGH until a switch connects it to GND.
  pinMode(PIN_JOY_PRESS, INPUT_PULLUP);
  pinMode(PIN_GRAB_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LIMIT_X, INPUT_PULLUP);
  pinMode(PIN_LIMIT_Y, INPUT_PULLUP);
  pinMode(PIN_LIMIT_Z_TOP, INPUT_PULLUP);
  pinMode(PIN_START_BUTTON, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);

  // Start stopped, with the gripper closed.
  stopAll();
  servoGripper.write(GRIPPER_CLOSED_ANGLE);

  Serial.println("Claw machine ready.");
}

void loop() {
  // --- Start button mode: wait for a start press, then play for a while ---
  if (USE_START_BUTTON) {
    if (!playing) {
      stopAll();
      digitalWrite(LED_BUILTIN, LOW);
      if (isPressed(PIN_START_BUTTON)) {
        playing = true;
        playEndTime = millis() + PLAY_SECONDS * 1000UL;
        digitalWrite(LED_BUILTIN, HIGH);
        Serial.println("Game started.");
      }
      delay(20);
      return;
    }
    if (millis() > playEndTime) {
      playing = false;
      stopAll();
      Serial.println("Game over.");
      return;
    }
  }

  // --- Move the gantry with the joystick ---
  int xDirection = joystickDirection(analogRead(PIN_JOY_X));
  int yDirection = joystickDirection(analogRead(PIN_JOY_Y));

  xDirection = applyLimit(xDirection, PIN_LIMIT_X, LIMIT_X_BLOCKS);
  yDirection = applyLimit(yDirection, PIN_LIMIT_Y, LIMIT_Y_BLOCKS);

  servoX.write(STOP_X + X_DIRECTION * xDirection * XY_SPEED);

  // The two front-back servos face each other, so they spin opposite ways.
  servoY1.write(STOP_Y1 + Y_DIRECTION * yDirection * XY_SPEED);
  servoY2.write(STOP_Y2 - Y_DIRECTION * yDirection * XY_SPEED);

  // --- Joystick press: hold the gripper open ---
  bool joyPressed = isPressed(PIN_JOY_PRESS);
  if (joyPressed && !gripperHeldOpen) {
    servoGripper.write(GRIPPER_OPEN_ANGLE);
    gripperHeldOpen = true;
  } else if (!joyPressed && gripperHeldOpen) {
    servoGripper.write(GRIPPER_CLOSED_ANGLE);
    gripperHeldOpen = false;
  }

  // --- Push button: grab ---
  if (isPressed(PIN_GRAB_BUTTON)) {
    runGrab();
  }

  delay(20);
}
