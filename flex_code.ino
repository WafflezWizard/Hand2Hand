#include <Servo.h>

// Pin definitions for 5 servo pairs (10 servos total)
// Pair 1
const int servo1Pin = 2;        // Digital pin for servo 1
const int servo2Pin = 3;        // Digital pin for servo 2
const int servo1PotPin = A0;    // Analog pin for servo 1 potentiometer
const int servo2PotPin = A1;    // Analog pin for servo 2 potentiometer

// Pair 2
const int servo3Pin = 4;        // Digital pin for servo 3
const int servo4Pin = 5;        // Digital pin for servo 4
const int servo3PotPin = A2;    // Analog pin for servo 3 potentiometer
const int servo4PotPin = A3;    // Analog pin for servo 4 potentiometer

// Pair 3
const int servo5Pin = 6;        // Digital pin for servo 5
const int servo6Pin = 7;        // Digital pin for servo 6
const int servo5PotPin = A4;    // Analog pin for servo 5 potentiometer
const int servo6PotPin = A5;    // Analog pin for servo 6 potentiometer

// Pair 4
const int servo7Pin = 8;        // Digital pin for servo 7
const int servo8Pin = 9;        // Digital pin for servo 8
const int servo7PotPin = A6;    // Analog pin for servo 7 potentiometer
const int servo8PotPin = A7;    // Analog pin for servo 8 potentiometer

// Pair 5
const int servo9Pin = 10;       // Digital pin for servo 9
const int servo10Pin = 11;      // Digital pin for servo 10
const int servo9PotPin = A8;    // Analog pin for servo 9 potentiometer
const int servo10PotPin = A9;   // Analog pin for servo 10 potentiometer

// Create servo objects
Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Servo servo5;
Servo servo6;
Servo servo7;
Servo servo8;
Servo servo9;
Servo servo10;

// State tracking booleans
bool servo1Writing = false;
bool servo2Writing = false;
bool servo3Writing = false;
bool servo4Writing = false;
bool servo5Writing = false;
bool servo6Writing = false;
bool servo7Writing = false;
bool servo8Writing = false;
bool servo9Writing = false;
bool servo10Writing = false;

// Position tracking variables
int pot1Value = 0;
int pot2Value = 0;
int pot3Value = 0;
int pot4Value = 0;
int pot5Value = 0;
int pot6Value = 0;
int pot7Value = 0;
int pot8Value = 0;
int pot9Value = 0;
int pot10Value = 0;

int prevPot1Value = 0;
int prevPot2Value = 0;
int prevPot3Value = 0;
int prevPot4Value = 0;
int prevPot5Value = 0;
int prevPot6Value = 0;
int prevPot7Value = 0;
int prevPot8Value = 0;
int prevPot9Value = 0;
int prevPot10Value = 0;

int servo1Angle = 90;
int servo2Angle = 90;
int servo3Angle = 90;
int servo4Angle = 90;
int servo5Angle = 90;
int servo6Angle = 90;
int servo7Angle = 90;
int servo8Angle = 90;
int servo9Angle = 90;
int servo10Angle = 90;

// Movement detection
const int movementThreshold = 15;          // Threshold for movement detection
const int continuedMovementThreshold = 8;  // Threshold for continued movement
const int stableMeasurements = 5;          // Number of stable readings to confirm movement has stopped

// Stability tracking
int stable1Count = 0;
int stable2Count = 0;
int stable3Count = 0;
int stable4Count = 0;
int stable5Count = 0;
int stable6Count = 0;
int stable7Count = 0;
int stable8Count = 0;
int stable9Count = 0;
int stable10Count = 0;

// Filtering
const int numReadings = 3;    // Number of readings to average for filtering
int pot1Readings[3];
int pot2Readings[3];
int pot3Readings[3];
int pot4Readings[3];
int pot5Readings[3];
int pot6Readings[3];
int pot7Readings[3];
int pot8Readings[3];
int pot9Readings[3];
int pot10Readings[3];
int readIndex = 0;

// Servo pair amplification factors (how much the paired servo should exaggerate movement)
const float amplificationFactor = 1.5;  // 50% exaggeration

