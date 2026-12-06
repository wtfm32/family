/*
  Claw machine: joystick and button check.
  Written for Switchyard.

  What it does: it reads the joystick and the two buttons 5 times a second
  and prints the numbers in the Serial Monitor (9600 baud). It moves no
  servo, so it is safe to run with the servo power off.

  A joystick in the middle reads about 512. Pushed one way it goes toward 0,
  the other way toward 1023.

  The pin numbers match the designer's published code
  (LucaDiLorenzo98/claw_machine on GitHub). This sketch is written fresh
  and does not copy that code.
*/

// ---- Pins ----
const int PIN_JOY_X = A0;   // joystick left and right
const int PIN_JOY_Y = A1;   // joystick forward and back
const int PIN_BUTTON_A = 2; // joystick press (the code calls it SW)
const int PIN_BUTTON_B = 3; // the push button (the code calls it SW2)

void setup() {
  Serial.begin(9600);

  // INPUT_PULLUP means the pin reads HIGH when the button is not pressed
  // and LOW when it is pressed. The other button wire goes to GND.
  pinMode(PIN_BUTTON_A, INPUT_PULLUP);
  pinMode(PIN_BUTTON_B, INPUT_PULLUP);
}

void loop() {
  int joyX = analogRead(PIN_JOY_X);
  int joyY = analogRead(PIN_JOY_Y);
  bool buttonAPressed = (digitalRead(PIN_BUTTON_A) == LOW);
  bool buttonBPressed = (digitalRead(PIN_BUTTON_B) == LOW);

  Serial.print("X: ");
  Serial.print(joyX);
  Serial.print("  Y: ");
  Serial.print(joyY);
  Serial.print("  Joystick press (pin 2): ");
  Serial.print(buttonAPressed ? "PRESSED" : "not pressed");
  Serial.print("  Push button (pin 3): ");
  Serial.println(buttonBPressed ? "PRESSED" : "not pressed");

  delay(200);
}
