// Arduino: MULTI SERVO CONTROL (Receiver) - Memory Optimized Version with NeoPixel LEDs
// This Arduino receives 10 flex sensor data and controls 10 servos
// Memory optimized to fit on Arduino Uno/Nano

#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// Define all servo pins
const int NUM_SERVOS = 10;
const byte servoPins[NUM_SERVOS] PROGMEM = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
const char sensorNames[NUM_SERVOS][4] PROGMEM = {"A0", "A1", "A2", "A3", "A4", "A8", "A9", "A10", "A11", "A12"};

// Pressure sensor pins (on this Arduino, not from transmitter)
const byte PRESSURE_SENSOR_A0 = A0;
const byte PRESSURE_SENSOR_A1 = A1;
const int PRESSURE_THRESHOLD = 100;  // Adjust based on your pressure sensors

// NeoPixel LED setup - adjust NUM_PIXELS_PER_STRIP based on your LED strips
const byte NUM_PIXELS_PER_STRIP = 10;  // Change this to match your LED strip length
Adafruit_NeoPixel hand1LED(NUM_PIXELS_PER_STRIP, 12, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel hand2LED(NUM_PIXELS_PER_STRIP, 13, NEO_GRB + NEO_KHZ800);

// LED colors (stored in PROGMEM to save RAM)
const uint32_t COLOR_GREEN = 0x00FF00;    // Green - normal operation
const uint32_t COLOR_RED = 0xFF0000;      // Red - lockout active
const uint32_t COLOR_BLUE = 0x0000FF;     // Blue - calibration mode
const uint32_t COLOR_OFF = 0x000000;      // Off - for flashing

// Create servo objects
Servo myServos[NUM_SERVOS];

// Essential variables only
byte flexValues[NUM_SERVOS] = {0};        // 0-100 values fit in byte
byte servoPositions[NUM_SERVOS] = {0};    // 0-180 values fit in byte
byte lastServoPositions[NUM_SERVOS] = {0};

// Anti-feedback system - simplified
const byte SIGNIFICANT_CHANGE = 10;
const unsigned int LOCKOUT_TIME = 1500;  // ms
unsigned long sensorLockoutTime[NUM_SERVOS];
byte sensorLocked = 0;  // Use bit flags instead of boolean array (saves 9 bytes)
byte lastSignificantValues[NUM_SERVOS] = {0};

// Sensor pairs stored in PROGMEM
const byte sensorPairs[NUM_SERVOS] PROGMEM = {5, 6, 7, 8, 9, 0, 1, 2, 3, 4};

// Reduced filtering - smaller arrays
const byte numReadings = 3;  // Reduced from 5 to save memory
int readings[NUM_SERVOS][numReadings];
byte readIndexes[NUM_SERVOS] = {0};
int totals[NUM_SERVOS] = {0};

// Serial reception - smaller buffer
String inputString = "";
boolean stringComplete = false;

// Timing variables
unsigned long lastReceiveTime = 0;
unsigned long lastLEDUpdate = 0;
unsigned long lastDebugPrint = 0;
const unsigned int timeout = 2000;
const byte ledUpdateInterval = 100;
const unsigned int debugInterval = 3000;

// State flags
boolean calibrating = false;
unsigned long calibrationStartTime = 0;

// Pressure sensor variables
boolean flashingMode = false;
unsigned long lastFlashTime = 0;
boolean flashState = false;
const unsigned int flashInterval = 300;  // Flash every 300ms
boolean lastPressureA0 = false;
boolean lastPressureA1 = false;

// Control flags
boolean enableLockoutMessages = true;

void setup() {
  Serial.begin(9600);
  inputString.reserve(150);  // Reduced buffer size
  
  // Initialize pressure sensor pins
  pinMode(PRESSURE_SENSOR_A0, INPUT);
  pinMode(PRESSURE_SENSOR_A1, INPUT);
  
  // Initialize NeoPixels
  hand1LED.begin();
  hand2LED.begin();
  hand1LED.setBrightness(30);  // Reduced brightness to save power
  hand2LED.setBrightness(30);
  setLEDColor(COLOR_GREEN);
  
  // Initialize servos and arrays
  for (byte i = 0; i < NUM_SERVOS; i++) {
    myServos[i].attach(pgm_read_byte(&servoPins[i]));
    myServos[i].write(0);
    
    // Initialize readings arrays
    for (byte j = 0; j < numReadings; j++) {
      readings[i][j] = 0;
    }
    sensorLockoutTime[i] = 0;
  }
  
  // Quick servo test
  testServos();
  testLEDs();
  
  // Clear serial buffer
  while(Serial.available()) Serial.read();
  
  Serial.println(F("==== MULTI SERVO RECEIVER READY ===="));
  Serial.println(F("Hand 1: A0-A4 -> Servos 2-6 (Green LED Pin 12)"));
  Serial.println(F("Hand 2: A8-A12 -> Servos 7-11 (Green LED Pin 13)"));
  Serial.println(F("LED: GREEN=Normal, RED=Lockout, BLUE=Calibration"));
  Serial.println(F("Pressure Sensors: A0=Start Flash, A1=Stop Flash"));
  Serial.println(F("Waiting for data..."));
}

// Helper functions to save memory
void setLEDColor(uint32_t color) {
  // Set all pixels on both strips to the same color
  for (byte i = 0; i < NUM_PIXELS_PER_STRIP; i++) {
    hand1LED.setPixelColor(i, color);
    hand2LED.setPixelColor(i, color);
  }
  hand1LED.show();
  hand2LED.show();
}

void checkPressureSensors() {
  // Read pressure sensors
  int pressureA0 = analogRead(PRESSURE_SENSOR_A0);
  int pressureA1 = analogRead(PRESSURE_SENSOR_A1);
  
  // Check for pressure on A0 (start flashing)
  boolean currentPressureA0 = pressureA0 > PRESSURE_THRESHOLD;
  if (currentPressureA0 && !lastPressureA0) {  // Rising edge (just pressed)
    flashingMode = true;
    flashState = true;
    lastFlashTime = millis();
    Serial.println(F(">>> A0 pressed - Starting blue flash mode"));
  }
  lastPressureA0 = currentPressureA0;
  
  // Check for pressure on A1 (stop flashing)
  boolean currentPressureA1 = pressureA1 > PRESSURE_THRESHOLD;
  if (currentPressureA1 && !lastPressureA1) {  // Rising edge (just pressed)
    flashingMode = false;
    Serial.println(F(">>> A1 pressed - Stopping flash mode"));
  }
  lastPressureA1 = currentPressureA1;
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
  for (byte i = 0; i < NUM_SERVOS; i++) {
    myServos[i].write(45);
    delay(150);
    myServos[i].write(0);
    delay(100);
  }
}

void testLEDs() {
  Serial.println(F("Testing LEDs..."));
  setLEDColor(COLOR_RED);
  delay(300);
  setLEDColor(COLOR_BLUE);
  delay(300);
  setLEDColor(COLOR_GREEN);
  delay(300);
}

void updateLEDs() {
  // If in flashing mode, override normal LED behavior
  if (flashingMode) {
    // Handle flashing blue LEDs
    if (millis() - lastFlashTime > flashInterval) {
      flashState = !flashState;
      lastFlashTime = millis();
      
      uint32_t flashColor = flashState ? COLOR_BLUE : COLOR_OFF;
      setLEDColor(flashColor);
    }
    return;  // Exit early, don't do normal LED updates
  }
  
  // Normal LED behavior (when not flashing)
  // Check lockout status for each hand
  boolean hand1Locked = false;
  boolean hand2Locked = false;
  
  // Hand 1: indices 0-4
  for (byte i = 0; i <= 4; i++) {
    if (isSensorLocked(i)) {
      hand1Locked = true;
      break;
    }
  }
  
  // Hand 2: indices 5-9
  for (byte i = 5; i <= 9; i++) {
    if (isSensorLocked(i)) {
      hand2Locked = true;
      break;
    }
  }
  
  // Update LEDs - set all pixels on each strip
  uint32_t hand1Color = calibrating ? COLOR_BLUE : (hand1Locked ? COLOR_RED : COLOR_GREEN);
  uint32_t hand2Color = calibrating ? COLOR_BLUE : (hand2Locked ? COLOR_RED : COLOR_GREEN);
  
  // Set all pixels on Hand 1 strip
  for (byte i = 0; i < NUM_PIXELS_PER_STRIP; i++) {
    hand1LED.setPixelColor(i, hand1Color);
  }
  
  // Set all pixels on Hand 2 strip
  for (byte i = 0; i < NUM_PIXELS_PER_STRIP; i++) {
    hand2LED.setPixelColor(i, hand2Color);
  }
  
  hand1LED.show();
  hand2LED.show();
}

void loop() {
  // Check pressure sensors first
  checkPressureSensors();
  
  // Serial processing
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    
    if (inChar == '\n') {
      stringComplete = true;
      lastReceiveTime = millis();
    } else {
      inputString += inChar;
      if (inputString.length() > 150) {
        inputString = "";  // Prevent overflow
      }
    }
  }

  // Process received data
  if (stringComplete) {
    // Check for calibration messages
    if (inputString.indexOf(F("NORMALIZED MODE")) >= 0) {
      calibrating = true;
      calibrationStartTime = millis();
      Serial.println(F(">>> CALIBRATION MODE"));
      for (byte i = 0; i < NUM_SERVOS; i++) {
        myServos[i].write(0);
        lastServoPositions[i] = 0;
      }
    } else if (inputString == F("READY")) {
      calibrating = false;
      Serial.println(F(">>> READY"));
    } else if (!calibrating && inputString.indexOf(F("A0:")) >= 0) {
      // Parse data format: "A0:norm(raw),A1:norm(raw)..."
      
      for (byte i = 0; i < NUM_SERVOS; i++) {
        // Create search string from PROGMEM
        char sensorName[4];
        strcpy_P(sensorName, sensorNames[i]);
        String searchString = String(sensorName) + ":";
        
        int sensorPos = inputString.indexOf(searchString);
        if (sensorPos >= 0) {
          int valueStart = sensorPos + searchString.length();
          int valueEnd = inputString.indexOf("(", valueStart);
          if (valueEnd < 0) valueEnd = inputString.indexOf(",", valueStart);
          if (valueEnd < 0) valueEnd = inputString.length();
          
          String valueString = inputString.substring(valueStart, valueEnd);
          int newFlexValue = valueString.toInt();
          
          if (newFlexValue >= 0 && newFlexValue <= 100) {
            // Simple filtering
            totals[i] = totals[i] - readings[i][readIndexes[i]];
            readings[i][readIndexes[i]] = newFlexValue;
            totals[i] = totals[i] + readings[i][readIndexes[i]];
            readIndexes[i] = (readIndexes[i] + 1) % numReadings;
            flexValues[i] = totals[i] / numReadings;
          }
        }
      }
    }

    inputString = "";
    stringComplete = false;

    if (!calibrating) {
      // Anti-feedback processing
      unsigned long currentTime = millis();
      
      for (byte i = 0; i < NUM_SERVOS; i++) {
        // Check for significant changes
        if (abs(flexValues[i] - lastSignificantValues[i]) >= SIGNIFICANT_CHANGE) {
          lastSignificantValues[i] = flexValues[i];
          
          // Lock paired sensor
          byte pairedSensor = pgm_read_byte(&sensorPairs[i]);
          setSensorLocked(pairedSensor, true);
          sensorLockoutTime[pairedSensor] = currentTime;
          setSensorLocked(i, false);  // Keep this sensor active
          
          if (enableLockoutMessages) {
            Serial.print(F(">>> Locking sensor "));
            Serial.println(pairedSensor);
          }
        }
        
        // Check lockout expiration
        if (isSensorLocked(i) && (currentTime - sensorLockoutTime[i] > LOCKOUT_TIME)) {
          setSensorLocked(i, false);
        }
      }
      
      // Update servos
      for (byte i = 0; i < NUM_SERVOS; i++) {
        if (!isSensorLocked(i)) {
          byte newPosition = map(flexValues[i], 0, 100, 0, 180);
          if (abs(newPosition - lastServoPositions[i]) >= 1) {
            myServos[i].write(newPosition);
            lastServoPositions[i] = newPosition;
          }
        }
      }
    }
  }

  // Update LEDs periodically
  if (millis() - lastLEDUpdate > ledUpdateInterval) {
    lastLEDUpdate = millis();
    updateLEDs();
  }

  // Calibration timeout
  if (calibrating && millis() - calibrationStartTime > 5000) {
    calibrating = false;
    Serial.println(F(">>> Calibration timeout"));
  }

  // Debug output (reduced frequency)
  if (millis() - lastDebugPrint > debugInterval) {
    lastDebugPrint = millis();
    if (!calibrating) {
      Serial.print(F("Status: "));
      byte lockCount = 0;
      for (byte i = 0; i < NUM_SERVOS; i++) {
        if (isSensorLocked(i)) lockCount++;
      }
      Serial.print(lockCount);
      Serial.println(F(" sensors locked"));
    }
  }

  // Timeout protection - removed returning to zero functionality
  // Servos will maintain their last position if communication is lost

  delay(10);
}