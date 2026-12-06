/*
  Switchyard: Robot arm, joystick control
  Written for Switchyard.

  What this does:
    Two joysticks move the four joints of the arm.
    Joystick 1:  left/right = base turns,  up/down = shoulder
    Joystick 2:  up/down = elbow,  left/right = gripper
    Each joint has a safe angle limit so the arm cannot push against its stops.

  Hardware:
    Nano on the I/O shield + PCA9685 servo driver (SDA = A4, SCL = A5)
    Servo 0 = base, 1 = shoulder, 2 = elbow (MG996R), 3 = gripper (SG90)
    Joystick 1: VRx = A0, VRy = A1      Joystick 2: VRx = A2, VRy = A3

  Start with your hands OFF both joysticks. The sketch reads the
  resting position of each joystick when it starts.

  Library: "Adafruit PWM Servo Driver Library" by Adafruit (BSD license).
*/

#include <Adafruit_PWMServoDriver.h>

// ---------- Pins and channels ----------
const uint8_t PIN_JOY1_X = A0;   // Joystick 1 left/right
const uint8_t PIN_JOY1_Y = A1;   // Joystick 1 up/down
const uint8_t PIN_JOY2_X = A2;   // Joystick 2 left/right
const uint8_t PIN_JOY2_Y = A3;   // Joystick 2 up/down

const uint8_t CHANNEL_BASE     = 0;
const uint8_t CHANNEL_SHOULDER = 1;
const uint8_t CHANNEL_ELBOW    = 2;
const uint8_t CHANNEL_GRIPPER  = 3;

// Position in the lists below: 0 = base, 1 = shoulder, 2 = elbow, 3 = gripper
const int JOINT_COUNT = 4;
const uint8_t JOINT_CHANNEL[JOINT_COUNT] = {CHANNEL_BASE, CHANNEL_SHOULDER, CHANNEL_ELBOW, CHANNEL_GRIPPER};

// ---------- Safe angle limits (degrees) ----------
// These start small on purpose. Make them bigger only after Dad checks
// that the arm moves freely and nothing hums or grinds at the ends.
const int LIMIT_MIN[JOINT_COUNT] = {30, 60, 60, 70};
const int LIMIT_MAX[JOINT_COUNT] = {150, 120, 120, 110};

// ---------- Direction ----------
// If a joint moves the wrong way, change its 1 to -1.
const int DIRECTION[JOINT_COUNT] = {1, 1, 1, 1};

// ---------- Servo pulse settings ----------
const uint8_t PCA_ADDRESS = 0x40;
const float   SERVO_FREQUENCY_HZ = 50;
const int PULSE_AT_0_DEGREES   = 600;    // microseconds
const int PULSE_AT_180_DEGREES = 2400;   // microseconds

// ---------- Speed settings ----------
const int   START_ANGLE = 90;            // Same as the servo-center sketch
const int   LOOP_DELAY_MS = 20;          // The arm updates 50 times per second
const float MAX_DEGREES_PER_LOOP = 1.0;  // Fastest speed: 50 degrees per second
const int   DEAD_ZONE = 80;              // Joystick wiggle room around the middle (0 to 511)

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(PCA_ADDRESS);

float angle[JOINT_COUNT];                // Where each joint is now
int joystickCenter[JOINT_COUNT];         // Resting reading of each joystick direction
uint8_t joystickPin[JOINT_COUNT];        // Which analog pin moves each joint

void setServoAngle(uint8_t channel, int degrees) {
  int pulse = map(degrees, 0, 180, PULSE_AT_0_DEGREES, PULSE_AT_180_DEGREES);
  pwm.writeMicroseconds(channel, pulse);
}

// Average 16 readings of one analog pin.
int readAverage(uint8_t pin) {
  long total = 0;
  for (int i = 0; i < 16; i++) {
    total = total + analogRead(pin);
    delay(2);
  }
  return (int)(total / 16);
}

void setup() {
  Serial.begin(9600);

  // Joystick 1 left/right moves the base, up/down moves the shoulder.
  // Joystick 2 up/down moves the elbow, left/right moves the gripper.
  joystickPin[0] = PIN_JOY1_X;   // base
  joystickPin[1] = PIN_JOY1_Y;   // shoulder
  joystickPin[2] = PIN_JOY2_Y;   // elbow
  joystickPin[3] = PIN_JOY2_X;   // gripper

  // Start the PCA9685.
  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQUENCY_HZ);
  delay(10);

  // Read the resting position of every joystick direction.
  for (int j = 0; j < JOINT_COUNT; j++) {
    joystickCenter[j] = readAverage(joystickPin[j]);
    angle[j] = START_ANGLE;
    setServoAngle(JOINT_CHANNEL[j], START_ANGLE);
  }

  Serial.println("Arm ready. Move the joysticks slowly.");
  Serial.println("To turn the arm off, unplug the 5 V power supply.");
}

void loop() {
  for (int j = 0; j < JOINT_COUNT; j++) {
    int reading = analogRead(joystickPin[j]);
    int offset = reading - joystickCenter[j];   // Negative = one way, positive = the other

    float speed = 0;                            // Degrees to move in this loop
    if (offset > DEAD_ZONE) {
      speed = (float)(offset - DEAD_ZONE) / (float)(512 - DEAD_ZONE) * MAX_DEGREES_PER_LOOP;
    } else if (offset < -DEAD_ZONE) {
      speed = (float)(offset + DEAD_ZONE) / (float)(512 - DEAD_ZONE) * MAX_DEGREES_PER_LOOP;
    }

    // Move the joint, then keep it inside its safe limits.
    angle[j] = angle[j] + speed * DIRECTION[j];
    angle[j] = constrain(angle[j], (float)LIMIT_MIN[j], (float)LIMIT_MAX[j]);

    setServoAngle(JOINT_CHANNEL[j], (int)angle[j]);
  }

  delay(LOOP_DELAY_MS);
}
