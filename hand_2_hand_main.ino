#include <Servo.h>

// Pin definitions
const int feedbackServoPin = 9;    // PWM pin for feedback servo
const int microServoPin = 10;      // PWM pin for micro servo
const int feedbackPin = A0;        // Analog pin for feedback signal

// Create servo objects
Servo feedbackServo;
Servo microServo;

// Position variables
int feedbackValue = 0;        // Raw analog reading from feedback servo
int servoPosition = 0;        // Calculated position in degrees
int lastPosition = -1;        // Last position to detect changes
int smoothedPosition = 90;    // Smoothed position value to reduce jitter

// Calibration variables - will be set during auto-calibration
int minFeedback = 1023;       // Start high, will decrease
int maxFeedback = 0;          // Start low, will increase

// Smoothing parameters
const float smoothFactor = 0.2;  // Smoothing factor (0-1): higher = less smoothing

void setup() {
  Serial.begin(9600);
  
  // Initialize servos
  feedbackServo.attach(feedbackServoPin);
  microServo.attach(microServoPin);
  
  Serial.println("Servo Mirroring System");
  Serial.println("Calibrating feedback servo range...");
  
  // Auto-calibration sequence
  int testPositions[] = {0, 45, 90, 135, 180};
  
  for (int i = 0; i < 5; i++) {
    feedbackServo.write(testPositions[i]);
    delay(1000);  // Wait for servo to reach position
    
    // Read feedback
    feedbackValue = analogRead(feedbackPin);
    
    // Update min/max
    if (feedbackValue < minFeedback) minFeedback = feedbackValue;
    if (feedbackValue > maxFeedback) maxFeedback = feedbackValue;
    
    Serial.print("Position ");
    Serial.print(testPositions[i]);
    Serial.print(" degrees - Feedback: ");
    Serial.println(feedbackValue);
  }
  
  // Add margin to calibration values
  minFeedback = max(0, minFeedback - 50);
  maxFeedback = min(1023, maxFeedback + 50);
  
  Serial.print("Calibration complete! Feedback range: ");
  Serial.print(minFeedback);
  Serial.print(" to ");
  Serial.println(maxFeedback);
  
  // Move both servos to center position
  feedbackServo.write(90);
  microServo.write(90);
  delay(1000);
  
  // Detach feedback servo to allow manual movement
  feedbackServo.detach();
  Serial.println("Feedback servo detached. You can now move it manually.");
  Serial.println("The micro servo will mirror its position.");
}

void loop() {
  // Read position from feedback servo
  feedbackValue = analogRead(feedbackPin);
  
  // Constrain to calibrated range
  feedbackValue = constrain(feedbackValue, minFeedback, maxFeedback);
  
  // Map to servo position (0-180 degrees)
  // Reversed mapping for the position (180-0 instead of 0-180)
  servoPosition = map(feedbackValue, minFeedback, maxFeedback, 180, 0);
  
  // Apply simple low-pass filter to reduce jitter
  smoothedPosition = (smoothFactor * servoPosition) + ((1 - smoothFactor) * smoothedPosition);
  
  // Update micro servo position
  microServo.write(smoothedPosition);
  
  // Only print when position changes significantly
  if (abs(smoothedPosition - lastPosition) > 2) {
    Serial.print("Feedback: ");
    Serial.print(feedbackValue);
    Serial.print("\tPosition: ");
    Serial.print(smoothedPosition);
    Serial.println(" degrees");
    
    lastPosition = smoothedPosition;
  }
  
  delay(20);  // Short delay for stability
}