void setup() {
  Serial.begin(9600);
  Serial.println("TEN SERVO MIRRORING SYSTEM (5 PAIRS)");
  
  // Initialize all servos
  servo1.attach(servo1Pin);
  servo2.attach(servo2Pin);
  servo3.attach(servo3Pin);
  servo4.attach(servo4Pin);
  servo5.attach(servo5Pin);
  servo6.attach(servo6Pin);
  servo7.attach(servo7Pin);
  servo8.attach(servo8Pin);
  servo9.attach(servo9Pin);
  servo10.attach(servo10Pin);
  
  // Center all servos at 90 degrees then detach
  servo1.write(90);
  servo2.write(90);
  servo3.write(90);
  servo4.write(90);
  servo5.write(90);
  servo6.write(90);
  servo7.write(90);
  servo8.write(90);
  servo9.write(90);
  servo10.write(90);
  delay(1000);
  
  // Detach all servos to allow manual movement
  servo1.detach();
  servo2.detach();
  servo3.detach();
  servo4.detach();
  servo5.detach();
  servo6.detach();
  servo7.detach();
  servo8.detach();
  servo9.detach();
  servo10.detach();
  
  // Initialize readings arrays
  for (int i = 0; i < numReadings; i++) {
    pot1Readings[i] = analogRead(servo1PotPin);
    pot2Readings[i] = analogRead(servo2PotPin);
    pot3Readings[i] = analogRead(servo3PotPin);
    pot4Readings[i] = analogRead(servo4PotPin);
    pot5Readings[i] = analogRead(servo5PotPin);
    pot6Readings[i] = analogRead(servo6PotPin);
    pot7Readings[i] = analogRead(servo7PotPin);
    pot8Readings[i] = analogRead(servo8PotPin);
    pot9Readings[i] = analogRead(servo9PotPin);
    pot10Readings[i] = analogRead(servo10PotPin);
  }
  
  // Set initial values
  prevPot1Value = getAveragePot1();
  prevPot2Value = getAveragePot2();
  prevPot3Value = getAveragePot3();
  prevPot4Value = getAveragePot4();
  prevPot5Value = getAveragePot5();
  prevPot6Value = getAveragePot6();
  prevPot7Value = getAveragePot7();
  prevPot8Value = getAveragePot8();
  prevPot9Value = getAveragePot9();
  prevPot10Value = getAveragePot10();
  
  Serial.println("\n=== SYSTEM READY ===");
  Serial.println("Manually move any servo");
  Serial.println("All servos are DETACHED and can be moved manually");
}

// Get filtered pot values
int getAveragePot1() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot1Readings[i];
  }
  return total / numReadings;
}

int getAveragePot2() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot2Readings[i];
  }
  return total / numReadings;
}

int getAveragePot3() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot3Readings[i];
  }
  return total / numReadings;
}

int getAveragePot4() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot4Readings[i];
  }
  return total / numReadings;
}

int getAveragePot5() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot5Readings[i];
  }
  return total / numReadings;
}

int getAveragePot6() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot6Readings[i];
  }
  return total / numReadings;
}

int getAveragePot7() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot7Readings[i];
  }
  return total / numReadings;
}

int getAveragePot8() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot8Readings[i];
  }
  return total / numReadings;
}

int getAveragePot9() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot9Readings[i];
  }
  return total / numReadings;
}

int getAveragePot10() {
  int total = 0;
  for (int i = 0; i < numReadings; i++) {
    total += pot10Readings[i];
  }
  return total / numReadings;
}

