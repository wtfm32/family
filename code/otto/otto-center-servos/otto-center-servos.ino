// ---------------------------------------------------------------
// Otto: center the servos
// Written for Switchyard.
//
// What this does:
//   Moves each of the 4 servos to 90 degrees (the middle of its
//   turn), one at a time, 1 second apart. It prints a message
//   for each one. Then it holds all 4 at 90 degrees.
//
// When to use it:
//   BEFORE you put any horn on a servo. A servo that is at 90
//   degrees lets the leg or foot start in the right place.
//
// Do not turn a servo shaft by hand. That can break its gears.
//
// This sketch uses the Servo library that comes with Arduino IDE.
// It does not need the OttoDIYLib library.
// ---------------------------------------------------------------

#include <Servo.h>

// Shield pins for each servo. These are the same pins that
// OttoDIYLib uses in its examples.
const int LEFT_LEG_PIN   = 2;   // servo labeled LL
const int RIGHT_LEG_PIN  = 3;   // servo labeled RL
const int LEFT_FOOT_PIN  = 4;   // servo labeled LF
const int RIGHT_FOOT_PIN = 5;   // servo labeled RF

// 90 degrees is the middle of the 0 to 180 degree turn.
const int CENTER_ANGLE = 90;

// How long to wait after each servo moves, in milliseconds.
const int WAIT_MS = 1000;

Servo leftLeg;
Servo rightLeg;
Servo leftFoot;
Servo rightFoot;

void setup() {
  // Start the Serial Monitor connection. Use 9600 baud.
  Serial.begin(9600);
  Serial.println("Otto center test starting.");

  // Move the servos one at a time. One at a time uses less
  // power than all four at once, which helps on USB power.
  Serial.println("Servo LL (left leg, pin 2) to 90 degrees.");
  leftLeg.attach(LEFT_LEG_PIN);
  leftLeg.write(CENTER_ANGLE);
  delay(WAIT_MS);

  Serial.println("Servo RL (right leg, pin 3) to 90 degrees.");
  rightLeg.attach(RIGHT_LEG_PIN);
  rightLeg.write(CENTER_ANGLE);
  delay(WAIT_MS);

  Serial.println("Servo LF (left foot, pin 4) to 90 degrees.");
  leftFoot.attach(LEFT_FOOT_PIN);
  leftFoot.write(CENTER_ANGLE);
  delay(WAIT_MS);

  Serial.println("Servo RF (right foot, pin 5) to 90 degrees.");
  rightFoot.attach(RIGHT_FOOT_PIN);
  rightFoot.write(CENTER_ANGLE);
  delay(WAIT_MS);

  Serial.println("DONE: all 4 servos are at 90 degrees.");
  Serial.println("Unplug USB now. Do not turn the shafts by hand.");
}

void loop() {
  // Nothing to do here. The servos stay at 90 degrees.
}
