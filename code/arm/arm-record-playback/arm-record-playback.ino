/*
  Switchyard: Robot arm, record and playback
  Written for Switchyard. Built on the arm-joystick-control sketch.

  What this does:
    You drive the arm with the joysticks, like in arm-joystick-control.
    Press the button on joystick 1 to START recording. Press it again to STOP.
    Press the button on joystick 2 to PLAY the recording once.
    Press either button while it plays to STOP the playback.

  The recording keeps up to 150 snapshots, one every 100 milliseconds (15 seconds).

  Hardware:
    Same as arm-joystick-control, plus:
    Joystick 1 button (SW) = D2      Joystick 2 button (SW) = D3

  Start with your hands OFF both joysticks. The sketch reads the
  resting position of each joystick when it starts.

  Library: "Adafruit PWM Servo Driver Library" by Adafruit (BSD license).
*/

#include <Adafruit_PWMServoDriver.h>

// ---------- Pins and channels ----------
const uint8_t PIN_JOY1_X = A0;
const uint8_t PIN_JOY1_Y = A1;
const uint8_t PIN_JOY2_X = A2;
const uint8_t PIN_JOY2_Y = A3;
const uint8_t PIN_RECORD_BUTTON = 2;    // Joystick 1 button
const uint8_t PIN_PLAY_BUTTON   = 3;    // Joystick 2 button

const uint8_t CHANNEL_BASE     = 0;
const uint8_t CHANNEL_SHOULDER = 1;
const uint8_t CHANNEL_ELBOW    = 2;
const uint8_t CHANNEL_GRIPPER  = 3;

// Position in the lists below: 0 = base, 1 = shoulder, 2 = elbow, 3 = gripper
const int JOINT_COUNT = 4;
const uint8_t JOINT_CHANNEL[JOINT_COUNT] = {CHANNEL_BASE, CHANNEL_SHOULDER, CHANNEL_ELBOW, CHANNEL_GRIPPER};

// ---------- Safe angle limits (degrees) ----------
// Use the same numbers you settled on in arm-joystick-control.
const int LIMIT_MIN[JOINT_COUNT] = {30, 60, 60, 70};
const int LIMIT_MAX[JOINT_COUNT] = {150, 120, 120, 110};

// If a joint moves the wrong way, change its 1 to -1.
const int DIRECTION[JOINT_COUNT] = {1, 1, 1, 1};

// ---------- Servo pulse settings ----------
const uint8_t PCA_ADDRESS = 0x40;
const float   SERVO_FREQUENCY_HZ = 50;
const int PULSE_AT_0_DEGREES   = 600;
const int PULSE_AT_180_DEGREES = 2400;

// ---------- Speed settings ----------
const int   START_ANGLE = 90;
const int   LOOP_DELAY_MS = 20;
const float MAX_DEGREES_PER_LOOP = 1.0;
const int   DEAD_ZONE = 80;

// ---------- Recording settings ----------
const int MAX_FRAMES = 150;             // 150 snapshots = 15 seconds
const unsigned long FRAME_TIME_MS = 100; // One snapshot every 100 milliseconds
const int BUTTON_WAIT_MS = 250;         // Wait after a button press so one press counts once

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(PCA_ADDRESS);

float angle[JOINT_COUNT];
int joystickCenter[JOINT_COUNT];
uint8_t joystickPin[JOINT_COUNT];

// The recording: for each snapshot, one angle per joint (0 to 180 fits in a byte).
uint8_t recording[MAX_FRAMES][JOINT_COUNT];
int frameCount = 0;                     // How many snapshots are saved

// The three modes the arm can be in.
const int MODE_DRIVE = 0;
const int MODE_RECORD = 1;
const int MODE_PLAY = 2;
int mode = MODE_DRIVE;

unsigned long lastFrameTime = 0;        // When we last saved a snapshot
unsigned long playStartTime = 0;        // When playback started
bool playbackSettled = false;           // True when the arm reached the first snapshot

void setServoAngle(uint8_t channel, int degrees) {
  int pulse = map(degrees, 0, 180, PULSE_AT_0_DEGREES, PULSE_AT_180_DEGREES);
  pwm.writeMicroseconds(channel, pulse);
}

int readAverage(uint8_t pin) {
  long total = 0;
  for (int i = 0; i < 16; i++) {
    total = total + analogRead(pin);
    delay(2);
  }
  return (int)(total / 16);
}

// Send the current angles to all four servos.
void sendAngles() {
  for (int j = 0; j < JOINT_COUNT; j++) {
    setServoAngle(JOINT_CHANNEL[j], (int)angle[j]);
  }
}

// Read the joysticks and move the angles a little.
void driveWithJoysticks() {
  for (int j = 0; j < JOINT_COUNT; j++) {
    int reading = analogRead(joystickPin[j]);
    int offset = reading - joystickCenter[j];

    float speed = 0;
    if (offset > DEAD_ZONE) {
      speed = (float)(offset - DEAD_ZONE) / (float)(512 - DEAD_ZONE) * MAX_DEGREES_PER_LOOP;
    } else if (offset < -DEAD_ZONE) {
      speed = (float)(offset + DEAD_ZONE) / (float)(512 - DEAD_ZONE) * MAX_DEGREES_PER_LOOP;
    }

    angle[j] = angle[j] + speed * DIRECTION[j];
    angle[j] = constrain(angle[j], (float)LIMIT_MIN[j], (float)LIMIT_MAX[j]);
  }
  sendAngles();
}

