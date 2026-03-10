#include <ESP32Servo.h>

// --- Receiver Input Pins ---
const int chPins[] = {34, 35, 32, 33, 25, 26, 27, 14}; 
int chValues[8];

// --- Motor Pins (Cytron MDD20A + Gripper) ---
#define L_PWM 23
#define L_DIR 22
#define R_PWM 19
#define R_DIR 18
#define GRIP_PWM 12
#define GRIP_DIR 13

// --- Servo Pins ---
#define PIN_SERVO1 21
#define PIN_SERVO2 17

// --- Relay Control Pins ---
const int relayPins[] = {2, 4, 16}; 

Servo servo1, servo2;
unsigned long lastPrintTime = 0;

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 8; i++) {
    pinMode(chPins[i], INPUT);
    chValues[i] = 1500; 
  }

  pinMode(L_PWM, OUTPUT); pinMode(L_DIR, OUTPUT);
  pinMode(R_PWM, OUTPUT); pinMode(R_DIR, OUTPUT);
  pinMode(GRIP_PWM, OUTPUT); pinMode(GRIP_DIR, OUTPUT);

  // Relays: HIGH = OFF for Active-Low modules
  for (int i = 0; i < 3; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH); 
  }

  // Attach Servos: 360 servos use these bounds for speed control
  servo1.attach(PIN_SERVO1, 500, 2400);
  servo2.attach(PIN_SERVO2, 500, 2400);

  Serial.println("--- 360 SERVO SYSTEM INITIALIZED ---");
}

void loop() {
  // 1. Read all 8 Channels
  for (int i = 0; i < 8; i++) {
    long pulse = pulseIn(chPins[i], HIGH, 25000); 
    if (pulse > 900 && pulse < 2100) chValues[i] = pulse; 
  }

  // 2. Base Speed Management (CH3)
  float speedFactor = map(chValues[2], 1000, 2000, 0, 100) / 100.0;
  speedFactor = constrain(speedFactor, 0.0, 1.0);

  // 3. Drive & Pivot Logic (CH1 & CH2)
  int steer = map(chValues[0], 1000, 2000, -255, 255);
  int throttle = map(chValues[1], 1000, 2000, -255, 255);
  
  if (abs(steer) < 25) steer = 0;
  if (abs(throttle) < 25) throttle = 0;

  int lSpd = (throttle + steer) * speedFactor;
  int rSpd = (throttle - steer) * speedFactor;

  controlMotor(L_PWM, L_DIR, constrain(lSpd, -255, 255));
  controlMotor(R_PWM, R_DIR, constrain(rSpd, -255, 255));

  // 4. Gripper Motor (CH4)
  int gVal = map(chValues[3], 1000, 2000, -255, 255);
  if (abs(gVal) < 40) gVal = 0; 
  controlMotor(GRIP_PWM, GRIP_DIR, gVal);

  // 5. 360 SERVO LOGIC (The Modification)
  // SWC (CH7) determines the SPEED and DIRECTION pulse
  int activePulse = 1500; // Default is stop
  if (chValues[6] > 1750) activePulse = 1850;      // Continuous CW Rotation
  else if (chValues[6] < 1250) activePulse = 1150; // Continuous CCW Rotation

  // SWA (CH5) toggles Servo 1
  if (chValues[4] > 1500) servo1.writeMicroseconds(activePulse);
  else servo1.writeMicroseconds(1500); // Stop immediately if switch is toggled off

  // SWB (CH6) toggles Servo 2
  if (chValues[5] > 1500) servo2.writeMicroseconds(activePulse);
  else servo2.writeMicroseconds(1500); // Stop immediately if switch is toggled off

  // 6. Relay Control (CH8) - Reversed Logic
  bool switchUp = (chValues[7] > 1500);
  for (int i = 0; i < 3; i++) {
    digitalWrite(relayPins[i], switchUp ? HIGH : LOW);
  }

  // 7. Controlled Printing
  if (millis() - lastPrintTime > 500) {
    printDiagnostics(lSpd, rSpd, speedFactor, activePulse, switchUp);
    lastPrintTime = millis();
  }
}

void controlMotor(int pwm, int dir, int speed) {
  if (speed > 0) {
    digitalWrite(dir, HIGH);
    analogWrite(pwm, speed);
  } else if (speed < 0) {
    digitalWrite(dir, LOW);
    analogWrite(pwm, abs(speed));
  } else {
    analogWrite(pwm, 0);
  }
}

void printDiagnostics(int l, int r, float s, int pulse, bool relOff) {
  Serial.print("MOTORS L/R: "); Serial.print(l); Serial.print("/"); Serial.print(r);
  Serial.print(" | SPD: "); Serial.print(s*100); Serial.print("%");
  Serial.print(" | SERVO PULSE: "); Serial.print(pulse);
  Serial.print(" | RELAYS: "); Serial.println(relOff ? "OFF" : "ON");
}