// Define all flex sensor pins
const int NUM_SENSORS = 10;
const int flexPins[NUM_SENSORS] = {A0, A1, A2, A3, A4, A8, A9, A10, A11, A12};
const char* sensorNames[NUM_SENSORS] = {"A0", "A1", "A2", "A3", "A4", "A8", "A9", "A10", "A11", "A12"};

// Variables for each sensor
int flexValues[NUM_SENSORS] = {0};

// Auto-calibration variables for all sensors
int minFlexValues[NUM_SENSORS];
int maxFlexValues[NUM_SENSORS];

boolean calibrated = false;
unsigned long calibrationTime = 3000;
unsigned long startTime = 0;

// Moving average filter variables
const int numReadings = 10;
int readings[NUM_SENSORS][numReadings];
int readIndexes[NUM_SENSORS] = {0};
long totals[NUM_SENSORS] = {0};
int averages[NUM_SENSORS] = {0};

// Variables for stable transmission
int lastSentValues[NUM_SENSORS] = {0};
const int sendThreshold = 1;

// Debug output timing
unsigned long lastDebugTime = 0;
const unsigned long debugInterval = 5000; // Print raw values every 5 seconds

void setup() {
  Serial.begin(9600);
  
  // Initialize arrays for all sensors
  for (int i = 0; i < NUM_SENSORS; i++) {
    // Set default min/max values
    minFlexValues[i] = 1023;
    maxFlexValues[i] = 0;
    
    // Initialize the readings array for each sensor
    int initialReading = analogRead(flexPins[i]);
    for (int j = 0; j < numReadings; j++) {
      readings[i][j] = initialReading;
      totals[i] += initialReading;
    }
  }
  
  startTime = millis();
  lastDebugTime = millis();
  
  // Send calibration message
  Serial.println("CALIBRATING 10 SENSORS");
  Serial.println("Pins: A0,A1,A2,A3,A4,A8,A9,A10,A11,A12");
  Serial.println("Enhanced range for A0: 30-60 mapped to 0-100");
}

void loop() {
  // Read all flex sensors
  for (int i = 0; i < NUM_SENSORS; i++) {
    int rawValue = analogRead(flexPins[i]);
    
    // Apply moving average filter
    totals[i] = totals[i] - readings[i][readIndexes[i]];
    readings[i][readIndexes[i]] = rawValue;
    totals[i] = totals[i] + readings[i][readIndexes[i]];
    readIndexes[i] = (readIndexes[i] + 1) % numReadings;
    averages[i] = totals[i] / numReadings;
    flexValues[i] = averages[i];
  }
  
  // Auto-calibration phase
  if (!calibrated) {
    // Track min/max for all sensors
    for (int i = 0; i < NUM_SENSORS; i++) {
      if (flexValues[i] < minFlexValues[i]) minFlexValues[i] = flexValues[i];
      if (flexValues[i] > maxFlexValues[i]) maxFlexValues[i] = flexValues[i];
    }
    
    // Check if calibration period is over
    if (millis() - startTime > calibrationTime) {
      calibrated = true;
      
      // Ensure we have reasonable ranges for all sensors
      for (int i = 0; i < NUM_SENSORS; i++) {
        if (maxFlexValues[i] - minFlexValues[i] < 50) {
          minFlexValues[i] -= 25;
          maxFlexValues[i] += 25;
        }
        
        // Add small margin to prevent edge clipping
        minFlexValues[i] -= 5;
        maxFlexValues[i] += 5;
      }
      
      Serial.println("READY");
      
      // Print calibration ranges
      Serial.println("Calibration Ranges:");
      for (int i = 0; i < NUM_SENSORS; i++) {
        Serial.print(sensorNames[i]);
        Serial.print(": ");
        Serial.print(minFlexValues[i]);
        Serial.print(" - ");
        Serial.println(maxFlexValues[i]);
      }
    }
  } else {
    // Continuous calibration for all sensors (except A0 if using enhanced range)
    for (int i = 0; i < NUM_SENSORS; i++) {
      // Skip A0 if we're using the enhanced range
      if (i == 0 && useEnhancedA0Range) continue;
      
      boolean rangeUpdated = false;
      
      if (flexValues[i] < minFlexValues[i]) {
        minFlexValues[i] = flexValues[i] - 5;
        rangeUpdated = true;
      }
      if (flexValues[i] > maxFlexValues[i]) {
        maxFlexValues[i] = flexValues[i] + 5;
        rangeUpdated = true;
      }
      
      if (!rangeUpdated) {
        if (minFlexValues[i] < flexValues[i] - 100) minFlexValues[i]++;
        if (maxFlexValues[i] > flexValues[i] + 100) maxFlexValues[i]--;
      }
    }
  }
  
  // Normalize all values to 0-100 range
  int normalizedValues[NUM_SENSORS] = {0};
  for (int i = 0; i < NUM_SENSORS; i++) {
    if (maxFlexValues[i] > minFlexValues[i]) {
      // Normal range mapping for other sensors
      normalizedValues[i] = map(flexValues[i], minFlexValues[i], maxFlexValues[i], 0, 100);
      normalizedValues[i] = constrain(normalizedValues[i], 0, 100);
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
  
  if (calibrated && valueChanged) {
    // Format: "A0:val0,A1:val1,A2:val2,A3:val3,A4:val4,A8:val8,A9:val9,A10:val10,A11:val11,A12:val12"
    for (int i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(":");
      Serial.print(normalizedValues[i]);
      
      if (i < NUM_SENSORS - 1) {
        Serial.print(",");
      }
      
      lastSentValues[i] = normalizedValues[i];
    }
    Serial.print("\n");
    Serial.flush();
  }
  
  // Periodically print raw values for debugging
  if (millis() - lastDebugTime > debugInterval) {
    lastDebugTime = millis();
    
    Serial.println("\n=== RAW READINGS ===");
    for (int i = 0; i < NUM_SENSORS; i++) {
      Serial.print(sensorNames[i]);
      Serial.print(": Raw=");
      Serial.print(flexValues[i]);
      
      Serial.print(", Normalized=");
      
      Serial.println(normalizedValues[i]);
    }
    Serial.println("===================\n");
  }
  
  delay(20);
}