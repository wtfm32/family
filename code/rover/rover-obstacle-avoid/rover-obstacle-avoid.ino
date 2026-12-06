/*
  Rover obstacle avoid
  Written for Switchyard.
  Uses the Adafruit Motor Shield library (AFMotor, public domain,
  copyright Adafruit Industries LLC) and the Arduino Servo library.

  What this sketch does:
    1. The sensor looks straight ahead and measures the distance.
    2. If the way is clear, the rover drives forward.
    3. If something is closer than STOP_DISTANCE_CM, the rover stops,
       backs up a little, looks left, looks right, and turns toward the
       side with more room. Then it goes back to step 1.

  Open the Serial Monitor (speed 9600 baud) to see the distances.

  FIRST RUN: DRIVING_ON is false. The wheels stay still and the sensor
  only looks around. Change it to true when you are ready to drive.

  Wheel names and shield ports:
    Left front  = M1      Right front = M3
    Left rear   = M2      Right rear  = M4
  Front = the end of the rover with the servo.

  Wires to the HC-SR04 sensor:
    VCC to 5V, GND to GND, Trig to A0, Echo to A1.

  Board: Arduino Uno. Shield: L293D motor shield (Adafruit Motor Shield v1 style).
*/

#include <AFMotor.h>   // Adafruit Motor Shield library (version 1)
#include <Servo.h>     // Built into the Arduino IDE

// ---------- Settings you can change ----------
const bool DRIVING_ON = false;        // false = wheels stay still. true = rover drives.
const int DRIVE_SPEED = 200;          // Speed when driving forward (0 to 255)
const int TURN_SPEED = 220;           // Speed when turning (0 to 255)
const int STOP_DISTANCE_CM = 25;      // Stop when something is closer than this
const int BACK_UP_TIME_MS = 400;      // How long to back up after stopping
const int TURN_TIME_MS = 450;         // How long to turn. Longer = bigger turn.
const int SERVO_MIDDLE = 90;          // Angle that points straight ahead
const int SERVO_LEFT = 150;           // Angle that points to the rover's left
const int SERVO_RIGHT = 30;           // Angle that points to the rover's right
const int SERVO_SETTLE_MS = 600;      // Time for the servo to finish turning

// ---------- Pins ----------
const int SERVO_PIN = 9;              // Shield header "Servo 1" uses Uno pin 9
const int TRIG_PIN = A0;              // HC-SR04 Trig
const int ECHO_PIN = A1;              // HC-SR04 Echo

// ---------- Sensor limits ----------
const int NO_ECHO_CM = 400;           // Number we use when the sensor hears no echo
const unsigned long ECHO_TIMEOUT_US = 25000UL;  // Stop waiting after 25 milliseconds

// ---------- The four wheels ----------
AF_DCMotor leftFront(1);    // port M1
AF_DCMotor leftRear(2);     // port M2
AF_DCMotor rightFront(3);   // port M3
AF_DCMotor rightRear(4);    // port M4

Servo sensorServo;

// ---------- Wheel helpers ----------

// Sets the speed of all four wheels.
void setAllSpeeds(int speed) {
  leftFront.setSpeed(speed);
  leftRear.setSpeed(speed);
  rightFront.setSpeed(speed);
  rightRear.setSpeed(speed);
}

// Stops all four wheels.
void stopWheels() {
  leftFront.run(RELEASE);
  leftRear.run(RELEASE);
  rightFront.run(RELEASE);
  rightRear.run(RELEASE);
}

// Drives all four wheels forward.
void driveForward() {
  if (!DRIVING_ON) return;
  setAllSpeeds(DRIVE_SPEED);
  leftFront.run(FORWARD);
  leftRear.run(FORWARD);
  rightFront.run(FORWARD);
  rightRear.run(FORWARD);
}

// Drives all four wheels backward.
void driveBackward() {
  if (!DRIVING_ON) return;
  setAllSpeeds(DRIVE_SPEED);
  leftFront.run(BACKWARD);
  leftRear.run(BACKWARD);
  rightFront.run(BACKWARD);
  rightRear.run(BACKWARD);
}

// Spins the rover to the left: left wheels backward, right wheels forward.
void turnLeft() {
  if (!DRIVING_ON) return;
  setAllSpeeds(TURN_SPEED);
  leftFront.run(BACKWARD);
  leftRear.run(BACKWARD);
  rightFront.run(FORWARD);
  rightRear.run(FORWARD);
}

// Spins the rover to the right: left wheels forward, right wheels backward.
void turnRight() {
  if (!DRIVING_ON) return;
  setAllSpeeds(TURN_SPEED);
  leftFront.run(FORWARD);
  leftRear.run(FORWARD);
  rightFront.run(BACKWARD);
  rightRear.run(BACKWARD);
}

// ---------- Sensor helper ----------

// Measures the distance in centimeters with the HC-SR04.
// Returns NO_ECHO_CM when no echo comes back.
int readDistanceCm() {
  // Send a 10 microsecond pulse on Trig.
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Time how long Echo stays HIGH.
  unsigned long echoTime = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (echoTime == 0) {
    return NO_ECHO_CM;
  }

  // Sound travels about 0.034 centimeters per microsecond.
  // The pulse goes out and back, so divide by 2.
  int distance = (int)(echoTime * 0.034 / 2);
  return distance;
}

// Turns the servo to an angle, waits, then measures the distance.
int lookAt(int angle) {
  sensorServo.write(angle);
  delay(SERVO_SETTLE_MS);
  return readDistanceCm();
}

// ---------- Main program ----------

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  stopWheels();

  sensorServo.attach(SERVO_PIN);
  sensorServo.write(SERVO_MIDDLE);

  Serial.println("Rover obstacle avoid. Starting in 3 seconds.");
  if (!DRIVING_ON) {
    Serial.println("DRIVING_ON is false. The wheels will not move.");
  }
  delay(3000);
}

void loop() {
  // Look straight ahead.
  int ahead = readDistanceCm();
  Serial.print("Ahead: ");
  Serial.print(ahead);
  Serial.println(" cm");

  if (ahead > STOP_DISTANCE_CM) {
    // The way is clear. Keep driving.
    driveForward();
    delay(60);
    return;
  }

  // Something is close. Stop and back up a little.
  Serial.println("Obstacle! Stopping.");
  stopWheels();
  driveBackward();
  delay(BACK_UP_TIME_MS);
  stopWheels();

  // Look left, then right.
  int leftDistance = lookAt(SERVO_LEFT);
  int rightDistance = lookAt(SERVO_RIGHT);
  sensorServo.write(SERVO_MIDDLE);
  Serial.print("Left: ");
  Serial.print(leftDistance);
  Serial.print(" cm   Right: ");
  Serial.print(rightDistance);
  Serial.println(" cm");

  // Turn toward the side with more room.
  if (leftDistance > rightDistance) {
    Serial.println("Turning left.");
    turnLeft();
  } else {
    Serial.println("Turning right.");
    turnRight();
  }
  delay(TURN_TIME_MS);
  stopWheels();

  // Wait for the servo to finish turning back to the middle.
  delay(SERVO_SETTLE_MS);
}
