#include <Servo.h>

Servo servoB;

const int servoPinB = 8;
const int potPinA = A0;
const int potPinB = A1;

const int DELAY = 20;
const int TOLERANCE = 3;

const int MIN_A = 110;
const int MAX_A = 490;

const int MIN_B = 65;
const int MAX_B = 610;

int mapConstrained(int x, int in_min, int in_max, int out_min, int out_max) {
  x = constrain(x, in_min, in_max);
  return map(x, in_min, in_max, out_min, out_max);
}

int readAngle(int potPin, int minVal, int maxVal) {
  int potValue = analogRead(potPin);
  return mapConstrained(potValue, minVal, maxVal, 0, 180);
}

void setup() {
  Serial.begin(9600);
  servoB.attach(servoPinB);
}

void loop() {
  int rawA = analogRead(potPinA);
  int rawB = analogRead(potPinB);

  int angleA = mapConstrained(rawA, MIN_A, MAX_A, 0, 180);
  int angleB = mapConstrained(rawB, MIN_B, MAX_B, 0, 180);

  // Move Servo B to follow A
  if (abs(angleA - angleB) > TOLERANCE) {
    servoB.write(angleA);
  }

  // Debug output
  Serial.print("Raw A: ");
  Serial.print(rawA);
  Serial.print(" | Raw B: ");
  Serial.print(rawB);
  Serial.print(" | Angle A: ");
  Serial.print(angleA);
  Serial.print(" | Angle B: ");
  Serial.println(angleB);

  delay(DELAY);
}