// A button is pressed when its pin reads LOW (INPUT_PULLUP).
bool recordButtonPressed() { return digitalRead(PIN_RECORD_BUTTON) == LOW; }
bool playButtonPressed()   { return digitalRead(PIN_PLAY_BUTTON) == LOW; }

void startRecording() {
  frameCount = 0;
  lastFrameTime = millis();
  mode = MODE_RECORD;
  Serial.println("Recording started. Press joystick 1 button to stop.");
}

void stopRecording() {
  mode = MODE_DRIVE;
  Serial.print("Recording stopped. Snapshots saved: ");
  Serial.println(frameCount);
}

void startPlayback() {
  if (frameCount < 2) {
    Serial.println("Nothing to play. Record first.");
    return;
  }
  playbackSettled = false;
  mode = MODE_PLAY;
  Serial.println("Playing. Press any joystick button to stop.");
}

void stopPlayback() {
  mode = MODE_DRIVE;
  Serial.println("Playback stopped.");
}

// Move the arm slowly toward the first snapshot before playing.
// Returns true when every joint has arrived.
bool moveToFirstSnapshot() {
  bool arrived = true;
  for (int j = 0; j < JOINT_COUNT; j++) {
    float goal = recording[0][j];
    float gap = goal - angle[j];
    if (gap > MAX_DEGREES_PER_LOOP) {
      angle[j] = angle[j] + MAX_DEGREES_PER_LOOP;
      arrived = false;
    } else if (gap < -MAX_DEGREES_PER_LOOP) {
      angle[j] = angle[j] - MAX_DEGREES_PER_LOOP;
      arrived = false;
    } else {
      angle[j] = goal;
    }
  }
  sendAngles();
  return arrived;
}

void setup() {
  Serial.begin(9600);

  pinMode(PIN_RECORD_BUTTON, INPUT_PULLUP);
  pinMode(PIN_PLAY_BUTTON, INPUT_PULLUP);

  joystickPin[0] = PIN_JOY1_X;   // base
  joystickPin[1] = PIN_JOY1_Y;   // shoulder
  joystickPin[2] = PIN_JOY2_Y;   // elbow
  joystickPin[3] = PIN_JOY2_X;   // gripper

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQUENCY_HZ);
  delay(10);

  for (int j = 0; j < JOINT_COUNT; j++) {
    joystickCenter[j] = readAverage(joystickPin[j]);
    angle[j] = START_ANGLE;
    setServoAngle(JOINT_CHANNEL[j], START_ANGLE);
  }

  Serial.println("Arm ready. Joystick 1 button = record, joystick 2 button = play.");
  Serial.println("To turn the arm off, unplug the 5 V power supply.");
}

void loop() {
  if (mode == MODE_DRIVE) {
    driveWithJoysticks();
    if (recordButtonPressed()) {
      startRecording();
      delay(BUTTON_WAIT_MS);
    } else if (playButtonPressed()) {
      startPlayback();
      delay(BUTTON_WAIT_MS);
    }
  }

  else if (mode == MODE_RECORD) {
    driveWithJoysticks();
    // Save a snapshot every FRAME_TIME_MS.
    if (millis() - lastFrameTime >= FRAME_TIME_MS) {
      lastFrameTime = millis();
      for (int j = 0; j < JOINT_COUNT; j++) {
        recording[frameCount][j] = (uint8_t)angle[j];
      }
      frameCount++;
    }
    if (recordButtonPressed() || frameCount >= MAX_FRAMES) {
      stopRecording();
      delay(BUTTON_WAIT_MS);
    }
  }

  else if (mode == MODE_PLAY) {
    if (recordButtonPressed() || playButtonPressed()) {
      stopPlayback();
      delay(BUTTON_WAIT_MS);
    } else if (!playbackSettled) {
      // First move slowly to where the recording starts.
      if (moveToFirstSnapshot()) {
        playbackSettled = true;
        playStartTime = millis();
      }
    } else {
      // Work out which two snapshots we are between and blend them.
      unsigned long elapsed = millis() - playStartTime;
      int frame = (int)(elapsed / FRAME_TIME_MS);
      if (frame >= frameCount - 1) {
        mode = MODE_DRIVE;               // Finished: hold the last position
        Serial.println("Playback finished.");
      } else {
        float blend = (float)(elapsed % FRAME_TIME_MS) / (float)FRAME_TIME_MS;
        for (int j = 0; j < JOINT_COUNT; j++) {
          float from = recording[frame][j];
          float to = recording[frame + 1][j];
          angle[j] = from + (to - from) * blend;
          angle[j] = constrain(angle[j], (float)LIMIT_MIN[j], (float)LIMIT_MAX[j]);
        }
        sendAngles();
      }
    }
  }

  delay(LOOP_DELAY_MS);
}
