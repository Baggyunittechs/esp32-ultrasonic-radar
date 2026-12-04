#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

constexpr uint8_t SERVO_PIN = 18;
constexpr uint8_t TRIG_PIN = 5;
constexpr uint8_t ECHO_PIN = 17;
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;

constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_ADDR = 0x3C;


// Create the OLED display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo radarServo;

// Sends a 10-microsecond trigger pulse and converts echo travel time into cm
float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durationUs = pulseIn(ECHO_PIN, HIGH, 30000);
  if (durationUs <= 0) {
    return -1.0f;
  }
  return (durationUs * 0.0343f) / 2.0f;
}

void showScan(int angle, float distanceCm) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("RADAR SWEEP");

  display.setCursor(0, 18);
  display.print("Angle: ");
  display.print(angle);
  display.println(" deg");

  display.setCursor(0, 34);
  display.print("Dist : ");
  if (distanceCm < 0) {
    display.println("Out of range");
  } else {
    display.print(distanceCm, 1);
    display.println(" cm");
  }

  int barWidth = (distanceCm < 0) ? 0 : map(constrain((int)distanceCm, 2, 200), 2, 200, SCREEN_WIDTH, 10);
  display.drawRect(0, 52, SCREEN_WIDTH, 10, SSD1306_WHITE);
  if (barWidth > 0) {
    display.fillRect(0, 52, barWidth, 10, SSD1306_WHITE);
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
  }

  radarServo.setPeriodHertz(50);
  radarServo.attach(SERVO_PIN, 500, 2400);
}

void loop() {
  for (int angle = 15; angle <= 165; angle += 5) {
    radarServo.write(angle);
    delay(120);
    float dist = readDistanceCm();
    Serial.printf("Angle: %d deg | Distance: %.1f cm\n", angle, dist);
    showScan(angle, dist);
  }

  for (int angle = 165; angle >= 15; angle -= 5) {
    radarServo.write(angle);
    delay(120);
    float dist = readDistanceCm();
    Serial.printf("Angle: %d deg | Distance: %.1f cm\n", angle, dist);
    showScan(angle, dist);
  }
}