void loop() {
  // Update readings arrays
  readIndex = (readIndex + 1) % numReadings;
  pot1Readings[readIndex] = analogRead(servo1PotPin);
  pot2Readings[readIndex] = analogRead(servo2PotPin);
  pot3Readings[readIndex] = analogRead(servo3PotPin);
  pot4Readings[readIndex] = analogRead(servo4PotPin);
  pot5Readings[readIndex] = analogRead(servo5PotPin);
  pot6Readings[readIndex] = analogRead(servo6PotPin);
  pot7Readings[readIndex] = analogRead(servo7PotPin);
  pot8Readings[readIndex] = analogRead(servo8PotPin);
  pot9Readings[readIndex] = analogRead(servo9PotPin);
  pot10Readings[readIndex] = analogRead(servo10PotPin);
  
  // Get filtered pot values
  pot1Value = getAveragePot1();
  pot2Value = getAveragePot2();
  pot3Value = getAveragePot3();
  pot4Value = getAveragePot4();
  pot5Value = getAveragePot5();
  pot6Value = getAveragePot6();
  pot7Value = getAveragePot7();
  pot8Value = getAveragePot8();
  pot9Value = getAveragePot9();
  pot10Value = getAveragePot10();
  
  // Log selected servo positions for debugging (showing just pairs 1 and 5 to avoid flooding serial)
  Serial.print("Pair 1: ");
  Serial.print(servo1Angle);
  Serial.print("°/");
  Serial.print(servo2Angle);
  Serial.print("° | Pair 5: ");
  Serial.print(servo9Angle);
  Serial.print("°/");
  Serial.print(servo10Angle);
  Serial.println("°");
  
  // Handle all 5 servo pairs
  handleServoPair1();
  handleServoPair2();
  handleServoPair3();
  handleServoPair4();
  handleServoPair5();
  
  // Update previous values for next comparison
  prevPot1Value = pot1Value;
  prevPot2Value = pot2Value;
  prevPot3Value = pot3Value;
  prevPot4Value = pot4Value;
  prevPot5Value = pot5Value;
  prevPot6Value = pot6Value;
  prevPot7Value = pot7Value;
  prevPot8Value = pot8Value;
  prevPot9Value = pot9Value;
  prevPot10Value = pot10Value;
  
  delay(100);  // Short delay for responsiveness
}

// Handle the mirroring between Servo 1 and Servo 2 (Pair 1)
void handleServoPair1() {
  // SERVO 1 CONTROLS SERVO 2
  if (!servo1Writing && !servo2Writing) {
    int pot1Change = abs(pot1Value - prevPot1Value);
    
    if (pot1Change > movementThreshold) {
      Serial.println("\n!!! SERVO 1 MOVED MANUALLY !!!");
      
      servo1Writing = true;
      stable1Count = 0;
      
      // Convert pot value to angle (0-180)
      servo1Angle = map(pot1Value, 0, 1023, 0, 180);
      servo1Angle = constrain(servo1Angle, 0, 180);
      
      // Calculate exaggerated angle for servo 2
      servo2Angle = map((pot1Value * amplificationFactor), 0, 1023, 0, 180);
      servo2Angle = constrain(servo2Angle, 0, 180);
      
      // Attach servo 2 to receive commands
      servo2.attach(servo2Pin);
      Serial.println("SERVO 2 ATTACHED - will now follow servo 1");
    }
  }
  
  // Execute servo 1 -> servo 2 control
  if (servo1Writing) {
    int pot1Change = abs(pot1Value - prevPot1Value);
    
    if (pot1Change > continuedMovementThreshold) {
      servo1Angle = map(pot1Value, 0, 1023, 0, 180);
      servo1Angle = constrain(servo1Angle, 0, 180);
      
      servo2Angle = map((pot1Value * amplificationFactor), 0, 1023, 0, 180);
      servo2Angle = constrain(servo2Angle, 0, 180);
      
      stable1Count = 0;
      
      Serial.print("Pair 1: Servo 2 following to ");
      Serial.println(servo2Angle);
      
      servo2.write(servo2Angle);
    } 
    else {
      stable1Count++;
      
      if (pot1Change > 3) {
        stable1Count = 0;
      }
      
      if (stable1Count >= stableMeasurements) {
        servo1Writing = false;
        servo2.detach();
        Serial.println("*** PAIR 1 COMPLETE - Servo 2 detached ***");
      }
    }
  }
  
  // SERVO 2 CONTROLS SERVO 1
  if (!servo2Writing && !servo1Writing) {
    int pot2Change = abs(pot2Value - prevPot2Value);
    
    if (pot2Change > movementThreshold) {
      Serial.println("\n!!! SERVO 2 MOVED MANUALLY !!!");
      
      servo2Writing = true;
      stable2Count = 0;
      
      servo2Angle = map(pot2Value, 0, 1023, 0, 180);
      servo2Angle = constrain(servo2Angle, 0, 180);
      
      servo1Angle = map((pot2Value * amplificationFactor), 0, 1023, 0, 180);
      servo1Angle = constrain(servo1Angle, 0, 180);
      
      servo1.attach(servo1Pin);
      Serial.println("SERVO 1 ATTACHED - will now follow servo 2");
    }
  }
  
  // Execute servo 2 -> servo 1 control
  if (servo2Writing) {
    int pot2Change = abs(pot2Value - prevPot2Value);
    
    if (pot2Change > continuedMovementThreshold) {
      servo2Angle = map(pot2Value, 0, 1023, 0, 180);
      servo2Angle = constrain(servo2Angle, 0, 180);
      
      servo1Angle = map((pot2Value * amplificationFactor), 0, 1023, 0, 180);
      servo1Angle = constrain(servo1Angle, 0, 180);
      
      stable2Count = 0;
      
      Serial.print("Pair 1: Servo 1 following to ");
      Serial.println(servo1Angle);
      
      servo1.write(servo1Angle);
    } 
    else {
      stable2Count++;
      
      if (pot2Change > 3) {
        stable2Count = 0;
      }
      
      if (stable2Count >= stableMeasurements) {
        servo2Writing = false;
        servo1.detach();
        Serial.println("*** PAIR 1 COMPLETE - Servo 1 detached ***");
      }
    }
  }
}

