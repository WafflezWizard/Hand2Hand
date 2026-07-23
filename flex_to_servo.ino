#include <Servo.h>

const int flexPin = A0;
const int servoPin = 9;
int flexValue = 0;
int servoPosition = 0;
int lastServoPosition = 0;
const int threshold = 5;

const int numReadings = 5;
int readings[5];
int readIndex = 0;
int total = 0;
int average = 0;

const int lowThreshold = 50;
const int maxFlexValue = 160;
const int maxServoAngle = 180;

Servo myServo;

void setup() {
  Serial.begin(9600);
  myServo.attach(servoPin);
  
  for (int i = 0; i < numReadings; i++) {
    readings[i] = 0;
  }
}

void loop() {
  int rawValue = analogRead(flexPin);
  
  total = total - readings[readIndex];
  readings[readIndex] = rawValue;
  total = total + readings[readIndex];
  readIndex = (readIndex + 1) % numReadings;
  
  average = total / numReadings;
  flexValue = average;
  
  if (flexValue <= lowThreshold) {
    servoPosition = 0;
  } else {
    servoPosition = map(flexValue, lowThreshold, maxFlexValue, 0, maxServoAngle);
    servoPosition = constrain(servoPosition, 0, maxServoAngle);
  }
  
  if (abs(servoPosition - lastServoPosition) > threshold) {
    myServo.write(servoPosition);
    lastServoPosition = servoPosition;
  }
  
  Serial.print(flexValue);
  Serial.print(",");
  Serial.println(servoPosition);
  
  delay(15);
}