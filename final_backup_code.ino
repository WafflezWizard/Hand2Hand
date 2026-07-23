// Arduino 2: DUAL SERVO CONTROL (Receiver) - Debug Version
// This Arduino receives dual flex sensor data and controls two servos

#include <Servo.h>

const int servoPin1 = 9;  // Servo for sensor A (A0)
const int servoPin2 = 10; // Servo for sensor B (A1)

// Separate variables for each sensor/servo
int flexValue1 = 0;
int flexValue2 = 0;
int servoPosition1 = 0;
int servoPosition2 = 0;
int lastServoPosition1 = 0;
int lastServoPosition2 = 0;
const int threshold = 1;  // Reduced from 5 to allow smaller movements

// Mapping parameters
const int lowThreshold = 5;    // Reduced from 15 to 5 for better response 
const int maxFlexValue = 100;  // Now 100 since data is normalized
const int maxServoAngle = 180;

Servo myServo1;
Servo myServo2;

// Variables for serial data reception
String inputString = "";
boolean stringComplete = false;

// Filtering for received data - sensor 1
const int numReadings = 5;
int readings1[5];
int readIndex1 = 0;
int total1 = 0;
int average1 = 0;

// Filtering for received data - sensor 2
int readings2[5];
int readIndex2 = 0;
int total2 = 0;
int average2 = 0;

// Timeout protection
unsigned long lastReceiveTime = 0;
const unsigned long timeout = 2000; // Increased to 2 seconds

// Gradual return to zero
boolean returningToZero = false;
const int returnSpeed = 2; // Degrees per update when returning to zero

// Calibration state
boolean calibrating = false;  // Changed to false - start ready immediately

// Auto timeout for calibration
unsigned long calibrationStartTime = 0;
const unsigned long maxCalibrationTime = 5000; // 5 seconds max calibration

// Debug timing
unsigned long lastDebugPrint = 0;
const unsigned long debugInterval = 500; // Print debug info every 500ms

