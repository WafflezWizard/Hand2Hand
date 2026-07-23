// Arduino: COMBINED FLEX SENSOR & SERVO CONTROL with NeoPixel LEDs
// Single Arduino reads 10 flex sensors and controls 10 servos directly
// Memory optimized for Arduino Mega (required for enough pins)

#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// System configuration
const byte NUM_SENSORS = 10;

// Pin mappings
const byte flexPins[NUM_SENSORS] = {A0, A1, A2, A3, A4, A5, A6, A7, A8, A9};
const byte servoPins[NUM_SENSORS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
const char* sensorNames[NUM_SENSORS] = {"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9"};

// LED pins
const byte LED_HAND1_PIN = 22;  // Hand 1 NeoPixel
const byte LED_HAND2_PIN = 23;  // Hand 2 NeoPixel

// Pressure sensor pins
const byte PRESSURE_HAND1 = A10;  // Hand 1 pressure sensor
const byte PRESSURE_HAND2 = A11;  // Hand 2 pressure sensor
const int PRESSURE_THRESHOLD = 100;

// NeoPixel setup
const byte NUM_PIXELS_PER_STRIP = 10;
Adafruit_NeoPixel hand1LED(NUM_PIXELS_PER_STRIP, LED_HAND1_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel hand2LED(NUM_PIXELS_PER_STRIP, LED_HAND2_PIN, NEO_GRB + NEO_KHZ800);

// LED colors
const uint32_t COLOR_GREEN = 0x00FF00;    // Green - normal operation
const uint32_t COLOR_RED = 0xFF0000;      // Red - lockout active
const uint32_t COLOR_BLUE = 0x0000FF;     // Blue - calibration/flash mode
const uint32_t COLOR_OFF = 0x000000;      // Off - for flashing

// Hand grouping
const byte HAND1_START = 0;  // A0-A4 (indices 0-4)
const byte HAND1_END = 4;
const byte HAND2_START = 5;  // A5-A9 (indices 5-9)  
const byte HAND2_END = 9;

// Create servo objects
Servo myServos[NUM_SENSORS];

// Flex sensor variables
int flexValues[NUM_SENSORS] = {0};
int normalizedValues[NUM_SENSORS] = {0};
int minValues[NUM_SENSORS];
int maxValues[NUM_SENSORS];

// Servo variables
byte servoPositions[NUM_SENSORS] = {0};
byte lastServoPositions[NUM_SENSORS] = {0};

// Anti-feedback system
const byte SIGNIFICANT_CHANGE = 10;
const unsigned int LOCKOUT_TIME = 1500;
unsigned long sensorLockoutTime[NUM_SENSORS];
byte sensorLocked = 0;  // Bit flags for memory efficiency
byte lastSignificantValues[NUM_SENSORS] = {0};

// Sensor pairs for anti-feedback (A0<->A5, A1<->A6, etc.)
const byte sensorPairs[NUM_SENSORS] = {5, 6, 7, 8, 9, 0, 1, 2, 3, 4};

// Filtering system (improved from transmitter code)
const byte numReadings = 10;  // More readings for better filtering
int readings[NUM_SENSORS][numReadings];
byte readIndexes[NUM_SENSORS] = {0};
long totals[NUM_SENSORS] = {0};
int averages[NUM_SENSORS] = {0};

// Calibration variables
bool calibrationComplete = false;
unsigned long calibrationStartTime = 0;
const unsigned long calibrationDuration = 5000; // 5 seconds

// Pressure sensor variables for LED flashing
boolean flashingHand1 = false;
boolean flashingHand2 = false;
unsigned long lastFlashTime = 0;
boolean flashState = false;
const unsigned int flashInterval = 300;
boolean lastPressureHand1 = false;
boolean lastPressureHand2 = false;

// Timing variables
unsigned long lastLEDUpdate = 0;
unsigned long lastDebugPrint = 0;
unsigned long lastFlexOutput = 0;  // For continuous flex value output
const byte ledUpdateInterval = 100;
const unsigned int debugInterval = 3000;
const unsigned int flexOutputInterval = 500;  // Output flex values every 500ms

// Control flags
boolean enableLockoutMessages = false;  // Set to false to disable lockout spam

void setup() {
  Serial.begin(9600);
  
  // Initialize pressure sensor pins
  pinMode(PRESSURE_HAND1, INPUT);
  pinMode(PRESSURE_HAND2, INPUT);
  
  // Initialize NeoPixels
  hand1LED.begin();
  hand2LED.begin();
  hand1LED.setBrightness(50);
  hand2LED.setBrightness(50);
  setLEDColor(COLOR_GREEN, COLOR_GREEN);
  
  // Initialize flex sensors and servos
  for (byte i = 0; i < NUM_SENSORS; i++) {
    // Initialize servo
    myServos[i].attach(servoPins[i]);
    myServos[i].write(0);
    
    // Initialize flex sensor calibration (improved method)
    int initialReading = analogRead(flexPins[i]);
    minValues[i] = 1023;  // Start with max possible value
    maxValues[i] = 0;     // Start with min possible value
    
    // Initialize filtering arrays with initial reading
    for (byte j = 0; j < numReadings; j++) {
      readings[i][j] = initialReading;
      totals[i] += initialReading;
    }
    averages[i] = initialReading;
    
    sensorLockoutTime[i] = 0;
  }
  
  // Test systems
  testServos();
  testLEDs();
  
  Serial.println(F("==== COMBINED FLEX SENSOR & SERVO SYSTEM ===="));
  Serial.println(F("Hand 1: A0-A4 -> Servos 2-6 (LED Pin 22)"));
  Serial.println(F("Hand 2: A5-A9 -> Servos 7-11 (LED Pin 23)"));
  Serial.println(F("Pressure: A10=Hand1 Flash, A11=Hand2 Flash"));
  Serial.println(F("Starting 5-second calibration..."));
  Serial.println(F("Please flex all sensors through their full range!"));
  
  calibrationStartTime = millis();
}

// Helper functions
void setLEDColor(uint32_t hand1Color, uint32_t hand2Color) {
  for (byte i = 0; i < NUM_PIXELS_PER_STRIP; i++) {
    hand1LED.setPixelColor(i, hand1Color);
    hand2LED.setPixelColor(i, hand2Color);
  }
  hand1LED.show();
  hand2LED.show();
}

boolean isSensorLocked(byte index) {
  return (sensorLocked >> index) & 1;
}

void setSensorLocked(byte index, boolean locked) {
  if (locked) {
    sensorLocked |= (1 << index);
  } else {
    sensorLocked &= ~(1 << index);
  }
}

void testServos() {
  Serial.println(F("Testing servos..."));
  for (byte i = 0; i < NUM_SENSORS; i++) {
    myServos[i].write(45);
    delay(100);
    myServos[i].write(0);
    delay(50);
  }
}

void testLEDs() {
  Serial.println(F("Testing LEDs..."));
  setLEDColor(COLOR_RED, COLOR_RED);
  delay(300);
  setLEDColor(COLOR_BLUE, COLOR_BLUE);
  delay(300);
  setLEDColor(COLOR_GREEN, COLOR_GREEN);
}

void checkPressureSensors() {
  // Check Hand 1 pressure sensor (A10) - starts Hand 1 flashing
  int pressureHand1 = analogRead(PRESSURE_HAND1);
  boolean currentPressureHand1 = pressureHand1 > PRESSURE_THRESHOLD;
  if (currentPressureHand1 && !lastPressureHand1) {  // Rising edge
    if (!flashingHand1) {  // Only start flashing if not already flashing
      flashingHand1 = true;
    }
  }
  lastPressureHand1 = currentPressureHand1;
  
  // Check Hand 2 pressure sensor (A11) - stops Hand 1 flashing, starts Hand 2 flashing
  int pressureHand2 = analogRead(PRESSURE_HAND2);
  boolean currentPressureHand2 = pressureHand2 > PRESSURE_THRESHOLD;
  if (currentPressureHand2 && !lastPressureHand2) {  // Rising edge
    if (flashingHand1) {
      // Stop Hand 1 flashing if it's currently flashing
      flashingHand1 = false;
    } else if (!flashingHand2) {
      // Start Hand 2 flashing if Hand 1 isn't flashing and Hand 2 isn't already flashing
      flashingHand2 = true;
    } else {
      // Stop Hand 2 flashing if it's currently flashing
      flashingHand2 = false;
    }
  }
  lastPressureHand2 = currentPressureHand2;
}

void updateLEDs() {
  // Handle flashing for each hand independently
  uint32_t hand1Color, hand2Color;
  
  if (flashingHand1) {
    // Hand 1 is flashing
    if (millis() - lastFlashTime > flashInterval) {
      flashState = !flashState;
      lastFlashTime = millis();
    }
    hand1Color = flashState ? COLOR_BLUE : COLOR_OFF;
  } else {
    // Hand 1 normal behavior
    if (!calibrationComplete) {
      hand1Color = COLOR_BLUE;  // Calibration mode
    } else {
      // Check lockout status for Hand 1
      boolean hand1Locked = false;
      for (byte i = HAND1_START; i <= HAND1_END; i++) {
        if (isSensorLocked(i)) {
          hand1Locked = true;
          break;
        }
      }
      hand1Color = hand1Locked ? COLOR_RED : COLOR_GREEN;
    }
  }
  
  if (flashingHand2) {
    // Hand 2 is flashing (sync with hand 1 flash timing)
    hand2Color = flashState ? COLOR_BLUE : COLOR_OFF;
  } else {
    // Hand 2 normal behavior
    if (!calibrationComplete) {
      hand2Color = COLOR_BLUE;  // Calibration mode
    } else {
      // Check lockout status for Hand 2
      boolean hand2Locked = false;
      for (byte i = HAND2_START; i <= HAND2_END; i++) {
        if (isSensorLocked(i)) {
          hand2Locked = true;
          break;
        }
      }
      hand2Color = hand2Locked ? COLOR_RED : COLOR_GREEN;
    }
  }
  
  setLEDColor(hand1Color, hand2Color);
}

void performCalibration() {
  // Read all sensors during calibration (improved method)
  for (byte i = 0; i < NUM_SENSORS; i++) {
    int rawValue = analogRead(flexPins[i]);
    
    // Apply filtering during calibration too
    totals[i] = totals[i] - readings[i][readIndexes[i]];
    readings[i][readIndexes[i]] = rawValue;
    totals[i] = totals[i] + readings[i][readIndexes[i]];
    readIndexes[i] = (readIndexes[i] + 1) % numReadings;
    averages[i] = totals[i] / numReadings;
    
    // Track min/max values during calibration
    if (averages[i] < minValues[i]) minValues[i] = averages[i];
    if (averages[i] > maxValues[i]) maxValues[i] = averages[i];
  }
  
  // Print calibration progress every second
  static unsigned long lastCalibrationPrint = 0;
  if (millis() - lastCalibrationPrint > 1000) {
    lastCalibrationPrint = millis();
    int remainingTime = (calibrationDuration - (millis() - calibrationStartTime)) / 1000;
    Serial.print(F("Calibrating... "));
    Serial.print(remainingTime);
    Serial.println(F(" seconds remaining"));
  }
}

void loop() {
  // Check pressure sensors
  checkPressureSensors();
  
  // Handle calibration phase
  if (!calibrationComplete && (millis() - calibrationStartTime < calibrationDuration)) {
    performCalibration();
    
    // Update LEDs during calibration
    if (millis() - lastLEDUpdate > ledUpdateInterval) {
      lastLEDUpdate = millis();
      updateLEDs();
    }
    
    delay(50);
    return;
  } else if (!calibrationComplete) {
    // Calibration just finished - ensure reasonable ranges
    calibrationComplete = true;
    
    for (byte i = 0; i < NUM_SENSORS; i++) {
      // Ensure we have reasonable ranges for all sensors
      if (maxValues[i] - minValues[i] < 50) {
        minValues[i] -= 25;
        maxValues[i] += 25;
      }
      
      // Add small margin to prevent edge clipping
      minValues[i] -= 5;
      maxValues[i] += 5;
      
      // Ensure values stay within ADC range
      minValues[i] = constrain(minValues[i], 0, 1023);
      maxValues[i] = constrain(maxValues[i], 0, 1023);
    }
    
    Serial.println(F("\nCalibration complete! Sensor ranges:"));
    for (byte i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(F(": "));
      Serial.print(minValues[i]);
      Serial.print(F(" - "));
      Serial.print(maxValues[i]);
      Serial.print(F(" (range: "));
      Serial.print(maxValues[i] - minValues[i]);
      Serial.println(F(")"));
    }
    Serial.println(F("System ready!"));
  }
  
  // Read and process flex sensors (EXACTLY like transmitter code)
  for (byte i = 0; i < NUM_SENSORS; i++) {
    int rawValue = analogRead(flexPins[i]);
    
    // Apply moving average filter
    totals[i] = totals[i] - readings[i][readIndexes[i]];
    readings[i][readIndexes[i]] = rawValue;
    totals[i] = totals[i] + readings[i][readIndexes[i]];
    readIndexes[i] = (readIndexes[i] + 1) % numReadings;
    averages[i] = totals[i] / numReadings;
    flexValues[i] = averages[i];
  }
  
  // Auto-calibration for all sensors (EXACTLY like transmitter code)
  for (byte i = 0; i < NUM_SENSORS; i++) {
    // Continuous calibration
    boolean rangeUpdated = false;
    
    if (flexValues[i] < minValues[i]) {
      minValues[i] = flexValues[i] - 5;
      minValues[i] = constrain(minValues[i], 0, 1023);
      rangeUpdated = true;
    }
    if (flexValues[i] > maxValues[i]) {
      maxValues[i] = flexValues[i] + 5;
      maxValues[i] = constrain(maxValues[i], 0, 1023);
      rangeUpdated = true;
    }
    
    // Gradual range tightening when no updates needed
    if (!rangeUpdated) {
      if (minValues[i] < flexValues[i] - 100) minValues[i]++;
      if (maxValues[i] > flexValues[i] + 100) maxValues[i]--;
    }
  }
  
  // Normalize all values to 0-100 range (EXACTLY like transmitter code)
  for (byte i = 0; i < NUM_SENSORS; i++) {
    if (maxValues[i] > minValues[i]) {
      // Normal range mapping for all sensors
      normalizedValues[i] = map(flexValues[i], minValues[i], maxValues[i], 0, 100);
      normalizedValues[i] = constrain(normalizedValues[i], 0, 100);
    } else {
      normalizedValues[i] = 50; // Default to middle if no range detected
    }
  }
  
  // Anti-feedback processing
  unsigned long currentTime = millis();
  
  for (byte i = 0; i < NUM_SENSORS; i++) {
    // Check for significant changes
    if (abs(normalizedValues[i] - lastSignificantValues[i]) >= SIGNIFICANT_CHANGE) {
      lastSignificantValues[i] = normalizedValues[i];
      
      // Lock paired sensor
      byte pairedSensor = sensorPairs[i];
      setSensorLocked(pairedSensor, true);
      sensorLockoutTime[pairedSensor] = currentTime;
      setSensorLocked(i, false);  // Keep this sensor active
      
      if (enableLockoutMessages) {
        Serial.print(F(">>> "));
        Serial.print(sensorNames[i]);
        Serial.print(F(" moved - locking "));
        Serial.println(sensorNames[pairedSensor]);
      }
    }
    
    // Check lockout expiration
    if (isSensorLocked(i) && (currentTime - sensorLockoutTime[i] > LOCKOUT_TIME)) {
      setSensorLocked(i, false);
    }
  }
  
  // Update servos
  for (byte i = 0; i < NUM_SENSORS; i++) {
    if (!isSensorLocked(i)) {
      byte newPosition = map(normalizedValues[i], 0, 100, 0, 180);
      if (abs(newPosition - lastServoPositions[i]) >= 1) {
        myServos[i].write(newPosition);
        lastServoPositions[i] = newPosition;
      }
    }
  }
  
  // Update LEDs
  if (millis() - lastLEDUpdate > ledUpdateInterval) {
    lastLEDUpdate = millis();
    updateLEDs();
  }
  
  // Modified flex value output - new format matching your request
  if (millis() - lastFlexOutput > flexOutputInterval) {
    lastFlexOutput = millis();
    
    // Output in requested format: A0:43 ([Raw Value]) (Hand 1 ACTIVE), etc.
    for (byte i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(F(":"));
      Serial.print(normalizedValues[i]);  // Normalized value (0-100)
      Serial.print(F(" (["));
      Serial.print(flexValues[i]);        // Raw filtered value
      Serial.print(F("]) ("));
      
      // Determine hand
      if (i >= HAND1_START && i <= HAND1_END) {
        Serial.print(F("Hand 1"));
      } else {
        Serial.print(F("Hand 2"));
      }
      
      // Add status
      if (isSensorLocked(i)) {
        Serial.print(F(" LOCKED"));
      } else {
        Serial.print(F(" ACTIVE"));
      }
      
      Serial.print(F(")"));
      
      // Add comma and space between sensors (except for last one)
      if (i < NUM_SENSORS - 1) {
        Serial.print(F(","));
      }
    }
    Serial.println();  // New line at end of complete reading
  }
  
  // Debug output with status summary (less frequent)
  if (millis() - lastDebugPrint > debugInterval) {
    lastDebugPrint = millis();
    
    Serial.print(F(">>> Status: "));
    byte lockCount = 0;
    for (byte i = 0; i < NUM_SENSORS; i++) {
      if (isSensorLocked(i)) lockCount++;
    }
    Serial.print(lockCount);
    Serial.print(F(" locked, Flash H1="));
    Serial.print(flashingHand1 ? F("ON") : F("OFF"));
    Serial.print(F(" H2="));
    Serial.println(flashingHand2 ? F("ON") : F("OFF"));
  }
  
  delay(10);
}