// Handle the mirroring between Servo 3 and Servo 4 (Pair 2)
void handleServoPair2() {
  // SERVO 3 CONTROLS SERVO 4
  if (!servo3Writing && !servo4Writing) {
    int pot3Change = abs(pot3Value - prevPot3Value);
    
    if (pot3Change > movementThreshold) {
      Serial.println("\n!!! SERVO 3 MOVED MANUALLY !!!");
      
      servo3Writing = true;
      stable3Count = 0;
      
      servo3Angle = map(pot3Value, 0, 1023, 0, 180);
      servo3Angle = constrain(servo3Angle, 0, 180);
      
      servo4Angle = map((pot3Value * amplificationFactor), 0, 1023, 0, 180);
      servo4Angle = constrain(servo4Angle, 0, 180);
      
      servo4.attach(servo4Pin);
      Serial.println("SERVO 4 ATTACHED - will now follow servo 3");
    }
  }
  
  // Execute servo 3 -> servo 4 control
  if (servo3Writing) {
    int pot3Change = abs(pot3Value - prevPot3Value);
    
    if (pot3Change > continuedMovementThreshold) {
      servo3Angle = map(pot3Value, 0, 1023, 0, 180);
      servo3Angle = constrain(servo3Angle, 0, 180);
      
      servo4Angle = map((pot3Value * amplificationFactor), 0, 1023, 0, 180);
      servo4Angle = constrain(servo4Angle, 0, 180);
      
      stable3Count = 0;
      
      Serial.print("Pair 2: Servo 4 following to ");
      Serial.println(servo4Angle);
      
      servo4.write(servo4Angle);
    } 
    else {
      stable3Count++;
      
      if (pot3Change > 3) {
        stable3Count = 0;
      }
      
      if (stable3Count >= stableMeasurements) {
        servo3Writing = false;
        servo4.detach();
        Serial.println("*** PAIR 2 COMPLETE - Servo 4 detached ***");
      }
    }
  }
  
  // SERVO 4 CONTROLS SERVO 3
  if (!servo4Writing && !servo3Writing) {
    int pot4Change = abs(pot4Value - prevPot4Value);
    
    if (pot4Change > movementThreshold) {
      Serial.println("\n!!! SERVO 4 MOVED MANUALLY !!!");
      
      servo4Writing = true;
      stable4Count = 0;
      
      servo4Angle = map(pot4Value, 0, 1023, 0, 180);
      servo4Angle = constrain(servo4Angle, 0, 180);
      
      servo3Angle = map((pot4Value * amplificationFactor), 0, 1023, 0, 180);
      servo3Angle = constrain(servo3Angle, 0, 180);
      
      servo3.attach(servo3Pin);
      Serial.println("SERVO 3 ATTACHED - will now follow servo 4");
    }
  }
  
  // Execute servo 4 -> servo 3 control
  if (servo4Writing) {
    int pot4Change = abs(pot4Value - prevPot4Value);
    
    if (pot4Change > continuedMovementThreshold) {
      servo4Angle = map(pot4Value, 0, 1023, 0, 180);
      servo4Angle = constrain(servo4Angle, 0, 180);
      
      servo3Angle = map((pot4Value * amplificationFactor), 0, 1023, 0, 180);
      servo3Angle = constrain(servo3Angle, 0, 180);
      
      stable4Count = 0;
      
      Serial.print("Pair 2: Servo 3 following to ");
      Serial.println(servo3Angle);
      
      servo3.write(servo3Angle);
    } 
    else {
      stable4Count++;
      
      if (pot4Change > 3) {
        stable4Count = 0;
      }
      
      if (stable4Count >= stableMeasurements) {
        servo4Writing = false;
        servo3.detach();
        Serial.println("*** PAIR 2 COMPLETE - Servo 3 detached ***");
      }
    }
  }
}

