/*
  Claw machine: servo check and stop trim.
  Written for Switchyard.

  What it does: it tests the 4 spinning servos (continuous servos) and the
  1 gripper servo, one at a time, and prints what it is doing in the Serial
  Monitor (9600 baud).

  For each spinning servo: stop for 3 seconds, spin one way for 1 second,
  stop for 1 second, spin the other way for 1 second, then stop again.
  A spinning servo that creeps slowly when it should stop needs a different
  STOP number. Change the number for that servo below, upload again and watch.

  The pin numbers match the designer's published code
  (LucaDiLorenzo98/claw_machine on GitHub). This sketch is written fresh
  and does not copy that code.
*/

#include <Servo.h>

// ---- Pins: where each servo signal wire is plugged into the Nano ----
const int PIN_Y1 = 6;       // spinning servo, front to back, left side
const int PIN_Y2 = 4;       // spinning servo, front to back, right side
const int PIN_X = 5;        // spinning servo, left to right
const int PIN_Z = 7;        // spinning servo, winch that lowers the gripper
const int PIN_GRIPPER = 8;  // gripper servo (SG90)

// ---- Stop numbers ----
// 90 should stop a spinning servo. If one creeps, try 88, 89, 91 or 92.
const int STOP_Y1 = 90;
const int STOP_Y2 = 90;
const int STOP_X = 90;
const int STOP_Z = 90;

// How far from the stop number to go when spinning. 30 is slow, 90 is full speed.
const int TEST_SPEED = 30;

// Gripper angles (degrees).
const int GRIPPER_CLOSED_ANGLE = 0;
const int GRIPPER_OPEN_ANGLE = 140;

Servo servoY1;
Servo servoY2;
Servo servoX;
Servo servoZ;
Servo servoGripper;

// Test one spinning servo: stop, one way, stop, other way, stop.
void testSpinningServo(const char* name, Servo &servo, int stopValue) {
  Serial.print("Testing: ");
  Serial.println(name);

  Serial.println("  Stopped for 3 seconds. It should not move.");
  servo.write(stopValue);
  delay(3000);

  Serial.println("  Spinning one way for 1 second.");
  servo.write(stopValue + TEST_SPEED);
  delay(1000);

  Serial.println("  Stopped for 1 second.");
  servo.write(stopValue);
  delay(1000);

  Serial.println("  Spinning the other way for 1 second.");
  servo.write(stopValue - TEST_SPEED);
  delay(1000);

  Serial.println("  Stopped.");
  servo.write(stopValue);
  delay(1000);
}

// Test the gripper servo: open, wait, close, wait.
void testGripper() {
  Serial.println("Testing: gripper servo");

  Serial.println("  Opening for 2 seconds.");
  servoGripper.write(GRIPPER_OPEN_ANGLE);
  delay(2000);

  Serial.println("  Closing for 2 seconds.");
  servoGripper.write(GRIPPER_CLOSED_ANGLE);
  delay(2000);
}

void setup() {
  Serial.begin(9600);

  servoY1.attach(PIN_Y1);
  servoY2.attach(PIN_Y2);
  servoX.attach(PIN_X);
  servoZ.attach(PIN_Z);
  servoGripper.attach(PIN_GRIPPER);

  // Start with every spinning servo stopped and the gripper closed.
  servoY1.write(STOP_Y1);
  servoY2.write(STOP_Y2);
  servoX.write(STOP_X);
  servoZ.write(STOP_Z);
  servoGripper.write(GRIPPER_CLOSED_ANGLE);

  Serial.println("Claw servo check starting in 3 seconds.");
  delay(3000);
}

void loop() {
  testSpinningServo("Y1 (pin 6)", servoY1, STOP_Y1);
  testSpinningServo("Y2 (pin 4)", servoY2, STOP_Y2);
  testSpinningServo("X (pin 5)", servoX, STOP_X);
  testSpinningServo("Z winch (pin 7)", servoZ, STOP_Z);
  testGripper();

  Serial.println("Round finished. Starting again in 5 seconds.");
  delay(5000);
}
