#include <Servo.h>

// Pin definitions
const int servoLargePin = 9;      // Digital pin for large servo
const int servoSmallPin = 10;     // Digital pin for small servo
const int servoLargePotPin = A0;  // Analog pin for large servo potentiometer
const int servoSmallPotPin = A1;  // Analog pin for small servo potentiometer

// Create servo objects
Servo servoLarge;
Servo servoSmall;

// State tracking booleans
bool servoLargeWriting = false;
bool servoSmallWriting = false;

// Position tracking variables
int largePotValue = 0;
int smallPotValue = 0;
int prevLargePotValue = 0;
int prevSmallPotValue = 0;
int largeServoAngle = 90;  // Track large servo angle separately
int smallServoAngle = 90;  // Track small servo angle separately

// Movement detection
const int movementThreshold = 15;       // Increased threshold for movement detection
const int continuedMovementThreshold = 8; // Threshold for continued movement
const int stableMeasurements = 5;       // Number of stable readings to confirm movement has stopped

// Stability tracking
int largeStableCount = 0;
int smallStableCount = 0;

// Filtering
const int numReadings = 3;        // Number of readings to average for filtering
int largePotReadings[numReadings]; // Array of readings for large pot
int smallPotReadings[numReadings]; // Array of readings for small pot
int readIndex = 0;                // Current reading index

void setup() {
  Serial.begin(9600);
  Serial.println("IMPROVED SERVO MIRRORING SYSTEM");
  
  // Initialize servos
  servoLarge.attach(servoLargePin);
  servoSmall.attach(servoSmallPin);
  
  // Center both servos then detach
  servoLarge.write(90);
  servoSmall.write(90);
  delay(1000);
  
  // Detach both servos to allow manual movement
  servoLarge.detach();
  servoSmall.detach();
  
  // Initialize readings arrays
  for (int i = 0; i < numReadings; i++) {
    largePotReadings[i] = analogRead(servoLargePotPin);
    smallPotReadings[i] = analogRead(servoSmallPotPin);
  }
  
  // Set initial values
  prevLargePotValue = getAverageLargePot();
  prevSmallPotValue = getAverageSmallPot();
  
  Serial.println("\n=== SYSTEM READY ===");
  Serial.println("Manually move either servo");
  Serial.println("Both servos are DETACHED and can be moved manually");
}

// Get filtered pot values
int getAverageLargePot() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += largePotReadings[i];
  }
  return total / numReadings;
}

int getAverageSmallPot() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += smallPotReadings[i];
  }
  return total / numReadings;
}

