// Core Arduino functions (pinMode, digitalWrite, pulseIn, tone, noTone, delay, Serial)
#include <Arduino.h>
// Two-wire I2C communication protocol used to talk to the OLED display
#include <Wire.h>
// Core graphics drawing functions (lines, circles, text)
#include <Adafruit_GFX.h>
// Driver library specifically for SSD1306 128x64 OLED screens
#include <Adafruit_SSD1306.h>
// PWM servo control library tailored for ESP32 hardware timers
#include <ESP32Servo.h>
// Math helpers (cos, sin, radians) for radar coordinates and blip trails
#include <math.h>

// ---------------- Pin & Hardware Configuration ----------------
constexpr uint8_t SERVO_PIN  = 18;
constexpr uint8_t TRIG_PIN   = 5;
constexpr uint8_t ECHO_PIN   = 17;
constexpr uint8_t SDA_PIN    = 21;
constexpr uint8_t SCL_PIN    = 22;
constexpr uint8_t BUZZER_PIN = 27; // Buzzer signal pin (other pin to GND)

constexpr int BEEP_FREQ_HZ = 2200;

constexpr uint16_t SCREEN_WIDTH  = 128;
constexpr uint16_t SCREEN_HEIGHT = 64;
constexpr uint8_t  OLED_ADDR     = 0x3C;

// Radar geometry: centered below the top status bar
constexpr int   RADAR_CX       = 64;
constexpr int   RADAR_CY       = 61;
constexpr int   RADAR_RADIUS   = 44;
constexpr float MAX_RANGE_CM   = 150.0f;

// Blip persistence trail settings
constexpr int   MAX_BLIPS      = 12;
constexpr int   BLIP_MAX_TTL   = 8;
constexpr float SAME_ANGLE_TOL = 8.0f;

struct RadarBlip {
  bool active = false;
  int angleDeg = 0;
  float distanceCm = 0.0f;
  int x = 0;
  int y = 0;
  int ttl = 0;
};

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo radarServo;

RadarBlip blips[MAX_BLIPS];
int nextBlipSlot = 0;

// ---------------- Helper Functions ----------------
// Fires a 10 us pulse on TRIG and measures ECHO return pulse width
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

// Plays a short beep on the buzzer when an obstacle is detected
void beepObstacle() {
  tone(BUZZER_PIN, BEEP_FREQ_HZ, 45);
  delay(50);
  noTone(BUZZER_PIN);
}

// Converts radar angle (0..180 deg) and range into screen (x, y) coordinates
void polarToScreen(int angleDeg, float distanceCm, int &outX, int &outY) {
  float rad = radians((float)angleDeg);
  float clampedDist = constrain(distanceCm, 1.0f, MAX_RANGE_CM);
  float normDist = clampedDist / MAX_RANGE_CM;
  int r = (int)(normDist * RADAR_RADIUS);

  outX = RADAR_CX - (int)(cos(rad) * r);
  outY = RADAR_CY - (int)(sin(rad) * r);
}

// Ages lingering blips each scan step
void decayBlips() {
  for (int i = 0; i < MAX_BLIPS; i++) {
    if (blips[i].active) {
      blips[i].ttl--;
      if (blips[i].ttl <= 0) {
        blips[i].active = false;
      }
    }
  }
}

// Stores a new blip or refreshes a nearby blip along the sweep
void recordBlip(int angleDeg, float distanceCm) {
  int bx = 0;
  int by = 0;
  polarToScreen(angleDeg, distanceCm, bx, by);

  for (int i = 0; i < MAX_BLIPS; i++) {
    if (blips[i].active && fabs((float)(blips[i].angleDeg - angleDeg)) <= SAME_ANGLE_TOL) {
      blips[i].angleDeg = angleDeg;
      blips[i].distanceCm = distanceCm;
      blips[i].x = bx;
      blips[i].y = by;
      blips[i].ttl = BLIP_MAX_TTL;
      return;
    }
  }

  blips[nextBlipSlot].active = true;
  blips[nextBlipSlot].angleDeg = angleDeg;
  blips[nextBlipSlot].distanceCm = distanceCm;
  blips[nextBlipSlot].x = bx;
  blips[nextBlipSlot].y = by;
  blips[nextBlipSlot].ttl = BLIP_MAX_TTL;
  nextBlipSlot = (nextBlipSlot + 1) % MAX_BLIPS;
}

// Draws persistent blips fading from ring+dot -> dot -> pixel
void drawPersistentBlips() {
  for (int i = 0; i < MAX_BLIPS; i++) {
    if (!blips[i].active) {
      continue;
    }

    if (blips[i].ttl >= BLIP_MAX_TTL - 1) {
      display.fillCircle(blips[i].x, blips[i].y, 3, SSD1306_WHITE);
      display.drawCircle(blips[i].x, blips[i].y, 5, SSD1306_WHITE);
    } else if (blips[i].ttl >= BLIP_MAX_TTL / 2) {
      display.fillCircle(blips[i].x, blips[i].y, 2, SSD1306_WHITE);
    } else {
      display.drawPixel(blips[i].x, blips[i].y, SSD1306_WHITE);
    }
  }
}

// Draws minimal top-left degree count, top-right status, and radar sweep
void drawRadarScreen(int angleDeg, bool obstacleDetected) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Top-left: degree count only
  display.setCursor(0, 0);
  display.print(angleDeg);
  display.print((char)247);

  // Top-right: CLEAR or OBSTACLE status
  const char *statusText = obstacleDetected ? "OBSTACLE" : "CLEAR";
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(statusText, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(SCREEN_WIDTH - (int)w, 0);
  display.print(statusText);

  // Radar rings and center point
  display.drawCircle(RADAR_CX, RADAR_CY, RADAR_RADIUS, SSD1306_WHITE);
  display.drawCircle(RADAR_CX, RADAR_CY, (RADAR_RADIUS * 2) / 3, SSD1306_WHITE);
  display.drawCircle(RADAR_CX, RADAR_CY, RADAR_RADIUS / 3, SSD1306_WHITE);
  display.fillCircle(RADAR_CX, RADAR_CY, 2, SSD1306_WHITE);

  // Lingering blips + active rotating sweep line
  drawPersistentBlips();

  int sweepX = 0;
  int sweepY = 0;
  polarToScreen(angleDeg, MAX_RANGE_CM, sweepX, sweepY);
  display.drawLine(RADAR_CX, RADAR_CY, sweepX, sweepY, SSD1306_WHITE);

  display.display();
}

// ---------------- Startup Setup ----------------
void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("SSD1306 init failed");
  }

  radarServo.setPeriodHertz(50);
  radarServo.attach(SERVO_PIN, 500, 2400);
}

// Runs one sweep angle step, checks for obstacle, beeps if present, and updates OLED
void scanStep(int angle) {
  radarServo.write(angle);
  delay(80);

  float dist = readDistanceCm();
  bool obstacleDetected = (dist > 1.0f && dist <= MAX_RANGE_CM);

  decayBlips();
  if (obstacleDetected) {
    recordBlip(angle, dist);
  }

  Serial.printf("Angle: %d deg | Dist: %.1f cm | Status: %s\n",
                angle, dist, obstacleDetected ? "OBSTACLE" : "CLEAR");

  drawRadarScreen(angle, obstacleDetected);

  if (obstacleDetected) {
    beepObstacle();
  }
}

// ---------------- Main Loop ----------------
void loop() {
  for (int angle = 15; angle <= 165; angle += 5) {
    scanStep(angle);
  }

  for (int angle = 165; angle >= 15; angle -= 5) {
    scanStep(angle);
  }
}