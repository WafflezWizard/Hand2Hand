// Arduino: MULTI FLEX SENSOR (Transmitter) - 10 Sensors NORMALIZED 0-100
// This Arduino reads 10 flex sensors and auto-normalizes to 0-100 range

// Define all flex sensor pins
const int NUM_SENSORS = 10;
const int flexPins[NUM_SENSORS] = {A0, A1, A2, A3, A4, A8, A9, A10, A11, A12};
const char* sensorNames[NUM_SENSORS] = {"A0", "A1", "A2", "A3", "A4", "A8", "A9", "A10", "A11", "A12"};

// Variables for each sensor
int flexValues[NUM_SENSORS] = {0};
int normalizedValues[NUM_SENSORS] = {0};

// Auto-calibration variables for normalization
int minValues[NUM_SENSORS];
int maxValues[NUM_SENSORS];
bool calibrated[NUM_SENSORS] = {false};
const int calibrationReadings = 50; // Number of readings for initial calibration
int calibrationCount[NUM_SENSORS] = {0};

// Moving average filter variables (increased for stability, especially for small ranges)
const int numReadings = 25;  // Increased to 25 for sensors with very small ranges
int readings[NUM_SENSORS][numReadings];
int readIndexes[NUM_SENSORS] = {0};
long totals[NUM_SENSORS] = {0};
int averages[NUM_SENSORS] = {0};

// Variables for stable transmission
int lastSentValues[NUM_SENSORS] = {0};
const int sendThreshold = 5;  // Send when normalized value changes by 5 or more
const int deadbandSize = 3;   // Ignore changes smaller than this (increased for small ranges)

// Debug output timing
unsigned long lastDebugTime = 0;
const unsigned long debugInterval = 3000;

// Calibration phase timing
unsigned long calibrationStartTime = 0;
const unsigned long calibrationDuration = 5000; // 5 seconds for calibration
bool calibrationComplete = false;

void setup() {
  Serial.begin(9600);
  
  // Initialize arrays for all sensors
  for (int i = 0; i < NUM_SENSORS; i++) {
    int initialReading = analogRead(flexPins[i]);
    
    // Initialize min/max values with fixed ranges for specific sensors
    if (i == 0) {  // A0 sensor - set fixed range 49-55
      minValues[i] = 49;
      maxValues[i] = 55;
    } else if (i == 5) {  // A8 sensor (index 5) - set fixed range 0-2
      minValues[i] = 0;
      maxValues[i] = 1;
    } else {
      minValues[i] = initialReading;
      maxValues[i] = initialReading;
    }
    
    // Initialize the readings array for each sensor
    for (int j = 0; j < numReadings; j++) {
      readings[i][j] = initialReading;
      totals[i] += initialReading;
    }
  }
  
  calibrationStartTime = millis();
  lastDebugTime = millis();
  
  // Send ready message
  Serial.println("NORMALIZED MODE - 10 SENSORS (0-100)");
  Serial.println("Pins: A0,A1,A2,A3,A4,A8,A9,A10,A11,A12");
  Serial.println("Starting 5-second calibration phase...");
  Serial.println("Please flex all sensors through their full range!");
}