// Handle the mirroring between Servo 5 and Servo 6 (Pair 3)
void handleServoPair3() {
  // SERVO 5 CONTROLS SERVO 6
  if (!servo5Writing && !servo6Writing) {
    int pot5Change = abs(pot5Value - prevPot5Value);
    
    if (pot5Change > movementThreshold) {
      Serial.println("\n!!! SERVO 5 MOVED MANUALLY !!!");
      
      servo5Writing = true;
      stable5Count = 0;
      
      servo5Angle = map(pot5Value, 0, 1023, 0, 180);
      servo5Angle = constrain(servo5Angle, 0, 180);
      
      servo6Angle = map((pot5Value * amplificationFactor), 0, 1023, 0, 180);
      servo6Angle = constrain(servo6Angle, 0, 180);
      
      servo6.attach(servo6Pin);
      Serial.println("SERVO 6 ATTACHED - will now follow servo 5");
    }
  }
  
  // Execute servo 5 -> servo 6 control
  if (servo5Writing) {
    int pot5Change = abs(pot5Value - prevPot5Value);
    
    if (pot5Change > continuedMovementThreshold) {
      servo5Angle = map(pot5Value, 0, 1023, 0, 180);
      servo5Angle = constrain(servo5Angle, 0, 180);
      
      servo6Angle = map((pot5Value * amplificationFactor), 0, 1023, 0, 180);
      servo6Angle = constrain(servo6Angle, 0, 180);
      
      stable5Count = 0;
      
      Serial.print("Pair 3: Servo 6 following to ");
      Serial.println(servo6Angle);
      
      servo6.write(servo6Angle);
    } 
    else {
      stable5Count++;
      
      if (pot5Change > 3) {
        stable5Count = 0;
      }
      
      if (stable5Count >= stableMeasurements) {
        servo5Writing = false;
        servo6.detach();
        Serial.println("*** PAIR 3 COMPLETE - Servo 6 detached ***");
      }
    }
  }
  
  // SERVO 6 CONTROLS SERVO 5
  if (!servo6Writing && !servo5Writing) {
    int pot6Change = abs(pot6Value - prevPot6Value);
    
    if (pot6Change > movementThreshold) {
      Serial.println("\n!!! SERVO 6 MOVED MANUALLY !!!");
      
      servo6Writing = true;
      stable6Count = 0;
      
      servo6Angle = map(pot6Value, 0, 1023, 0, 180);
      servo6Angle = constrain(servo6Angle, 0, 180);
      
      servo5Angle = map((pot6Value * amplificationFactor), 0, 1023, 0, 180);
      servo5Angle = constrain(servo5Angle, 0, 180);
      
      servo5.attach(servo5Pin);
      Serial.println("SERVO 5 ATTACHED - will now follow servo 6");
    }
  }
  
  // Execute servo 6 -> servo 5 control
  if (servo6Writing) {
    int pot6Change = abs(pot6Value - prevPot6Value);
    
    if (pot6Change > continuedMovementThreshold) {
      servo6Angle = map(pot6Value, 0, 1023, 0, 180);
      servo6Angle = constrain(servo6Angle, 0, 180);
      
      servo5Angle = map((pot6Value * amplificationFactor), 0, 1023, 0, 180);
      servo5Angle = constrain(servo5Angle, 0, 180);
      
      stable6Count = 0;
      
      Serial.print("Pair 3: Servo 5 following to ");
      Serial.println(servo5Angle);
      
      servo5.write(servo5Angle);
    } 
    else {
      stable6Count++;
      
      if (pot6Change > 3) {
        stable6Count = 0;
      }
      
      if (stable6Count >= stableMeasurements) {
        servo6Writing = false;
        servo5.detach();
        Serial.println("*** PAIR 3 COMPLETE - Servo 5 detached ***");
      }
    }
  }
}