void setup() {
  Serial.begin(9600);  // Initialize serial communication
  myServo1.attach(servoPin1);  // Attach servo 1 to pin 9
  myServo2.attach(servoPin2);  // Attach servo 2 to pin 10
  inputString.reserve(20);  // Reserve more space for "A:xx,B:xx" format

  // Initialize servos to starting position
  myServo1.write(0);
  myServo2.write(0);
  
  // Test servos
  Serial.println("Testing servos...");
  delay(1000);
  myServo1.write(90);
  Serial.println("Servo 1 -> 90 degrees");
  delay(1000);
  myServo1.write(0);
  Serial.println("Servo 1 -> 0 degrees");
  delay(1000);
  myServo2.write(90);
  Serial.println("Servo 2 -> 90 degrees");
  delay(1000);
  myServo2.write(0);
  Serial.println("Servo 2 -> 0 degrees");
  delay(1000);

  // Initialize the readings arrays
  for (int i = 0; i < numReadings; i++) {
    readings1[i] = 0;
    readings2[i] = 0;
  }

  // Clear serial buffer
  while(Serial.available()) {
    Serial.read();
  }
  
  Serial.println("==== DUAL SERVO RECEIVER STARTED ====");
  Serial.println("Waiting for data from transmitter...");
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
      if (inputString.length() > 20) {
        Serial.println("Buffer overflow - clearing");
        inputString = "";
      }
    }
  }

  // Check if we have received complete data
  if (stringComplete) {
    Serial.print("Received: ");
    Serial.println(inputString);
    Serial.print("Calibrating state: ");
    Serial.println(calibrating ? "YES" : "NO");
    
    // Check for calibration messages
    if (inputString == "CALIBRATING") {
      calibrating = true;
      calibrationStartTime = millis();  // Track when calibration started
      Serial.println(">>> CALIBRATION MODE - Servos at 0");
      // Reset servos to 0 during calibration
      myServo1.write(0);
      myServo2.write(0);
      lastServoPosition1 = 0;
      lastServoPosition2 = 0;
    } else if (inputString == "READY") {
      calibrating = false;
      Serial.println(">>> CALIBRATION COMPLETE - Ready for data");
    } else if (inputString.indexOf("A:") >= 0 && inputString.indexOf("B:") >= 0) {
      // If we receive sensor data, assume calibration is done
      if (calibrating) {
        calibrating = false;
        Serial.println(">>> Auto-exit calibration - Sensor data detected");
      }
      
      // Parse the data format "A:value1,B:value2"
      int aPos = inputString.indexOf("A:");
      int commaPos = inputString.indexOf(",");
      int bPos = inputString.indexOf("B:");
      
      if (aPos >= 0 && commaPos > aPos && bPos > commaPos) {
        // Extract values
        String valueAString = inputString.substring(aPos + 2, commaPos);
        String valueBString = inputString.substring(bPos + 2);
        
        int newFlexValue1 = valueAString.toInt();
        int newFlexValue2 = valueBString.toInt();
        
        Serial.print("Parsed values - A: ");
        Serial.print(newFlexValue1);
        Serial.print(", B: ");
        Serial.println(newFlexValue2);
        
        // Validate the received values (now 0-100 range)
        if (newFlexValue1 >= 0 && newFlexValue1 <= 100) {
          // Apply moving average filter to sensor 1 data
          total1 = total1 - readings1[readIndex1];
          readings1[readIndex1] = newFlexValue1;
          total1 = total1 + readings1[readIndex1];
          readIndex1 = (readIndex1 + 1) % numReadings;
          average1 = total1 / numReadings;
          flexValue1 = average1;
        }
        
        if (newFlexValue2 >= 0 && newFlexValue2 <= 100) {
          // Apply moving average filter to sensor 2 data
          total2 = total2 - readings2[readIndex2];
          readings2[readIndex2] = newFlexValue2;
          total2 = total2 + readings2[readIndex2];
          readIndex2 = (readIndex2 + 1) % numReadings;
          average2 = total2 / numReadings;
          flexValue2 = average2;
        }
      } else {
        Serial.println("ERROR: Invalid data format");
      }
    }

    // Clear the string for next reading
    inputString = "";
    stringComplete = false;

    if (!calibrating) {
      // Direct mapping without the low threshold cutoff for smoother motion
      servoPosition1 = map(flexValue1, 0, maxFlexValue, 0, maxServoAngle);
      servoPosition1 = constrain(servoPosition1, 0, maxServoAngle);
      
      servoPosition2 = map(flexValue2, 0, maxFlexValue, 0, maxServoAngle);
      servoPosition2 = constrain(servoPosition2, 0, maxServoAngle);

      // Update servo 1 position if change exceeds threshold
      if (abs(servoPosition1 - lastServoPosition1) >= threshold) {
        myServo1.write(servoPosition1);
        lastServoPosition1 = servoPosition1;
        // Only print for significant changes
        if (abs(servoPosition1 - lastServoPosition1) > 5) {
          Serial.print("SERVO 1 moved to: ");
          Serial.println(servoPosition1);
        }
      }

      // Update servo 2 position if change exceeds threshold
      if (abs(servoPosition2 - lastServoPosition2) >= threshold) {
        myServo2.write(servoPosition2);
        lastServoPosition2 = servoPosition2;
        // Only print for significant changes
        if (abs(servoPosition2 - lastServoPosition2) > 5) {
          Serial.print("SERVO 2 moved to: ");
          Serial.println(servoPosition2);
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
      Serial.print("Flex values - A: ");
      Serial.print(flexValue1);
      Serial.print(", B: ");
      Serial.println(flexValue2);
      Serial.print("Servo positions - 1: ");
      Serial.print(lastServoPosition1);
      Serial.print(", 2: ");
      Serial.println(lastServoPosition2);
      Serial.print("Raw threshold values - A: ");
      Serial.print(flexValue1 <= lowThreshold ? "BELOW" : "ABOVE");
      Serial.print(", B: ");
      Serial.println(flexValue2 <= lowThreshold ? "BELOW" : "ABOVE");
      Serial.println("==============\n");
    }
  }

  // Timeout protection - gradually return servos to 0 if no data received
  if (millis() - lastReceiveTime > timeout && !calibrating) {
    if (!returningToZero) {
      returningToZero = true;
      Serial.println("TIMEOUT: Gradually returning servos to 0");
    }
    
    // Gradually move servo 1 to 0
    if (lastServoPosition1 > 0) {
      lastServoPosition1 = max(0, lastServoPosition1 - returnSpeed);
      myServo1.write(lastServoPosition1);
    }
    
    // Gradually move servo 2 to 0
    if (lastServoPosition2 > 0) {
      lastServoPosition2 = max(0, lastServoPosition2 - returnSpeed);
      myServo2.write(lastServoPosition2);
    }
  } else {
    returningToZero = false;
  }

  delay(10); // Small delay to prevent overwhelming the system
}