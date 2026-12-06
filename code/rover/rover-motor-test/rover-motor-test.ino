/*
  Rover motor test
  Written for Switchyard.
  Uses the Adafruit Motor Shield library (AFMotor, public domain,
  copyright Adafruit Industries LLC) and the Arduino Servo library.

  What this sketch does:
    1. Waits 5 seconds so you can step back from the rover.
    2. Runs each wheel on its own: forward 2 seconds, stop 1 second,
       backward 2 seconds, stop 1 second.
    3. Turns the sensor servo to the middle, then left, then right,
       then back to the middle.
    4. Waits 3 seconds and starts again from step 2.

  Open the Serial Monitor (speed 9600 baud) to see which wheel is running.

  Wheel names and shield ports:
    Left front  = M1      Right front = M3
    Left rear   = M2      Right rear  = M4
  Front = the end of the rover with the servo.
  Left = your left hand when you stand behind the rover and face the front.

  Board: Arduino Uno. Shield: L293D motor shield (Adafruit Motor Shield v1 style).
*/

#include <AFMotor.h>   // Adafruit Motor Shield library (version 1)
#include <Servo.h>     // Built into the Arduino IDE

// ---------- Settings you can change ----------
const int WHEEL_SPEED = 200;          // 0 is stopped, 255 is full speed
const int SERVO_PIN = 9;              // Shield header "Servo 1" uses Uno pin 9
const int SERVO_MIDDLE = 90;          // Angle that points straight ahead
const int SERVO_LEFT = 150;           // Angle that points to the rover's left
const int SERVO_RIGHT = 30;           // Angle that points to the rover's right
const int RUN_TIME_MS = 2000;         // How long each wheel runs
const int PAUSE_TIME_MS = 1000;       // How long each wheel rests

// ---------- The four wheels ----------
AF_DCMotor leftFront(1);    // port M1
AF_DCMotor leftRear(2);     // port M2
AF_DCMotor rightFront(3);   // port M3
AF_DCMotor rightRear(4);    // port M4

Servo sensorServo;

// Runs one wheel: forward, stop, backward, stop.
void testWheel(AF_DCMotor &wheel, const char *name) {
  Serial.print(name);
  Serial.println(" wheel: forward");
  wheel.setSpeed(WHEEL_SPEED);
  wheel.run(FORWARD);
  delay(RUN_TIME_MS);

  Serial.print(name);
  Serial.println(" wheel: stop");
  wheel.run(RELEASE);
  delay(PAUSE_TIME_MS);

  Serial.print(name);
  Serial.println(" wheel: backward");
  wheel.run(BACKWARD);
  delay(RUN_TIME_MS);

  Serial.print(name);
  Serial.println(" wheel: stop");
  wheel.run(RELEASE);
  delay(PAUSE_TIME_MS);
}

// Turns the sensor servo: middle, left, right, middle.
void testServo() {
  Serial.println("Servo: middle");
  sensorServo.write(SERVO_MIDDLE);
  delay(1000);
  Serial.println("Servo: left");
  sensorServo.write(SERVO_LEFT);
  delay(1000);
  Serial.println("Servo: right");
  sensorServo.write(SERVO_RIGHT);
  delay(1500);
  Serial.println("Servo: middle");
  sensorServo.write(SERVO_MIDDLE);
  delay(1000);
}

void setup() {
  Serial.begin(9600);
  Serial.println("Rover motor test. Starting in 5 seconds.");

  // Make sure every wheel is stopped.
  leftFront.run(RELEASE);
  leftRear.run(RELEASE);
  rightFront.run(RELEASE);
  rightRear.run(RELEASE);

  // Point the sensor servo straight ahead.
  sensorServo.attach(SERVO_PIN);
  sensorServo.write(SERVO_MIDDLE);

  delay(5000);
}

void loop() {
  testWheel(leftFront, "Left front (M1)");
  testWheel(leftRear, "Left rear (M2)");
  testWheel(rightFront, "Right front (M3)");
  testWheel(rightRear, "Right rear (M4)");
  testServo();
  Serial.println("Done. Starting again in 3 seconds.");
  delay(3000);
}
