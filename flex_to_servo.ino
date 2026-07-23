// Arduino 1: FLEX SENSOR (Transmitter) - Auto-Normalizing Version
// This Arduino reads the flex sensor and transmits normalized data (0-100)

const int flexPin = A0;
int flexValue = 0;

// Auto-calibration variables
int minFlexValue = 1023;  // Start with max possible value
int maxFlexValue = 0;     // Start with min possible value
boolean calibrated = false;
unsigned long calibrationTime = 3000; // 3 seconds for initial calibration (reduced from 5)
unsigned long startTime = 0;

// Moving average filter variables
const int numReadings = 10;
int readings[10];
int readIndex = 0;
long total = 0;
int average = 0;

// Variables for stable transmission
int lastSentValue = 0;
const int sendThreshold = 1;  // More responsive (reduced from 2)

void setup() {
  Serial.begin(9600);
  
  // Initialize the readings array with initial sensor reading
  int initialReading = analogRead(flexPin);
  for (int i = 0; i < numReadings; i++) {
    readings[i] = initialReading;
    total += initialReading;
  }
  
  startTime = millis();
  
  // Send calibration message
  Serial.println("CALIBRATING");
}

void loop() {
  // Read the flex sensor
  int rawValue = analogRead(flexPin);
  
  // Apply moving average filter
  total = total - readings[readIndex];
  readings[readIndex] = rawValue;
  total = total + readings[readIndex];
  readIndex = (readIndex + 1) % numReadings;
  
  average = total / numReadings;
  flexValue = average;
  
  // Auto-calibration phase
  if (!calibrated) {
    // Track min/max during calibration
    if (flexValue < minFlexValue) minFlexValue = flexValue;
    if (flexValue > maxFlexValue) maxFlexValue = flexValue;
    
    // Check if calibration period is over
    if (millis() - startTime > calibrationTime) {
      calibrated = true;
      
      // Ensure we have a reasonable range
      if (maxFlexValue - minFlexValue < 50) {
        // If range is too small, expand it
        minFlexValue -= 25;
        maxFlexValue += 25;
      }
      
      // Add small margin to prevent edge clipping
      minFlexValue -= 5;
      maxFlexValue += 5;
      
      Serial.println("READY");
    }
  } else {
    // Continuous calibration - expand range if we see new extremes
    boolean rangeUpdated = false;
    
    if (flexValue < minFlexValue) {
      minFlexValue = flexValue - 5;
      rangeUpdated = true;
    }
    if (flexValue > maxFlexValue) {
      maxFlexValue = flexValue + 5;
      rangeUpdated = true;
    }
    
    // Optional: slowly contract range if not seeing extremes
    // This helps adapt to sensor drift over time
    if (!rangeUpdated) {
      if (minFlexValue < flexValue - 100) minFlexValue++;
      if (maxFlexValue > flexValue + 100) maxFlexValue--;
    }
  }
  
  // Normalize the value to 0-100 range
  int normalizedValue = 0;
  if (maxFlexValue > minFlexValue) {
    normalizedValue = map(flexValue, minFlexValue, maxFlexValue, 0, 100);
    normalizedValue = constrain(normalizedValue, 0, 100);
  }
  
  // Send data immediately after calibration or when value changes
  if (calibrated && abs(normalizedValue - lastSentValue) >= sendThreshold) {
    Serial.print(normalizedValue);
    Serial.print("\n");
    Serial.flush();
    
    lastSentValue = normalizedValue;
  }
  
  delay(20);
}