// Arduino: Simple Raw Flex Sensor Reader with Servo Control
// A0 controls servo - 30 point change triggers full movement

#include <Servo.h>

// Define all flex sensor pins
const int NUM_SENSORS = 10;
const int flexPins[NUM_SENSORS] = {A0, A1, A2, A3, A4, A5, A6, A7, A8, A9};
const char* sensorNames[NUM_SENSORS] = {"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9"};

// Variables for each sensor
int flexValues[NUM_SENSORS] = {0};

// Servo setup
Servo myServo;
const int SERVO_PIN = 7;
int lastA0Value = 0;
int servoPosition = 90;  // Start at middle
const int MOVEMENT_THRESHOLD = 30;  // 30 point change triggers movement

// Anti-glitch system
unsigned long thresholdStartTime = 0;
const unsigned long CONFIRMATION_TIME = 200;  // Must sustain change for 200ms
boolean thresholdMet = false;
int pendingDirection = 0;  // 1 for up, -1 for down, 0 for none

unsigned long lastOutput = 0;
const unsigned long outputInterval = 100;  // Output every 100ms

void setup() {
  Serial.begin(9600);
  
  // Initialize servo
  myServo.attach(SERVO_PIN);
  myServo.write(90);  // Start at middle position
  
  Serial.println("Raw Flex Sensor Reader with A0 Servo Control");
  Serial.println("A0 controls servo on pin 7 - 30+ change confirmed for 200ms = movement");
  Serial.println("Format: A0:value,A1:value,A2:value...");
  
  delay(1000);
  
  // Set baseline A0 value
  lastA0Value = analogRead(A0);
}

void loop() {
  // Read all flex sensors - pure raw values
  for (int i = 0; i < NUM_SENSORS; i++) {
    flexValues[i] = analogRead(flexPins[i]);
  }
  
  // Check A0 for servo control with anti-glitch confirmation
  int changeA0 = flexValues[0] - lastA0Value;
  
  if (changeA0 >= MOVEMENT_THRESHOLD) {
    // Value went up by threshold amount
    if (!thresholdMet || pendingDirection != 1) {
      // Start new confirmation period for upward movement
      thresholdMet = true;
      pendingDirection = 1;
      thresholdStartTime = millis();
    } else if (millis() - thresholdStartTime >= CONFIRMATION_TIME) {
      // Confirmed sustained upward movement - move servo to 180°
      myServo.write(180);
      servoPosition = 180;
      lastA0Value = flexValues[0];  // Update baseline
      thresholdMet = false;  // Reset confirmation
      Serial.println(">>> A0 increased 30+ (confirmed) - moving servo to 180°");
    }
    
  } else if (changeA0 <= -MOVEMENT_THRESHOLD) {
    // Value went down by threshold amount
    if (!thresholdMet || pendingDirection != -1) {
      // Start new confirmation period for downward movement
      thresholdMet = true;
      pendingDirection = -1;
      thresholdStartTime = millis();
    } else if (millis() - thresholdStartTime >= CONFIRMATION_TIME) {
      // Confirmed sustained downward movement - move servo to 0°
      myServo.write(0);
      servoPosition = 0;
      lastA0Value = flexValues[0];  // Update baseline
      thresholdMet = false;  // Reset confirmation
      Serial.println(">>> A0 decreased 30+ (confirmed) - moving servo to 0°");
    }
    
  } else {
    // Value is within threshold - reset confirmation
    thresholdMet = false;
    pendingDirection = 0;
  }
  
  // Output raw values at regular intervals
  if (millis() - lastOutput > outputInterval) {
    lastOutput = millis();
    
    for (int i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(":");
      Serial.print(flexValues[i]);
      
      if (i < NUM_SENSORS - 1) {
        Serial.print(",");
      }
    }
    Serial.print(" | Servo: ");
    Serial.print(servoPosition);
    Serial.print("° | A0 baseline: ");
    Serial.println(lastA0Value);
  }
  
  delay(10);
}