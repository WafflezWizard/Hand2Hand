#include <Adafruit_NeoPixel.h>
#include <Servo.h>

// ----- CONFIGURATION -----
#define NUM_LEDS 3
#define LED_PIN_1 6  // Strip 1
#define LED_PIN_2 7  // Strip 2
#define SERVO_PIN 13
#define POT_PIN A2
#define PRESSURE_1 A0
#define PRESSURE_2 A1

// ----- LED SETUP -----
Adafruit_NeoPixel strip1(NUM_LEDS, LED_PIN_1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2(NUM_LEDS, LED_PIN_2, NEO_GRB + NEO_KHZ800);

// ----- Servo -----
Servo myServo;
int servoPos = 0;
bool movingForward = true;

void setup() {
  Serial.begin(9600);
  
  strip1.begin();
  strip2.begin();
  strip1.show(); // Initialize all pixels to off
  strip2.show();
  
  myServo.attach(SERVO_PIN);
}

void loop() {
  int pressure1 = analogRead(PRESSURE_1);
  int pressure2 = analogRead(PRESSURE_2);
  int potValue = analogRead(POT_PIN);

  Serial.print("A0: "); Serial.print(pressure1);
  Serial.print(" | A1: "); Serial.print(pressure2);
  Serial.print(" | Pot: "); Serial.println(potValue);

  // ----- Servo Sweep -----
  if (movingForward) {
    servoPos++;
    if (servoPos >= 180) {
      servoPos = 180;
      movingForward = false;
    }
  } else {
    servoPos--;
    if (servoPos <= 0) {
      servoPos = 0;
      movingForward = true;
    }
  }
  myServo.write(servoPos);

  // ----- LED Logic -----
  // Map potentiometer to color
  int greenVal = map(potValue, 80, 1023, 255, 0);
  greenVal = constrain(greenVal, 0, 255);
  int blueVal = map(potValue, 80, 1023, 0, 255);
  blueVal = constrain(blueVal, 0, 255);

  // Strip 1
  if (pressure1 > 100) {
    setStripColor(strip1, 255, 0, 0);  // Red
  } else {
    setStripColor(strip1, 0, greenVal, blueVal);
  }

  // Strip 2
  if (pressure2 > 100) {
    setStripColor(strip2, 255, 0, 0);  // Red
  } else {
    setStripColor(strip2, 0, greenVal, blueVal);
  }

  delay(15);
}

// Helper to set all LEDs in a strip to a color
void setStripColor(Adafruit_NeoPixel& strip, int r, int g, int b) {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}
