// This Arduino receives 10 flex sensor data and controls 10 servos

#include <Servo.h>

// Define all servo pins
const int NUM_SERVOS = 10;
const int servoPins[NUM_SERVOS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 12};
const char* sensorNames[NUM_SERVOS] = {"A0", "A1", "A2", "A3", "A4", "A8", "A9", "A10", "A11", "A12"};

// Create servo objects
Servo myServos[NUM_SERVOS];

// Separate variables for each sensor/servo
int flexValues[NUM_SERVOS] = {0};
int servoPositions[NUM_SERVOS] = {0};
int lastServoPositions[NUM_SERVOS] = {0};
const int threshold = 10;  // Small threshold for responsive movements

// Mapping parameters
const int maxFlexValue = 100;  // Input normalized to 0-100
const int maxServoAngle = 180; // Full servo range

// Filtering for received data
const int numReadings = 5;
int readings[NUM_SERVOS][numReadings];
int readIndexes[NUM_SERVOS] = {0};
int totals[NUM_SERVOS] = {0};
int averages[NUM_SERVOS] = {0};

// Variables for serial data reception
String inputString = "";
boolean stringComplete = false;

// Timeout protection
unsigned long lastReceiveTime = 0;
const unsigned long timeout = 2000; // 2 seconds timeout

// Gradual return to zero
boolean returningToZero = false;
const int returnSpeed = 2; // Degrees per update when returning to zero

// Calibration state
boolean calibrating = false;  // Start ready immediately

// Auto timeout for calibration
unsigned long calibrationStartTime = 0;
const unsigned long maxCalibrationTime = 5000; // 5 seconds max calibration

// Debug timing
unsigned long lastDebugPrint = 0;
const unsigned long debugInterval = 1000; // Print debug info every second

void setup() {
  Serial.begin(9600);
  inputString.reserve(200);  // Reserve more space for multi-sensor format
  
  // Initialize all servos
  for (int i = 0; i < NUM_SERVOS; i++) {
    myServos[i].attach(servoPins[i]);
    myServos[i].write(0);  // Initialize servos to starting position
    
    // Initialize the readings arrays
    for (int j = 0; j < numReadings; j++) {
      readings[i][j] = 0;
    }
  }
  
  // Test servos
  Serial.println("Testing servos...");
  testServos();
  
  // Clear serial buffer
  while(Serial.available()) {
    Serial.read();
  }
  
  Serial.println("==== MULTI SERVO RECEIVER STARTED ====");
  Serial.println("Servo to Sensor Mapping:");
  for (int i = 0; i < NUM_SERVOS; i++) {
    Serial.print(sensorNames[i]);
    Serial.print(" -> Servo Pin ");
    Serial.println(servoPins[i]);
  }
  Serial.println("Waiting for data from transmitter...");
}

// Function to test all servos
void testServos() {
  // Move all servos to 0
  for (int i = 0; i < NUM_SERVOS; i++) {
    myServos[i].write(0);
  }
  delay(1000);
  
  // Test each servo individually
  for (int i = 0; i < NUM_SERVOS; i++) {
    Serial.print("Testing Servo on pin ");
    Serial.print(servoPins[i]);
    Serial.println("...");
    
    myServos[i].write(90);
    delay(500);
    myServos[i].write(0);
    delay(500);
  }
  
  Serial.println("Servo test complete!");
}

