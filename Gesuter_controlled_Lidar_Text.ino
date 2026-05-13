// =====================================================
// 4 VL53L0X + 8x20 NEOPIXEL MATRIX
// FINAL EQUAL PRIORITY GESTURE SYSTEM
// =====================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include "Adafruit_VL53L0X.h"

// =====================================================
// MATRIX
// =====================================================
#define LED_PIN 5

Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(
  20, 8, LED_PIN,
  NEO_MATRIX_TOP + NEO_MATRIX_LEFT +
  NEO_MATRIX_ROWS + NEO_MATRIX_ZIGZAG,
  NEO_GRB + NEO_KHZ800
);

// =====================================================
// I2C
// =====================================================
#define SDA_PIN 21
#define SCL_PIN 22

// =====================================================
// XSHUT PINS
// =====================================================
#define LEFT_XSHUT   26
#define DOWN_XSHUT   14
#define RIGHT_XSHUT  27
#define TOP_XSHUT    13

// =====================================================
// SENSOR OBJECTS
// =====================================================
Adafruit_VL53L0X leftSensor;
Adafruit_VL53L0X downSensor;
Adafruit_VL53L0X rightSensor;
Adafruit_VL53L0X topSensor;

// =====================================================
// PREVIOUS VALUES
// =====================================================
float prevLeft  = 300;
float prevDown  = 300;
float prevRight = 300;
float prevTop   = 300;

// =====================================================
// FILTERED VALUES
// =====================================================
float leftFiltered  = 300;
float downFiltered  = 300;
float rightFiltered = 300;
float topFiltered   = 300;

// =====================================================
// DISPLAY VARIABLES
// =====================================================
String currentText = "READY";

bool locked = false;

unsigned long triggerTime = 0;

const unsigned long HOLD_TIME = 5000;

int scrollX = 20;

// =====================================================
// THRESHOLD
// =====================================================
const int THRESHOLD = 8;

// =====================================================
// SCROLL TEXT
// =====================================================
void scrollText(String text, uint8_t r, uint8_t g, uint8_t b) {

  matrix.fillScreen(0);

  matrix.setCursor(scrollX, 1);

  matrix.setTextColor(matrix.Color(r, g, b));

  matrix.print(text);

  matrix.show();

  scrollX--;

  int textWidth = text.length() * 6;

  if (scrollX < -textWidth) {

    scrollX = matrix.width();
  }
}

// =====================================================
// SET DISPLAY
// =====================================================
void setDisplay(String txt) {

  currentText = txt;

  locked = true;

  triggerTime = millis();

  scrollX = matrix.width();

  Serial.print("DISPLAY: ");
  Serial.println(txt);
}

// =====================================================
// GET DISTANCE
// =====================================================
int getDistance(Adafruit_VL53L0X &sensor, int oldValue) {

  VL53L0X_RangingMeasurementData_t measure;

  sensor.rangingTest(&measure, false);

  if (measure.RangeStatus != 4 &&
      measure.RangeMilliMeter > 20 &&
      measure.RangeMilliMeter < 2000) {

    return measure.RangeMilliMeter;
  }

  return oldValue;
}

// =====================================================
// SETUP
// =====================================================
void setup() {

  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // ===================================================
  // MATRIX
  // ===================================================
  matrix.begin();

  matrix.setBrightness(40);

  matrix.setTextWrap(false);

  matrix.setTextSize(1);

  matrix.fillScreen(0);

  matrix.show();

  // ===================================================
  // XSHUT
  // ===================================================
  pinMode(LEFT_XSHUT, OUTPUT);
  pinMode(DOWN_XSHUT, OUTPUT);
  pinMode(RIGHT_XSHUT, OUTPUT);
  pinMode(TOP_XSHUT, OUTPUT);

  // TURN OFF ALL
  digitalWrite(LEFT_XSHUT, LOW);
  digitalWrite(DOWN_XSHUT, LOW);
  digitalWrite(RIGHT_XSHUT, LOW);
  digitalWrite(TOP_XSHUT, LOW);

  delay(200);

  // ===================================================
  // LEFT SENSOR
  // ===================================================
  digitalWrite(LEFT_XSHUT, HIGH);

  delay(100);

  if (!leftSensor.begin(0x30)) {

    Serial.println("LEFT FAILED");

    while (1);
  }

  // ===================================================
  // DOWN SENSOR
  // ===================================================
  digitalWrite(DOWN_XSHUT, HIGH);

  delay(100);

  if (!downSensor.begin(0x31)) {

    Serial.println("DOWN FAILED");

    while (1);
  }

  // ===================================================
  // RIGHT SENSOR
  // ===================================================
  digitalWrite(RIGHT_XSHUT, HIGH);

  delay(100);

  if (!rightSensor.begin(0x32)) {

    Serial.println("RIGHT FAILED");

    while (1);
  }

  // ===================================================
  // TOP SENSOR
  // ===================================================
  digitalWrite(TOP_XSHUT, HIGH);

  delay(100);

  if (!topSensor.begin(0x33)) {

    Serial.println("TOP FAILED");

    while (1);
  }

  Serial.println("SYSTEM READY");
}

