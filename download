#include <Servo.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN 28
#define LED_COUNT 30

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Servo servo5;
int pinkyPin = 2;
int ringPin = 3;
int rudePin = 4;
int flexPin = 5;
int thumbPin = 6;
int servo1Pos = 0;
int servo2Pos = 0;
int servo3Pos = 0;
int servo4Pos = 0;
int servo5Pos = 0;
bool lastPinkyState = HIGH;
bool lastRingState = HIGH;
bool lastRudeState = HIGH;
bool lastFlexState = HIGH;
bool lastThumbState = HIGH;
bool currentPinkyState;
bool currentRingState;
bool currentRudeState;
bool currentFlexState;
bool currentThumbState;

void setup() {
  Serial.begin(9600);
  servo1.attach(8);
  servo2.attach(9);
  servo3.attach(10);
  servo4.attach(13);
  pinMode(pinkyPin, INPUT_PULLUP);
  pinMode(ringPin, INPUT_PULLUP);
  pinMode(rudePin, INPUT_PULLUP);
  pinMode(flexPin, INPUT_PULLUP);
  servo1.write(servo1Pos);
  servo2.write(servo2Pos);
  servo3.write(servo3Pos);
  servo4.write(servo4Pos);
}

void loop() {
  currentPinkyState = digitalRead(pinkyPin);
  currentRingState = digitalRead(ringPin);
  currentRudeState = digitalRead(rudePin);
  currentFlexState = digitalRead(flexPin);
  currentThumbState = digitalRead(thumbPin);
  currentThumbState = digitalRead(thumbPin);
  
  if (lastPinkyState == HIGH && currentPinkyState == LOW) {
    Serial.println("Pinky button clicked!");
    servo1Pos = (servo1Pos == 0) ? 180 : 0;
    servo1.write(servo1Pos);
    Serial.print("Servo 1 position: ");
    Serial.println(servo1Pos);
  }
  
  if (lastRingState == HIGH && currentRingState == LOW) {
    Serial.println("Ring button clicked!");
    servo2Pos = (servo2Pos == 0) ? 180 : 0;
    servo2.write(servo2Pos);
    Serial.print("Servo 2 position: ");
    Serial.println(servo2Pos);
  }

  if (lastRudeState == HIGH && currentRudeState == LOW) {
    Serial.println("Rude button clicked!");
    servo3Pos = (servo3Pos == 0) ? 180 : 0;
    servo3.write(servo3Pos);
    Serial.print("Servo 3 position: ");
    Serial.println(servo3Pos);
  }
  if (lastFlexState == HIGH && currentFlexState == LOW) {
    Serial.println("Flex button clicked!");
    servo4Pos = (servo4Pos == 0) ? 180 : 0;
    servo4.write(servo4Pos);
    Serial.print("Servo 4 position: ");
    Serial.println(servo4Pos);
  }
  if (lastThumbState == HIGH && currentThumbState == LOW) {
    Serial.println("Thumb button clicked!");
    servo5Pos = (servo5Pos == 0) ? 180 : 0;
    servo5.write(servo5Pos);
    Serial.print("Servo 5 position: ");
    Serial.println(servo5Pos);
  }
  if (lastThumbState == HIGH && currentThumbState == LOW) {
    Serial.println("Thumb button clicked!");
    servo5Pos = (servo5Pos == 0) ? 180 : 0;
    servo5.write(servo5Pos);
    Serial.print("Servo 5 position: ");
    Serial.println(servo5Pos);
  }
  
  lastPinkyState = currentPinkyState;
  lastRingState = currentRingState;
  lastRudeState = currentRudeState;
  lastFlexState = currentFlexState;
  lastThumbState = currentThumbState;
  lastThumbState = currentThumbState;
  delay(50);
}