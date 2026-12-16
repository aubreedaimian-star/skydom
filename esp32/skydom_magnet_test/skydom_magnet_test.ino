/*
  SKYDOM - MAGNET DRAG TEST
  =========================
  One job: move the arm and find out whether the magnet actually drags the
  plane across the plate, and how fast it can move before the magnet slips.

  Nothing else runs. No Wi-Fi, no DFPlayer, no LED strip. That matters: the
  rings pull over an amp, and a servo browning out on a shared 5 V rail looks
  exactly like a servo that is too weak. If the arm moves here but not in the
  full firmware, your problem is POWER, not torque.

  Board: ESP32 Dev Module.   Library: ESP32Servo.
  Wiring: signal -> GPIO18, red -> 5 V, brown/black -> GND.
          Servo 5 V should come from the supply, NOT the ESP32's pin.

  SERIAL MONITOR, 115200 baud:
     w        start / stop the slow sweep
     0-180    park the arm at that angle (type the number, press Enter)
     +        faster  (less delay per degree)
     -        slower  (more delay per degree - use this if the magnet slips)
     [  ]     set the sweep's low / high end to the arm's current angle
     c        centre at 90
     ?        this help

  HOW TO USE IT
    1. Type w. Watch the PLANE, not the arm.
    2. If the plane follows: press + until it stops following. That speed is
       your limit. Then back off one step and note the number.
    3. If the plane never follows at any speed, the magnets are too far apart
       or too weak - that is a mechanical fix, not a code one.
*/

#include <ESP32Servo.h>

const int PIN_SERVO = 18;
const int MIN_US = 500, MAX_US = 2400;

Servo servo;
int  pos = 90, dir = 1;
int  lo = 0, hi = 180;
int  stepMs = 40;            // ms per degree. BIGGER = SLOWER = less likely to slip.
bool sweeping = false;
unsigned long lastStep = 0;

void help() {
  Serial.println();
  Serial.println("  --- magnet drag test ---");
  Serial.println("   w  sweep on/off      0-180  park at that angle");
  Serial.printf ("   +  faster   -  slower     (now %d ms/deg)\n", stepMs);
  Serial.printf ("   [  low end = %d      ]  high end = %d\n", lo, hi);
  Serial.println("   c  centre 90         ?  this help");
  Serial.println("  Watch the PLANE, not the arm.");
  Serial.println();
}

void goTo(int a) {
  a = constrain(a, 0, 180);
  // step there gently rather than jumping, or the magnet lets go on the way
  while (pos != a) { pos += (a > pos) ? 1 : -1; servo.write(pos); delay(stepMs); }
  Serial.printf("arm at %d\n", pos);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== SKYDOM magnet drag test ===");

  ESP32PWM::allocateTimer(0); ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2); ESP32PWM::allocateTimer(3);
  servo.setPeriodHertz(50);
  int ch = servo.attach(PIN_SERVO, MIN_US, MAX_US);
  Serial.printf("attach GPIO%d -> %s (channel %d)\n",
                PIN_SERVO, ch > 0 ? "OK" : "FAILED", ch);
  if (ch <= 0) Serial.println("FAILED means no PWM channel. Nothing below will move.");

  servo.write(90); pos = 90;
  delay(400);
  Serial.println("Centring done. If the horn did not twitch just now, it is power or wiring.");
  help();
}

void loop() {
  if (Serial.available()) {
    String c = Serial.readStringUntil('\n'); c.trim();
    if      (c == "?") help();
    else if (c == "w") { sweeping = !sweeping; Serial.printf("sweep %s\n", sweeping ? "ON" : "off"); }
    else if (c == "c") { sweeping = false; goTo(90); }
    else if (c == "+") { stepMs = max(4,   stepMs - 6); Serial.printf("%d ms/deg\n", stepMs); }
    else if (c == "-") { stepMs = min(200, stepMs + 6); Serial.printf("%d ms/deg\n", stepMs); }
    else if (c == "[") { lo = pos; Serial.printf("low end = %d\n", lo); }
    else if (c == "]") { hi = pos; Serial.printf("high end = %d\n", hi); }
    else if (c.length() && c[0] >= '0' && c[0] <= '9') { sweeping = false; goTo(c.toInt()); }
  }

  if (sweeping && millis() - lastStep >= (unsigned long)stepMs) {
    lastStep = millis();
    pos += dir;
    if (pos >= hi) { pos = hi; dir = -1; }
    if (pos <= lo) { pos = lo; dir =  1; }
    servo.write(pos);
  }
}
