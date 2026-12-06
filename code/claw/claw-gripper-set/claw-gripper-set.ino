/*
  Claw machine: set the gripper servo to CLOSED.
  Written for Switchyard.

  What it does: it moves the small gripper servo (SG90) to the CLOSED angle
  and then holds it there. You run this once before you attach the gripper
  gear, so the gear and the servo start at the same position.

  The pin number and the angle match the designer's published code
  (LucaDiLorenzo98/claw_machine on GitHub). This sketch is written fresh
  and does not copy that code.
*/

#include <Servo.h>

// The gripper servo signal wire is plugged into this Nano pin.
const int GRIPPER_PIN = 8;

// The angle that means "closed". 0 degrees is the designer's closed angle.
const int GRIPPER_CLOSED_ANGLE = 0;

Servo gripperServo;

void setup() {
  // Tell the servo library which pin the gripper servo uses.
  gripperServo.attach(GRIPPER_PIN);

  // Move the gripper servo to the closed angle. It holds this angle after that.
  gripperServo.write(GRIPPER_CLOSED_ANGLE);
}

void loop() {
  // Nothing else to do. The servo stays at the closed angle.
}
