#include <Servo.h>

// Pin definitions
const int microServoPin = 10;  // PWM pin for micro servo

// Create servo object
Servo microServo;

// Position variables
int receivedPosition = 90;     // Position received from sender Arduino
String incomingData = "";      // String to hold incoming data
boolean newData = false;       // Flag to indicate if new data has been received

void setup() {
  Serial.begin(9600);
  
  // Initialize micro servo
  microServo.attach(microServoPin);
  
  // Move to center position initially
  microServo.write(90);
  
  Serial.println("Receiver Arduino - Micro Servo");
  Serial.println("Waiting for position data from sender Arduino...");
}

void loop() {
  // Read serial data from sender Arduino
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    // Start of new position data
    if (c == 'P') {
      incomingData = "";
    }
    // End of data
    else if (c == '\n') {
      newData = true;
    }
    // Add character to string
    else {
      incomingData += c;
    }
  }
  
  // Process new data
  if (newData) {
    receivedPosition = incomingData.toInt();
    
    // Constrain to valid servo range
    receivedPosition = constrain(receivedPosition, 0, 180);
    
    // Update micro servo position
    microServo.write(receivedPosition);
    
    // Print received position
    Serial.print("Received position: ");
    Serial.print(receivedPosition);
    Serial.println(" degrees");
    
    newData = false;  // Reset flag
  }
  
  delay(20);  // Short delay for stability
}