/*
  Switchyard: Robot arm, servo center
  Written for Switchyard.

  What this does:
    Moves all 4 servos to the middle (90 degrees) and holds them there.
    Run this BEFORE you put the servo horns on the arm.

  Hardware:
    Nano (on the I/O shield) + PCA9685 servo driver
    PCA9685 SDA to Nano A4, SCL to Nano A5 (I2C)
    Servo 0 = base (MG996R), 1 = shoulder (MG996R),
    2 = elbow (MG996R), 3 = gripper (SG90)
    Servos get their power from the 5 V 6 A supply at the PCA9685 V+ terminal.

  Library: "Adafruit PWM Servo Driver Library" by Adafruit (BSD license).
  Install it in Arduino IDE: Sketch > Include Library > Manage Libraries.
*/

#include <Adafruit_PWMServoDriver.h>

// ---- Settings you can read (do not change them yet) ----
const uint8_t PCA_ADDRESS = 0x40;        // I2C address of the PCA9685 (default)
const float   SERVO_FREQUENCY_HZ = 50;   // Hobby servos expect 50 pulses per second

// Pulse length in microseconds for 0 degrees and 180 degrees.
// 600 and 2400 stay a little inside the servo's full range on purpose.
const int PULSE_AT_0_DEGREES   = 600;
const int PULSE_AT_180_DEGREES = 2400;

// Which PCA9685 channel each servo is plugged into.
const uint8_t CHANNEL_BASE     = 0;
const uint8_t CHANNEL_SHOULDER = 1;
const uint8_t CHANNEL_ELBOW    = 2;
const uint8_t CHANNEL_GRIPPER  = 3;

const int CENTER_ANGLE = 90;             // The middle of the servo's turn

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(PCA_ADDRESS);

// Turn an angle (0 to 180) into a pulse length and send it to one channel.
void setServoAngle(uint8_t channel, int angle) {
  int pulse = map(angle, 0, 180, PULSE_AT_0_DEGREES, PULSE_AT_180_DEGREES);
  pwm.writeMicroseconds(channel, pulse);
}

void setup() {
  Serial.begin(9600);

  // Start the PCA9685.
  pwm.begin();
  pwm.setOscillatorFrequency(27000000);   // Typical clock speed of the chip
  pwm.setPWMFreq(SERVO_FREQUENCY_HZ);
  delay(10);

  // Move all four servos to the middle.
  setServoAngle(CHANNEL_BASE, CENTER_ANGLE);
  setServoAngle(CHANNEL_SHOULDER, CENTER_ANGLE);
  setServoAngle(CHANNEL_ELBOW, CENTER_ANGLE);
  setServoAngle(CHANNEL_GRIPPER, CENTER_ANGLE);

  Serial.println("All 4 servos set to 90 degrees (center).");
  Serial.println("To turn the servos off, unplug the 5 V power supply.");
}

void loop() {
  // Send the center position again every half second so the servos hold it.
  setServoAngle(CHANNEL_BASE, CENTER_ANGLE);
  setServoAngle(CHANNEL_SHOULDER, CENTER_ANGLE);
  setServoAngle(CHANNEL_ELBOW, CENTER_ANGLE);
  setServoAngle(CHANNEL_GRIPPER, CENTER_ANGLE);
  delay(500);
}