// Handle the mirroring between Servo 7 and Servo 8 (Pair 4)
void handleServoPair4() {
  // SERVO 7 CONTROLS SERVO 8
  if (!servo7Writing && !servo8Writing) {
    int pot7Change = abs(pot7Value - prevPot7Value);
    
    if (pot7Change > movementThreshold) {
      Serial.println("\n!!! SERVO 7 MOVED MANUALLY !!!");
      
      servo7Writing = true;
      stable7Count = 0;
      
      servo7Angle = map(pot7Value, 0, 1023, 0, 180);
      servo7Angle = constrain(servo7Angle, 0, 180);
      
      servo8Angle = map((pot7Value * amplificationFactor), 0, 1023, 0, 180);
      servo8Angle = constrain(servo8Angle, 0, 180);
      
      servo8.attach(servo8Pin);
      Serial.println("SERVO 8 ATTACHED - will now follow servo 7");
    }
  }
  
  // Execute servo 7 -> servo 8 control
  if (servo7Writing) {
    int pot7Change = abs(pot7Value - prevPot7Value);
    
    if (pot7Change > continuedMovementThreshold) {
      servo7Angle = map(pot7Value, 0, 1023, 0, 180);
      servo7Angle = constrain(servo7Angle, 0, 180);
      
      servo8Angle = map((pot7Value * amplificationFactor), 0, 1023, 0, 180);
      servo8Angle = constrain(servo8Angle, 0, 180);
      
      stable7Count = 0;
      
      Serial.print("Pair 4: Servo 8 following to ");
      Serial.println(servo8Angle);
      
      servo8.write(servo8Angle);
    } 
    else {
      stable7Count++;
      
      if (pot7Change > 3) {
        stable7Count = 0;
      }
      
      if (stable7Count >= stableMeasurements) {
        servo7Writing = false;
        servo8.detach();
        Serial.println("*** PAIR 4 COMPLETE - Servo 8 detached ***");
      }
    }
  }
  
  // SERVO 8 CONTROLS SERVO 7
  if (!servo8Writing && !servo7Writing) {
    int pot8Change = abs(pot8Value - prevPot8Value);
    
    if (pot8Change > movementThreshold) {
      Serial.println("\n!!! SERVO 8 MOVED MANUALLY !!!");
      
      servo8Writing = true;
      stable8Count = 0;
      
      servo8Angle = map(pot8Value, 0, 1023, 0, 180);
      servo8Angle = constrain(servo8Angle, 0, 180);
      
      servo7Angle = map((pot8Value * amplificationFactor), 0, 1023, 0, 180);
      servo7Angle = constrain(servo7Angle, 0, 180);
      
      servo7.attach(servo7Pin);
      Serial.println("SERVO 7 ATTACHED - will now follow servo 8");
    }
  }
  
  // Execute servo 8 -> servo 7 control
  if (servo8Writing) {
    int pot8Change = abs(pot8Value - prevPot8Value);
    
    if (pot8Change > continuedMovementThreshold) {
      servo8Angle = map(pot8Value, 0, 1023, 0, 180);
      servo8Angle = constrain(servo8Angle, 0, 180);
      
      servo7Angle = map((pot8Value * amplificationFactor), 0, 1023, 0, 180);
      servo7Angle = constrain(servo7Angle, 0, 180);
      
      stable8Count = 0;
      
      Serial.print("Pair 4: Servo 7 following to ");
      Serial.println(servo7Angle);
      
      servo7.write(servo7Angle);
    } 
    else {
      stable8Count++;
      
      if (pot8Change > 3) {
        stable8Count = 0;
      }
      
      if (stable8Count >= stableMeasurements) {
        servo8Writing = false;
        servo7.detach();
        Serial.println("*** PAIR 4 COMPLETE - Servo 7 detached ***");
      }
    }
  }
}