void loop() {
  // Check if we're still in calibration phase
  if (!calibrationComplete && (millis() - calibrationStartTime < calibrationDuration)) {
    performCalibration();
    return;
  } else if (!calibrationComplete) {
    // Calibration just finished
    calibrationComplete = true;
    Serial.println("\nCalibration complete! Sensor ranges detected:");
    for (int i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(": ");
      Serial.print(minValues[i]);
      Serial.print(" - ");
      Serial.print(maxValues[i]);
      Serial.print(" (range: ");
      Serial.print(maxValues[i] - minValues[i]);
      Serial.println(")");
    }
    Serial.println("Now sending normalized values (0-100)");
    Serial.println("READY");
  }
  
  // Read and normalize all flex sensors
  for (int i = 0; i < NUM_SENSORS; i++) {
    int rawValue = analogRead(flexPins[i]);
    
    // Special handling for sensors with fixed ranges
    if (i == 0) {  // A0 - clamp values outside 49-55 range
      if (rawValue < 49) {
        rawValue = 49;  // Anything below 49 becomes 49 (will map to 0)
      } else if (rawValue > 55) {
        rawValue = 55;  // Anything above 55 becomes 55 (will map to 100)
      }
    } else if (i == 5) {  // A8 - clamp values outside 0-2 range
      if (rawValue < 0) {
        rawValue = 0;   // Anything below 0 becomes 0 (will map to 0)
      } else if (rawValue > 2) {
        rawValue = 1;   // Anything above 2 becomes 2 (will map to 100)
      }
    } else {
      // Continue expanding range if we see values outside current min/max (for other sensors)
      if (rawValue < minValues[i]) {  
        minValues[i] = rawValue;
      }
      if (rawValue > maxValues[i]) {
        maxValues[i] = rawValue;
      }
    }
    
    // Apply moving average filter (increased window for stability)
    totals[i] = totals[i] - readings[i][readIndexes[i]];
    readings[i][readIndexes[i]] = rawValue;
    totals[i] = totals[i] + readings[i][readIndexes[i]];
    readIndexes[i] = (readIndexes[i] + 1) % numReadings;
    averages[i] = totals[i] / numReadings;
    flexValues[i] = averages[i];
    
    // Special handling for fixed-range sensors after filtering
    if (i == 0) {  // A0 - clamp the filtered value too
      if (flexValues[i] < 49) {
        flexValues[i] = 49;  // Ensure filtered value is at least 49
      } else if (flexValues[i] > 55) {
        flexValues[i] = 55;  // Ensure filtered value is at most 55
      }
    } else if (i == 5) {  // A8 - clamp the filtered value too
      if (flexValues[i] < 0) {
        flexValues[i] = 0;   // Ensure filtered value is at least 0
      } else if (flexValues[i] > 2) {
        flexValues[i] = 2;   // Ensure filtered value is at most 2
      }
    }
    
    // Normalize to 0-100 range
    int range = maxValues[i] - minValues[i];
    if (range > 0) {
      int newNormalized = map(flexValues[i], minValues[i], maxValues[i], 0, 100);
      // Constrain to 0-100 range in case of slight overshoot
      newNormalized = constrain(newNormalized, 0, 100);
      
      // For very small ranges (like 0-2 or 49-55), use larger deadband to prevent noise
      int adaptiveDeadband = deadbandSize;
      if (range <= 10) {  // If range is 10 or smaller
        adaptiveDeadband = deadbandSize + 2;  // Use larger deadband
      }
      
      // Apply adaptive deadband to prevent small fluctuations
      if (abs(newNormalized - normalizedValues[i]) > adaptiveDeadband) {
        normalizedValues[i] = newNormalized;
      }
      // If change is within deadband, keep the previous value
      
    } else {
      normalizedValues[i] = 50; // Default to middle if no range detected
    }
  }
  
  // Send data when any sensor value changes significantly
  boolean valueChanged = false;
  for (int i = 0; i < NUM_SENSORS; i++) {
    if (abs(normalizedValues[i] - lastSentValues[i]) >= sendThreshold) {
      valueChanged = true;
      break;
    }
  }
  
  if (valueChanged) {
    // Format: "A0:norm0(raw0),A1:norm1(raw1),A2:norm2(raw2),A3:norm3(raw3),A4:norm4(raw4),A8:norm8(raw8),A9:norm9(raw9),A10:norm10(raw10),A11:norm11(raw11),A12:norm12(raw12)"
    for (int i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(":");
      Serial.print(normalizedValues[i]);  // NORMALIZED VALUES (0-100)
      Serial.print("(");
      Serial.print(flexValues[i]);       // RAW VALUES in parentheses
      Serial.print(")");
      
      if (i < NUM_SENSORS - 1) {
        Serial.print(",");
      }
      
      lastSentValues[i] = normalizedValues[i];
    }
    Serial.print("\n");
    Serial.flush();
  }
  
  // Debug output removed for cleaner serial monitor
  
  delay(20);  // Slightly slower sampling for more stability
}

void performCalibration() {
  // Read all sensors during calibration (except A0 and A8 which have fixed ranges)
  for (int i = 0; i < NUM_SENSORS; i++) {
    int rawValue = analogRead(flexPins[i]);
    
    // Update min/max values (skip A0 and A8 - they have fixed ranges)
    if (i != 0 && i != 5) {  // Skip A0 (index 0) and A8 (index 5)
      if (rawValue < minValues[i]) {
        minValues[i] = rawValue;
      }
      if (rawValue > maxValues[i]) {
        maxValues[i] = rawValue;
      }
    }
  }
  
  // Print calibration progress every second
  static unsigned long lastCalibrationPrint = 0;
  if (millis() - lastCalibrationPrint > 1000) {
    lastCalibrationPrint = millis();
    int remainingTime = (calibrationDuration - (millis() - calibrationStartTime)) / 1000;
    Serial.print("Calibrating... ");
    Serial.print(remainingTime);
    Serial.println(" seconds remaining");
  }
  
  delay(50); // Faster sampling during calibration
}