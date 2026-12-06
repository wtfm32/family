// ---------------------------------------------------------------
// Otto: walk and avoid obstacles
// Written for Switchyard.
// Based on the Otto_avoid example in OttoDIYLib
// (GPL-3.0, https://github.com/OttoDIY/OttoDIYLib).
// Changes from the example: pins and the stop distance are named
// constants, the sensor wait has a time limit, and a reading of
// 0 (no echo) counts as "nothing close".
//
// What this does:
//   Otto walks forward one step at a time. Before each step it
//   measures the distance in front with the HC-SR04 sensor.
//   If something is closer than STOP_DISTANCE_CM, Otto makes a
//   sound, walks backward 2 steps, turns left 3 steps, and goes on.
//
// Use Otto on the FLOOR. Otto cannot see the edge of a table.
// ---------------------------------------------------------------

#include <Otto.h>

Otto Otto;  // This line makes the robot. We call it Otto.

// Shield pins (same as the OttoDIYLib examples).
const int LEFT_LEG_PIN   = 2;
const int RIGHT_LEG_PIN  = 3;
const int LEFT_FOOT_PIN  = 4;
const int RIGHT_FOOT_PIN = 5;
const int BUZZER_PIN     = 13;
const int TRIGGER_PIN    = 8;   // HC-SR04 Trig
const int ECHO_PIN       = 9;   // HC-SR04 Echo

// Otto backs away when something is closer than this many centimeters.
const long STOP_DISTANCE_CM = 15;

// Stop waiting for the sensor after 30000 microseconds (30 ms).
const unsigned long ECHO_TIMEOUT_US = 30000UL;

// Measure the distance in front of Otto, in centimeters.
// Returns 0 if no echo came back in time.
long measureDistanceCm() {
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER_PIN, HIGH);   // Send a 10 microsecond pulse.
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);

  unsigned long echoTime = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  return echoTime / 58;              // Sound travel time to centimeters.
}

void setup() {
  Otto.init(LEFT_LEG_PIN, RIGHT_LEG_PIN, LEFT_FOOT_PIN, RIGHT_FOOT_PIN, true, BUZZER_PIN);
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Otto.home();
  delay(500);
  Otto.sing(S_connection);   // Wake-up sound.
  delay(1000);               // Wait 1 second, then start walking.
}

void loop() {
  long distance = measureDistanceCm();

  // distance 0 means "no echo", so nothing is close.
  if (distance > 0 && distance <= STOP_DISTANCE_CM) {
    Otto.sing(S_surprise);              // Make a surprised sound.
    Otto.walk(2, 1000, BACKWARD);       // Walk backward 2 steps.
    Otto.turn(3, 1000, LEFT);           // Turn left 3 steps.
  }

  Otto.walk(1, 1000, FORWARD);          // Walk forward 1 step.
}