// Handle the mirroring between Servo 9 and Servo 10 (Pair 5)
void handleServoPair5() {
  // SERVO 9 CONTROLS SERVO 10
  if (!servo9Writing && !servo10Writing) {
    int pot9Change = abs(pot9Value - prevPot9Value);
    
    if (pot9Change > movementThreshold) {
      Serial.println("\n!!! SERVO 9 MOVED MANUALLY !!!");
      
      servo9Writing = true;
      stable9Count = 0;
      
      servo9Angle = map(pot9Value, 0, 1023, 0, 180);
      servo9Angle = constrain(servo9Angle, 0, 180);
      
      servo10Angle = map((pot9Value * amplificationFactor), 0, 1023, 0, 180);
      servo10Angle = constrain(servo10Angle, 0, 180);
      
      servo10.attach(servo10Pin);
      Serial.println("SERVO 10 ATTACHED - will now follow servo 9");
    }
  }
  
  // Execute servo 9 -> servo 10 control
  if (servo9Writing) {
    int pot9Change = abs(pot9Value - prevPot9Value);
    
    if (pot9Change > continuedMovementThreshold) {
      servo9Angle = map(pot9Value, 0, 1023, 0, 180);
      servo9Angle = constrain(servo9Angle, 0, 180);
      
      servo10Angle = map((pot9Value * amplificationFactor), 0, 1023, 0, 180);
      servo10Angle = constrain(servo10Angle, 0, 180);
      
      stable9Count = 0;
      
      Serial.print("Pair 5: Servo 10 following to ");
      Serial.println(servo10Angle);
      
      servo10.write(servo10Angle);
    } 
    else {
      stable9Count++;
      
      if (pot9Change > 3) {
        stable9Count = 0;
      }
      
      if (stable9Count >= stableMeasurements) {
        servo9Writing = false;
        servo10.detach();
        Serial.println("*** PAIR 5 COMPLETE - Servo 10 detached ***");
      }
    }
  }
  
  // SERVO 10 CONTROLS SERVO 9
  if (!servo10Writing && !servo9Writing) {
    int pot10Change = abs(pot10Value - prevPot10Value);
    
    if (pot10Change > movementThreshold) {
      Serial.println("\n!!! SERVO 10 MOVED MANUALLY !!!");
      
      servo10Writing = true;
      stable10Count = 0;
      
      servo10Angle = map(pot10Value, 0, 1023, 0, 180);
      servo10Angle = constrain(servo10Angle, 0, 180);
      
      servo9Angle = map((pot10Value * amplificationFactor), 0, 1023, 0, 180);
      servo9Angle = constrain(servo9Angle, 0, 180);
      
      servo9.attach(servo9Pin);
      Serial.println("SERVO 9 ATTACHED - will now follow servo 10");
    }
  }
  
  // Execute servo 10 -> servo 9 control
  if (servo10Writing) {
    int pot10Change = abs(pot10Value - prevPot10Value);
    
    if (pot10Change > continuedMovementThreshold) {
      servo10Angle = map(pot10Value, 0, 1023, 0, 180);
      servo10Angle = constrain(servo10Angle, 0, 180);
      
      servo9Angle = map((pot10Value * amplificationFactor), 0, 1023, 0, 180);
      servo9Angle = constrain(servo9Angle, 0, 180);
      
      stable10Count = 0;
      
      Serial.print("Pair 5: Servo 9 following to ");
      Serial.println(servo9Angle);
      
      servo9.write(servo9Angle);
    } 
    else {
      stable10Count++;
      
      if (pot10Change > 3) {
        stable10Count = 0;
      }
      
      if (stable10Count >= stableMeasurements) {
        servo10Writing = false;
        servo9.detach();
        Serial.println("*** PAIR 5 COMPLETE - Servo 9 detached ***");
      }
    }
  }
}