void loop() {
  // Process any serial data
  while (Serial.available()) {
    char inChar = (char)Serial.read();

    // Check for newline character (end of data)
    if (inChar == '\n') {
      stringComplete = true;
      lastReceiveTime = millis(); // Update receive time
    } else {
      inputString += inChar;

      // Prevent buffer overflow
      if (inputString.length() > 200) {
        Serial.println("Buffer overflow - clearing");
        inputString = "";
      }
    }
  }

  // Check if we have received complete data
  if (stringComplete) {
    Serial.print("Received: ");
    Serial.println(inputString);
    
    // Check for calibration messages
    if (inputString == "CALIBRATING 10 SENSORS" || inputString == "CALIBRATING") {
      calibrating = true;
      calibrationStartTime = millis();
      Serial.println(">>> CALIBRATION MODE - Servos at 0");
      // Reset all servos to 0 during calibration
      for (int i = 0; i < NUM_SERVOS; i++) {
        myServos[i].write(0);
        lastServoPositions[i] = 0;
      }
    } else if (inputString == "READY") {
      calibrating = false;
      Serial.println(">>> CALIBRATION COMPLETE - Ready for data");
    } else if (!calibrating) {
      // Parse 10 sensor format: "A0:val0,A1:val1,A2:val2,...,A12:val12"
      boolean dataProcessed = false;
      
      // Process each sensor value
      for (int i = 0; i < NUM_SERVOS; i++) {
        String searchString = String(sensorNames[i]) + ":";
        int sensorPos = inputString.indexOf(searchString);
        
        if (sensorPos >= 0) {
          // Find the start of the value
          int valueStart = sensorPos + searchString.length();
          
          // Find the end of the value (comma or end of string)
          int valueEnd = inputString.indexOf(",", valueStart);
          if (valueEnd < 0) {
            valueEnd = inputString.length();
          }
          
          // Extract the value
          String valueString = inputString.substring(valueStart, valueEnd);
          int newFlexValue = valueString.toInt();
          
          // Validate the value
          if (newFlexValue >= 0 && newFlexValue <= 100) {
            // Apply moving average filter
            totals[i] = totals[i] - readings[i][readIndexes[i]];
            readings[i][readIndexes[i]] = newFlexValue;
            totals[i] = totals[i] + readings[i][readIndexes[i]];
            readIndexes[i] = (readIndexes[i] + 1) % numReadings;
            averages[i] = totals[i] / numReadings;
            flexValues[i] = averages[i];
            
            dataProcessed = true;
          }
        }
      }
      
      if (!dataProcessed) {
        // If we couldn't find any of our expected sensors
        // Try the old format for backward compatibility
        if (inputString.indexOf("A:") >= 0 && inputString.indexOf("B:") >= 0) {
          int aPos = inputString.indexOf("A:");
          int commaPos = inputString.indexOf(",");
          int bPos = inputString.indexOf("B:");
          
          if (aPos >= 0 && commaPos > aPos && bPos > commaPos) {
            // Extract values for A and B (backwards compatibility)
            String valueAString = inputString.substring(aPos + 2, commaPos);
            String valueBString = inputString.substring(bPos + 2);
            
            int newFlexValue1 = valueAString.toInt();
            int newFlexValue2 = valueBString.toInt();
            
            // Process only the first two sensors
            if (newFlexValue1 >= 0 && newFlexValue1 <= 100) {
              flexValues[0] = newFlexValue1;
            }
            if (newFlexValue2 >= 0 && newFlexValue2 <= 100) {
              flexValues[1] = newFlexValue2;
            }
            
            dataProcessed = true;
          }
        }
      }
      
      if (!dataProcessed) {
        Serial.println("ERROR: Invalid data format");
      }
    }

    // Clear the string for next reading
    inputString = "";
    stringComplete = false;

    if (!calibrating) {
      // Map flex values to servo positions and update servos
      for (int i = 0; i < NUM_SERVOS; i++) {
        // Direct mapping from 0-100 to 0-180
        servoPositions[i] = map(flexValues[i], 0, maxFlexValue, 0, maxServoAngle);
        servoPositions[i] = constrain(servoPositions[i], 0, maxServoAngle);

        // Update servo position if change exceeds threshold
        if (abs(servoPositions[i] - lastServoPositions[i]) >= threshold) {
          myServos[i].write(servoPositions[i]);
          
          // Only print for significant changes
          if (abs(servoPositions[i] - lastServoPositions[i]) > 5) {
            Serial.print("SERVO ");
            Serial.print(servoPins[i]);
            Serial.print(" (");
            Serial.print(sensorNames[i]);
            Serial.print(") moved to: ");
            Serial.println(servoPositions[i]);
          }
          
          lastServoPositions[i] = servoPositions[i];
        }
      }
    }
  }

  // Check calibration timeout
  if (calibrating && millis() - calibrationStartTime > maxCalibrationTime) {
    calibrating = false;
    Serial.println(">>> Calibration timeout - Forcing ready state");
  }

  // Periodic debug output
  if (millis() - lastDebugPrint > debugInterval) {
    lastDebugPrint = millis();
    
    if (!calibrating) {
      Serial.println("\n=== STATUS ===");
      Serial.println("Sensor     | Flex Value | Servo Position ");
      Serial.println("------------|------------|---------------");
      
      for (int i = 0; i < NUM_SERVOS; i++) {
        Serial.print(sensorNames[i]);
        Serial.print("        | ");
        Serial.print(flexValues[i]);
        
        if (flexValues[i] < 10) Serial.print("         | ");
        else if (flexValues[i] < 100) Serial.print("        | ");
        else Serial.print("       | ");
        
        Serial.print(lastServoPositions[i]);
        Serial.println("°");
      }
      Serial.println("============================\n");
    }
  }

  // Timeout protection - gradually return servos to 0 if no data received
  if (millis() - lastReceiveTime > timeout && !calibrating) {
    if (!returningToZero) {
      returningToZero = true;
      Serial.println("TIMEOUT: Gradually returning servos to 0");
    }
    
    // Gradually move all servos to 0
    boolean allAtZero = true;
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (lastServoPositions[i] > 0) {
        lastServoPositions[i] = max(0, lastServoPositions[i] - returnSpeed);
        myServos[i].write(lastServoPositions[i]);
        allAtZero = false;
      }
    }
    
    if (allAtZero) {
      returningToZero = false;
    }
  } else {
    returningToZero = false;
  }

  delay(10); // Small delay to prevent overwhelming the system
}