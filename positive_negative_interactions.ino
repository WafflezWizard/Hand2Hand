#include <Servo.h>

// Pin definitions
const int thumbServoPin = 9;      // PWM pin for thumb servo
const int wristServoPin = 10;     // PWM pin for wrist servo
const int thumbFeedbackPin = A0;  // Analog pin for thumb servo feedback
const int wristFeedbackPin = A1;  // Analog pin for wrist servo feedback

// Create servo objects
Servo thumbServo;
Servo wristServo;

// Position variables
int currentPosition = 180;    // Starting position for sweep
int stepSize = 1;             // Degrees to move per step
int delayTime = 20;           // Delay between steps (ms)

// Feedback and position variables
int thumbFeedbackValue = 0;   // Raw analog reading from thumb servo
int wristFeedbackValue = 0;   // Raw analog reading from wrist servo
int thumbPosition = 90;       // Calculated thumb position in degrees
int wristPosition = 90;       // Calculated wrist position in degrees

// Calibration variables - will be set during auto-calibration
int minThumbFeedback = 1023;  // Start high, will decrease
int maxThumbFeedback = 0;     // Start low, will increase
int minWristFeedback = 1023;  // Start high, will decrease
int maxWristFeedback = 0;     // Start low, will increase

// Interaction tracking
String lastInteractionState = ""; // Keep track of last interaction state to avoid repeating

void setup() {
  Serial.begin(9600);
  
  // Initialize servos
  thumbServo.attach(thumbServoPin);
  wristServo.attach(wristServoPin);
  
  Serial.println("Hand Gesture Detector");
  Serial.println("Calibrating servos...");
  
  // Auto-calibration sequence
  int testPositions[] = {0, 45, 90, 135, 180};
  
  // Calibrate thumb servo
  Serial.println("Calibrating thumb servo...");
  for (int i = 0; i < 5; i++) {
    thumbServo.write(testPositions[i]);
    delay(1000);  // Wait for servo to reach position
    
    // Read feedback
    thumbFeedbackValue = analogRead(thumbFeedbackPin);
    
    // Update min/max
    if (thumbFeedbackValue < minThumbFeedback) minThumbFeedback = thumbFeedbackValue;
    if (thumbFeedbackValue > maxThumbFeedback) maxThumbFeedback = thumbFeedbackValue;
    
    Serial.print("Thumb Position ");
    Serial.print(testPositions[i]);
    Serial.print(" degrees - Feedback: ");
    Serial.println(thumbFeedbackValue);
  }
  
  // Add margin to calibration values
  minThumbFeedback = max(0, minThumbFeedback - 50);
  maxThumbFeedback = min(1023, maxThumbFeedback + 50);
  
  Serial.print("Thumb calibration complete! Feedback range: ");
  Serial.print(minThumbFeedback);
  Serial.print(" to ");
  Serial.println(maxThumbFeedback);
  
  // Calibrate wrist servo
  Serial.println("Calibrating wrist servo...");
  for (int i = 0; i < 5; i++) {
    wristServo.write(testPositions[i]);
    delay(1000);  // Wait for servo to reach position
    
    // Read feedback
    wristFeedbackValue = analogRead(wristFeedbackPin);
    
    // Update min/max
    if (wristFeedbackValue < minWristFeedback) minWristFeedback = wristFeedbackValue;
    if (wristFeedbackValue > maxWristFeedback) maxWristFeedback = wristFeedbackValue;
    
    Serial.print("Wrist Position ");
    Serial.print(testPositions[i]);
    Serial.print(" degrees - Feedback: ");
    Serial.println(wristFeedbackValue);
  }
  
  // Add margin to calibration values
  minWristFeedback = max(0, minWristFeedback - 50);
  maxWristFeedback = min(1023, maxWristFeedback + 50);
  
  Serial.print("Wrist calibration complete! Feedback range: ");
  Serial.print(minWristFeedback);
  Serial.print(" to ");
  Serial.println(maxWristFeedback);
  
  // Move servos to starting position for the sweep
  thumbServo.write(180);
  wristServo.write(180);
  delay(1000);  // Allow time to reach starting position
  
  Serial.println("Starting continuous sweep from 180 to 0 and back");
}

// Direction flag (1 = increasing, -1 = decreasing)
int direction = -1;  // Start by decreasing from 180 to 0

void loop() {
  // Update the sweep position based on direction
  currentPosition += (direction * stepSize);
  
  // Check if we need to change direction
  if (currentPosition <= 0) {
    currentPosition = 0;
    direction = 1;  // Change to increasing
    Serial.println("Reached 0 degrees. Changing direction.");
  } 
  else if (currentPosition >= 180) {
    currentPosition = 180;
    direction = -1;  // Change to decreasing
    Serial.println("Reached 180 degrees. Changing direction.");
  }
  
  // Move both servos to new position
  thumbServo.write(currentPosition);
  wristServo.write(currentPosition);
  
  // Read the actual positions from feedback pins
  thumbFeedbackValue = analogRead(thumbFeedbackPin);
  wristFeedbackValue = analogRead(wristFeedbackPin);
  
  // Map to servo positions (0-180 degrees)
  thumbPosition = map(thumbFeedbackValue, minThumbFeedback, maxThumbFeedback, 0, 180);
  wristPosition = map(wristFeedbackValue, minWristFeedback, maxWristFeedback, 0, 180);
  
  // Determine interaction state
  String interactionState;
  
  // Check for thumbs up (both servos above 160)
  if (thumbPosition > 160 && wristPosition > 160) {
    interactionState = "THUMBS_UP";
  }
  // Check for thumbs down (both servos below 45)
  else if (thumbPosition < 45 && wristPosition < 45) {
    interactionState = "THUMBS_DOWN";
  }
  // Otherwise neutral
  else {
    interactionState = "NEUTRAL";
  }
  
  // Only log if the interaction state has changed
  if (interactionState != lastInteractionState) {
    Serial.print("Thumb: ");
    Serial.print(thumbPosition);
    Serial.print("°, Wrist: ");
    Serial.print(wristPosition);
    Serial.print("°, Interaction: ");
    Serial.println(interactionState);
    
    // Send specific messages for the server to detect
    if (interactionState == "THUMBS_UP") {
      Serial.println("POSITIVE_INTERACTION:THUMBS_UP");
    }
    else if (interactionState == "THUMBS_DOWN") {
      Serial.println("NEGATIVE_INTERACTION:THUMBS_DOWN");
    }
    
    // Update the last interaction state
    lastInteractionState = interactionState;
  }
  
  // Wait before next movement
  delay(delayTime);
}