void loop() {
  // Update readings arrays
  readIndex = (readIndex + 1) % numReadings;
  largePotReadings[readIndex] = analogRead(servoLargePotPin);
  smallPotReadings[readIndex] = analogRead(servoSmallPotPin);
  
  // Get filtered pot values
  largePotValue = getAverageLargePot();
  smallPotValue = getAverageSmallPot();
  
  // Calculate current angles based on potentiometer values (for monitoring purposes)
  int rawLargeAngle = map(largePotValue, 0, 1023, 0, 180);
  int rawSmallAngle = map(smallPotValue, 0, 1023, 0, 180);
  
  // Always log current values for debugging
  Serial.print("Pots: Large=");
  Serial.print(largePotValue);
  Serial.print(" Small=");
  Serial.print(smallPotValue);
  Serial.print(" | Angles: Large=");
  Serial.print(largeServoAngle);
  Serial.print("° Small=");
  Serial.print(smallServoAngle);
  Serial.print("° | States: Large=");
  Serial.print(servoLargeWriting ? "WRITING" : "idle");
  Serial.print(" Small=");
  Serial.println(servoSmallWriting ? "WRITING" : "idle");
  
  // LARGE SERVO CONTROLS SMALL SERVO
  // Check for manual movement of large servo (only if no servos are currently writing)
  if (!servoLargeWriting && !servoSmallWriting) {
    int largePotChange = abs(largePotValue - prevLargePotValue);
    
    // Only detect movement if it's above the higher initial threshold
    if (largePotChange > movementThreshold) {
      Serial.println("\n!!! LARGE SERVO MOVED MANUALLY !!!");
      Serial.print("Pot change: ");
      Serial.print(prevLargePotValue);
      Serial.print(" -> ");
      Serial.println(largePotValue);
      
      servoLargeWriting = true;  // Set large servo to writing mode
      largeStableCount = 0;      // Reset stability counter
      
      // Convert pot value to angle (0-180)
      largeServoAngle = map(largePotValue, 0, 1023, 0, 180);
      largeServoAngle = constrain(largeServoAngle, 0, 180);
      
      // Calculate exaggerated angle for small servo
      smallServoAngle = map((largePotValue*1.5), 0, 1023, 0, 180);
      smallServoAngle = constrain(smallServoAngle, 0, 180);
      
      // Attach small servo to receive commands
      servoSmall.attach(servoSmallPin);
      Serial.println("SMALL SERVO ATTACHED - will now follow large servo");
    }
  }
  
  // Execute large servo -> small servo control
  if (servoLargeWriting) {
    // Check if user is still moving large servo
    int largePotChange = abs(largePotValue - prevLargePotValue);
    
    if (largePotChange > continuedMovementThreshold) {
      // Still significant movement - update angle and reset stable counter
      largeServoAngle = map(largePotValue, 0, 1023, 0, 180);
      largeServoAngle = constrain(largeServoAngle, 0, 180);
      
      // Calculate exaggerated angle for small servo
      smallServoAngle = map((largePotValue*1.5), 0, 1023, 0, 180);
      smallServoAngle = constrain(smallServoAngle, 0, 180);
      
      largeStableCount = 0;
      
      Serial.print("MOVING SMALL SERVO to angle: ");
      Serial.print(smallServoAngle);
      Serial.print("° (exaggerated from large angle: ");
      Serial.print(largeServoAngle);
      Serial.println("°)");
      
      // Move small servo to match angle
      servoSmall.write(smallServoAngle);
    } 
    else {
      // Minimal movement - might be stopping
      largeStableCount++;
      
      // Only increment stable counter if we're really stable
      if (largePotChange > 3) {
        largeStableCount = 0;  // Reset if there's even slight movement
      }
      
      // If stable for several readings, exit writing mode
      if (largeStableCount >= stableMeasurements) {
        servoLargeWriting = false;
        
        // Detach small servo
        servoSmall.detach();
        Serial.print("\n*** MIRRORING COMPLETE - Small servo at ");
        Serial.print(smallServoAngle);
        Serial.print("° (Large servo at ");
        Serial.print(largeServoAngle);
        Serial.println("°) ***");
      }
    }
  }
  
  // SMALL SERVO CONTROLS LARGE SERVO
  // Check for manual movement of small servo (only if no servos are currently writing)
  if (!servoSmallWriting && !servoLargeWriting) {
    int smallPotChange = abs(smallPotValue - prevSmallPotValue);
    
    // Only detect movement if it's above the higher initial threshold
    if (smallPotChange > movementThreshold) {
      Serial.println("\n!!! SMALL SERVO MOVED MANUALLY !!!");
      Serial.print("Pot change: ");
      Serial.print(prevSmallPotValue);
      Serial.print(" -> ");
      Serial.println(smallPotValue);
      
      servoSmallWriting = true;  // Set small servo to writing mode
      smallStableCount = 0;      // Reset stability counter
      
      // Convert pot value to angle (0-180)
      smallServoAngle = map(smallPotValue, 0, 1023, 0, 180);
      smallServoAngle = constrain(smallServoAngle, 0, 180);
      
      // Calculate exaggerated angle for large servo
      largeServoAngle = map((smallPotValue*1.5), 0, 1023, 0, 180);
      largeServoAngle = constrain(largeServoAngle, 0, 180);
      
      // Attach large servo to receive commands
      servoLarge.attach(servoLargePin);
      Serial.println("LARGE SERVO ATTACHED - will now follow small servo");
    }
  }
  
  // Execute small servo -> large servo control
  if (servoSmallWriting) {
    // Check if user is still moving small servo
    int smallPotChange = abs(smallPotValue - prevSmallPotValue);
    
    if (smallPotChange > continuedMovementThreshold) {
      // Still significant movement - update angle and reset stable counter
      smallServoAngle = map(smallPotValue, 0, 1023, 0, 180);
      smallServoAngle = constrain(smallServoAngle, 0, 180);
      
      // Calculate exaggerated angle for large servo
      largeServoAngle = map((smallPotValue*1.5), 0, 1023, 0, 180);
      largeServoAngle = constrain(largeServoAngle, 0, 180);
      
      smallStableCount = 0;
      
      Serial.print("MOVING LARGE SERVO to angle: ");
      Serial.print(largeServoAngle);
      Serial.print("° (exaggerated from small angle: ");
      Serial.print(smallServoAngle);
      Serial.println("°)");
      
      // Move large servo to match angle
      servoLarge.write(largeServoAngle);
    } 
    else {
      // Minimal movement - might be stopping
      smallStableCount++;
      
      // Only increment stable counter if we're really stable
      if (smallPotChange > 3) {
        smallStableCount = 0;  // Reset if there's even slight movement
      }
      
      // If stable for several readings, exit writing mode
      if (smallStableCount >= stableMeasurements) {
        servoSmallWriting = false;
        
        // Detach large servo
        servoLarge.detach();
        Serial.print("\n*** MIRRORING COMPLETE - Large servo at ");
        Serial.print(largeServoAngle);
        Serial.print("° (Small servo at ");
        Serial.print(smallServoAngle);
        Serial.println("°) ***");
      }
    }
  }
  
  // Update previous values for next comparison
  prevLargePotValue = largePotValue;
  prevSmallPotValue = smallPotValue;
  
  delay(100);  // Short delay for responsiveness
}