// =====================================================
// LOOP
// =====================================================
void loop() {

  // ===================================================
  // RAW VALUES
  // ===================================================
  int leftRaw  = getDistance(leftSensor, prevLeft);

  int downRaw  = getDistance(downSensor, prevDown);

  int rightRaw = getDistance(rightSensor, prevRight);

  int topRaw   = getDistance(topSensor, prevTop);

  // ===================================================
  // FILTERING
  // ===================================================
  leftFiltered  = (leftFiltered * 0.7) + (leftRaw * 0.3);

  downFiltered  = (downFiltered * 0.7) + (downRaw * 0.3);

  rightFiltered = (rightFiltered * 0.7) + (rightRaw * 0.3);

  topFiltered   = (topFiltered * 0.7) + (topRaw * 0.3);

  int left  = leftFiltered;

  int down  = downFiltered;

  int right = rightFiltered;

  int top   = topFiltered;

  // ===================================================
  // SERIAL
  // ===================================================
  Serial.print("LEFT:");
  Serial.print(left);

  Serial.print(" DOWN:");
  Serial.print(down);

  Serial.print(" RIGHT:");
  Serial.print(right);

  Serial.print(" TOP:");
  Serial.println(top);

  // ===================================================
  // DIFFERENCE
  // ===================================================
  int diffLeft  = prevLeft - left;

  int diffDown  = prevDown - down;

  int diffRight = prevRight - right;

  int diffTop   = prevTop - top;

  // ===================================================
  // CLOSER
  // ===================================================
  bool leftCloser  = diffLeft  > THRESHOLD;

  bool downCloser  = diffDown  > THRESHOLD;

  bool rightCloser = diffRight > THRESHOLD;

  bool topCloser   = diffTop   > THRESHOLD;

  // ===================================================
  // RELEASE LOCK
  // ===================================================
  if (locked && millis() - triggerTime >= HOLD_TIME) {

    locked = false;
  }

  // ===================================================
  // GESTURE DETECTION
  // ===================================================
  if (!locked) {

    int scoreLeft  = diffLeft;

    int scoreDown  = diffDown;

    int scoreRight = diffRight + 4;

    int scoreTop   = diffTop;

    // ===============================================
    // LEFT
    // ===============================================
    if (leftCloser &&
        scoreLeft > scoreRight &&
        scoreLeft > scoreTop &&
        scoreLeft > scoreDown) {

      setDisplay("LEFT");
    }

    // ===============================================
    // DOWN
    // ===============================================
    else if (downCloser &&
             scoreDown > scoreLeft &&
             scoreDown > scoreRight &&
             scoreDown > scoreTop) {

      setDisplay("DOWN");
    }

    // ===============================================
    // RIGHT
    // ===============================================
    else if (rightCloser &&
             scoreRight > scoreLeft &&
             scoreRight > scoreDown &&
             scoreRight > scoreTop) {

      setDisplay("RIGHT");
    }

    // ===============================================
    // TOP
    // ===============================================
    else if (topCloser &&
             scoreTop > scoreLeft &&
             scoreTop > scoreDown &&
             scoreTop > scoreRight) {

      setDisplay("TOP");
    }
  }

  // ===================================================
  // DISPLAY COLORS
  // ===================================================
  if (currentText == "LEFT") {

    scrollText(currentText, 0, 0, 255);
  }

  else if (currentText == "RIGHT") {

    scrollText(currentText, 255, 255, 0);
  }

  else if (currentText == "TOP") {

    scrollText(currentText, 0, 255, 0);
  }

  else if (currentText == "DOWN") {

    scrollText(currentText, 255, 0, 0);
  }

  else {

    scrollText(currentText, 0, 255, 255);
  }

  // ===================================================
  // SAVE VALUES
  // ===================================================
  prevLeft  = left;

  prevDown  = down;

  prevRight = right;

  prevTop   = top;

  delay(120);
}