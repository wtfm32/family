// ---------------------------------------------------------------
// Otto: first dance
// Written for Switchyard.
// Uses the OttoDIYLib library (GPL-3.0, https://github.com/OttoDIY/OttoDIYLib).
// The pin numbers match the OttoDIYLib examples (Otto_allmoves).
//
// What this does:
//   1. Loads the saved servo trims (made by the calibration sketch).
//   2. Plays a wake-up sound.
//   3. Does a dance made of 8 moves.
//   4. Goes back to the rest position and plays a happy sound.
//   To dance again, press the reset button on the Nano
//   or switch the battery holder OFF and ON.
//
// Put Otto on the floor or a big table before you start.
// ---------------------------------------------------------------

#include <Otto.h>

Otto Otto;  // This line makes the robot. We call it Otto.

// Shield pins. Each name matches a servo or the buzzer.
const int LEFT_LEG_PIN   = 2;
const int RIGHT_LEG_PIN  = 3;
const int LEFT_FOOT_PIN  = 4;
const int RIGHT_FOOT_PIN = 5;
const int BUZZER_PIN     = 13;

// The speed of a move is its "period" in milliseconds.
// A bigger number is a slower move.
const int SLOW_MS   = 1400;
const int NORMAL_MS = 1000;

void setup() {
  // true means: load the saved trims from the Nano's memory.
  Otto.init(LEFT_LEG_PIN, RIGHT_LEG_PIN, LEFT_FOOT_PIN, RIGHT_FOOT_PIN, true, BUZZER_PIN);

  Otto.home();               // Stand in the rest position.
  delay(500);
  Otto.sing(S_connection);   // Wake-up sound.
  delay(500);

  // ----- The dance. Each line is one move. -----
  Otto.walk(2, NORMAL_MS, FORWARD);         // Move 1: walk 2 steps forward
  Otto.turn(2, SLOW_MS, LEFT);              // Move 2: turn left 2 steps
  Otto.bend(1, SLOW_MS, LEFT);              // Move 3: bend to the left
  Otto.bend(1, SLOW_MS, RIGHT);             // Move 4: bend to the right
  Otto.shakeLeg(1, SLOW_MS, RIGHT);         // Move 5: shake the right leg
  Otto.moonwalker(2, NORMAL_MS, 20, LEFT);  // Move 6: moonwalk
  Otto.swing(2, NORMAL_MS, 20);             // Move 7: swing side to side
  Otto.updown(2, NORMAL_MS, 20);            // Move 8: go up and down

  Otto.home();               // Back to the rest position.
  delay(300);
  Otto.sing(S_happy);        // Happy sound at the end.
}

void loop() {
  // Nothing here. The dance runs one time in setup().
}
