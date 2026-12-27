/**
 * @file CargoV3_ESP32S3_MAC.ino
 * @brief Complete 4WD Skid-Steer Firmware for Xe Tu Hanh Cargo V3 (30x22cm)
 *
 * Features:
 *  - WiFi STA + Persistent WebSocket Client connecting to FastAPI (/ws/esp)
 *  - Registers hardware MAC address (WiFi.macAddress()) and accepts commands strictly matching MAC
 *  - Dual L298N 20 kHz PWM + Rear Quadrature Encoder PID (IRAM_ATTR, non-blocking 50 Hz loop)
 *  - 500 ms Watchdog auto-stop + Active Obstacle Auto-Brake (3x VL53L0X via PCF8574 + HC-SR04)
 *  - Full Telemetry at 10 Hz: INA219 (3S Battery), MPU6500, BMM150, GPS NEO-M8N, Encoders
 *  - 2x 8-LED NeoPixel Strips (via 74AHCT125) + Active Buzzer (S8050)
 *  - 3.2" SPI ILI9341 Landscape HUD displaying Hardware MAC, WiFi/WS, Battery, Obstacles, E-Stop
 *
 * Board Setting in Arduino IDE:
 *  - Board: ESP32S3 Dev Module
 *  - Flash Size: 16MB (128Mb), Flash Mode: QIO 80MHz
 *  - PSRAM: OPI PSRAM
 */

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <SPI.h>
#include <WebSocketsClient.h>    // Links2004 / WebSockets
#include <ArduinoJson.h>         // Benoît Blanchon ArduinoJson v7
#include <Adafruit_INA219.h>
#include <Adafruit_VL53L0X.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <TinyGPSPlus.h>

#include "config_pins.h"

using namespace CargoV3Pins;

// =============================================================================
// USER CONFIGURATION (Edit before flashing!)
// =============================================================================
static const char* WIFI_SSID     = "YOUR_WIFI_SSID";
static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// FastAPI Backend host — mặc định trỏ thẳng về server Render public (WSS 443).
// Nếu chạy LAN cục bộ: đổi SERVER_HOST = "192.168.1.xxx", SERVER_PORT = 8000, SERVER_USE_SSL = false.
static const char* SERVER_HOST   = "xetuhanh-cargo-v3-webcontrol.onrender.com";
static const uint16_t SERVER_PORT = 443;
static const bool  SERVER_USE_SSL = true;           // true = wss:// (Render HTTPS), false = ws:// (LAN)
static const char* SERVER_WS_PATH = "/ws/esp";
static const char* ROBOT_NAME     = "CargoV3-01";
static const char* FW_VERSION     = "3.1.0";

// Feature flags (set to 0 during incremental bench bring-up if a module isn't plugged yet)
#define ENABLE_TFT_HUD   1
#define ENABLE_VL53_ARR  1
#define ENABLE_INA219    1
#define ENABLE_MPU6500   1
#define ENABLE_BMM150    1
#define ENABLE_GPS       1

// =============================================================================
// GLOBAL OBJECTS & STATE
// =============================================================================
WebSocketsClient webSocket;
HardwareSerial   gpsSerial(1);
TinyGPSPlus      gps;

Adafruit_INA219  ina219(ADDR_INA219);
Adafruit_VL53L0X vlLeft, vlMid, vlRight;
Adafruit_NeoPixel neoFront(NEO_LEDS_PER_STRIP, PIN_NEO_FRONT_DIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel neoRear (NEO_LEDS_PER_STRIP, PIN_NEO_REAR_DIN,  NEO_GRB + NEO_KHZ800);
Adafruit_ILI9341  tft(&SPI, PIN_TFT_DC, PIN_TFT_CS, -1);

String g_macAddr = "";
bool   g_wsConnected = false;

// Sensor presence flags (graceful bring-up if a sensor is absent)
bool g_hasPcf = false, g_hasIna = false, g_hasMpu = false, g_hasBmm = false;
bool g_hasVlL = false, g_hasVlM = false, g_hasVlR = false;
uint8_t g_pcfState = 0x00;

// Command & Safety state
float    g_cmdVx = 0.0f;
float    g_cmdWz = 0.0f;
int      g_speedLimitPct = 70;
bool     g_estop = false;
bool     g_obstacleGuard = true;
int      g_stopDistMm = 250;
bool     g_obstacleBlocked = false;
bool     g_watchdogTripped = false;
uint32_t g_lastCmdMs = 0;

// LED & Buzzer state
String   g_ledMode = "headlight";
uint8_t  g_ledR = 0, g_ledG = 210, g_ledB = 255, g_ledBright = 96;
uint32_t g_buzzerOffMs = 0;
int      g_buzzerBeepsLeft = 0;
uint32_t g_buzzerDurMs = 150;
bool     g_buzzerOn = false;

// Encoder counters (updated inside IRAM_ATTR ISRs)
volatile int32_t g_encCountL = 0;
volatile int32_t g_encCountR = 0;
int32_t g_prevEncL = 0, g_prevEncR = 0;
float   g_rpmL = 0.0f, g_rpmR = 0.0f;
int     g_pwmL = 0, g_pwmR = 0;

// Simple PI velocity controller for rear closed-loop tracking
float g_pidKp = 6.2f, g_pidKi = 1.8f;
float g_intL = 0.0f, g_intR = 0.0f;

// Telemetry values
float g_battV = 12.0f, g_battA = 0.0f, g_battW = 0.0f;
int   g_battPct = 80;
bool  g_lowBatt = false;
int   g_tofL = 1200, g_tofM = 1200, g_tofR = 1200, g_usFront = 1200;
float g_pitch = 0.0f, g_roll = 0.0f, g_yaw = 0.0f, g_heading = 0.0f;

// Non-blocking HC-SR04 capture state
volatile uint32_t g_echoStartUs = 0;
volatile uint32_t g_echoWidthUs = 0;
volatile bool     g_echoReady   = false;

// =============================================================================
// INTERRUPT SERVICE ROUTINES (IRAM_ATTR)
// =============================================================================
void IRAM_ATTR isrEncL() {
  if (digitalRead(PIN_ENC_L_B)) g_encCountL--;
  else                          g_encCountL++;
}

void IRAM_ATTR isrEncR() {
  if (digitalRead(PIN_ENC_R_B)) g_encCountR++;
  else                          g_encCountR--;
}

void IRAM_ATTR isrEcho() {
  if (digitalRead(PIN_US_ECHO) == HIGH) {
    g_echoStartUs = micros();
  } else {
    uint32_t dt = micros() - g_echoStartUs;
    if (dt < 25000) {
      g_echoWidthUs = dt;
      g_echoReady = true;
    }
  }
}

// =============================================================================
// PCF8574 (I2C1 @ 0x20) LOW-LEVEL HELPER
// =============================================================================
bool pcfWrite(uint8_t value) {
  g_pcfState = value;
  Wire1.beginTransmission(ADDR_PCF8574);
  Wire1.write(g_pcfState);
  return (Wire1.endTransmission() == 0);
}

void pcfSetPin(uint8_t bit, bool high) {
  if (!g_hasPcf) return;
  uint8_t next = high ? (g_pcfState | (1 << bit)) : (g_pcfState & ~(1 << bit));
  pcfWrite(next);
}

// =============================================================================
// DUAL L298N MOTOR DRIVER (ESP32 Arduino Core 2.x & 3.x Compatible)
// =============================================================================
void setupMotors() {
  pinMode(PIN_MOTOR_L_IN1, OUTPUT);
  pinMode(PIN_MOTOR_L_IN2, OUTPUT);
  pinMode(PIN_MOTOR_R_IN1, OUTPUT);
  pinMode(PIN_MOTOR_R_IN2, OUTPUT);
  digitalWrite(PIN_MOTOR_L_IN1, LOW);
  digitalWrite(PIN_MOTOR_L_IN2, LOW);
  digitalWrite(PIN_MOTOR_R_IN1, LOW);
  digitalWrite(PIN_MOTOR_R_IN2, LOW);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_MOTOR_L_PWM, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BIT);
  ledcAttach(PIN_MOTOR_R_PWM, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BIT);
  ledcWrite(PIN_MOTOR_L_PWM, 0);
  ledcWrite(PIN_MOTOR_R_PWM, 0);
#else
  ledcSetup(0, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BIT);
  ledcSetup(1, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BIT);
  ledcAttachPin(PIN_MOTOR_L_PWM, 0);
  ledcAttachPin(PIN_MOTOR_R_PWM, 1);
  ledcWrite(0, 0);
  ledcWrite(1, 0);
#endif
}

void writeMotorChannel(bool isLeft, int pwmSigned) {
  pwmSigned = constrain(pwmSigned, -MOTOR_PWM_MAX, MOTOR_PWM_MAX);
  int in1 = isLeft ? PIN_MOTOR_L_IN1 : PIN_MOTOR_R_IN1;
  int in2 = isLeft ? PIN_MOTOR_L_IN2 : PIN_MOTOR_R_IN2;
  int pinPwm = isLeft ? PIN_MOTOR_L_PWM : PIN_MOTOR_R_PWM;
  int ch = isLeft ? 0 : 1;

  if (pwmSigned > 25) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (pwmSigned < -25) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    pwmSigned = 0;
  }

  uint32_t duty = (uint32_t)abs(pwmSigned);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pinPwm, duty);
#else
  ledcWrite(ch, duty);
#endif
}

void stopMotorsImmediate() {
  g_pwmL = 0;
  g_pwmR = 0;
  g_intL = 0.0f;
  g_intR = 0.0f;
  writeMotorChannel(true, 0);
  writeMotorChannel(false, 0);
}

// =============================================================================
// BUZZER NON-BLOCKING SCHEDULER (GPIO 48 -> 1kR -> S8050)
// =============================================================================
void triggerBuzzer(uint32_t durMs, int beeps) {
  g_buzzerDurMs = constrain(durMs, 30UL, 1500UL);
  g_buzzerBeepsLeft = constrain(beeps, 1, 5);
  digitalWrite(PIN_BUZZER, HIGH);
  g_buzzerOn = true;
  g_buzzerOffMs = millis() + g_buzzerDurMs;
}

void updateBuzzer() {
  if (!g_buzzerOn && g_buzzerBeepsLeft <= 0) return;
  uint32_t now = millis();
  if (now >= g_buzzerOffMs) {
    if (g_buzzerOn) {
      digitalWrite(PIN_BUZZER, LOW);
      g_buzzerOn = false;
      g_buzzerBeepsLeft--;
      if (g_buzzerBeepsLeft > 0) {
        g_buzzerOffMs = now + 90;
      }
    } else if (g_buzzerBeepsLeft > 0) {
      digitalWrite(PIN_BUZZER, HIGH);
      g_buzzerOn = true;
      g_buzzerOffMs = now + g_buzzerDurMs;
    }
  }
}

// =============================================================================
// SENSORS: I2C0 (MPU6500, INA219, BMM150) & I2C1 (PCF8574 + 3x VL53L0X)
// =============================================================================
bool i2cProbe(TwoWire& bus, uint8_t addr) {
  bus.beginTransmission(addr);
  return (bus.endTransmission() == 0);
}

void initMPU6500() {
#if ENABLE_MPU6500
  if (!i2cProbe(Wire, ADDR_MPU6500)) {
    Serial.println("[WARN] MPU6500 (0x68) not found on I2C0");
    return;
  }
  Wire.beginTransmission(ADDR_MPU6500);
  Wire.write(0x6B);  // PWR_MGMT_1 -> wake up
  Wire.write(0x00);
  Wire.endTransmission();
  g_hasMpu = true;
  Serial.println("[OK] MPU6500 initialized @ 0x68");
#endif
}

void readMPU6500(float dtSec) {
  if (!g_hasMpu) return;
  Wire.beginTransmission(ADDR_MPU6500);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return;
  if (Wire.requestFrom((int)ADDR_MPU6500, 14) != 14) return;

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();  // temp
  int16_t gx = (Wire.read() << 8) | Wire.read();
  int16_t gy = (Wire.read() << 8) | Wire.read();
  int16_t gz = (Wire.read() << 8) | Wire.read();
  (void)gx; (void)gy;

  float fax = ax / 16384.0f, fay = ay / 16384.0f, faz = az / 16384.0f;
  g_pitch = atan2f(-fax, sqrtf(fay * fay + faz * faz)) * 57.2958f;
  g_roll  = atan2f(fay, faz) * 57.2958f;
  float gzDegS = gz / 131.0f;
  if (fabsf(gzDegS) > 0.6f) {
    g_yaw = fmodf(g_yaw + gzDegS * dtSec + 360.0f, 360.0f);
  }
}

void initBMM150() {
#if ENABLE_BMM150
  if (!i2cProbe(Wire, ADDR_BMM150)) {
    Serial.println("[WARN] BMM150 (0x13) not found on I2C0");
    return;
  }
  // Power Control bit ON (0x4B = 0x01) + Normal Operation Mode (0x4C = 0x00)
  Wire.beginTransmission(ADDR_BMM150);
  Wire.write(0x4B); Wire.write(0x01);
  Wire.endTransmission();
  delay(5);
  Wire.beginTransmission(ADDR_BMM150);
  Wire.write(0x4C); Wire.write(0x00);
  Wire.endTransmission();
  g_hasBmm = true;
  Serial.println("[OK] BMM150 initialized @ 0x13");
#endif
}

void readBMM150() {
  if (!g_hasBmm) {
    g_heading = g_yaw;
    return;
  }
  Wire.beginTransmission(ADDR_BMM150);
  Wire.write(0x42);  // DATAX_LSB
  if (Wire.endTransmission(false) != 0) return;
  if (Wire.requestFrom((int)ADDR_BMM150, 6) != 6) return;

  uint8_t xL = Wire.read(), xM = Wire.read();
  uint8_t yL = Wire.read(), yM = Wire.read();
  Wire.read(); Wire.read();
  int16_t mx = ((int16_t)((xM << 8) | (xL & 0xF8))) >> 3;
  int16_t my = ((int16_t)((yM << 8) | (yL & 0xF8))) >> 3;
  float h = atan2f((float)my, (float)mx) * 57.2958f;
  if (h < 0.0f) h += 360.0f;
  g_heading = h;
}

void initFrontToFArray() {
#if ENABLE_VL53_ARR
  g_hasPcf = i2cProbe(Wire1, ADDR_PCF8574);
  if (!g_hasPcf) {
    Serial.println("[WARN] PCF8574 (0x20) not found on I2C1 — skipping XSHUT boot sequence");
    return;
  }
  // Step 1: Pull P0/P1/P2 LOW (shutdown all 3 VL53L0X), keep TFT_BL ON (P4=1), TFT_RST LOW
  pcfWrite(1 << PCF_P4_TFT_BL_EN);
  delay(20);
  pcfSetPin(PCF_P3_TFT_RST, true);  // Release TFT reset
  delay(20);

  // Step 2: Sequentially wake and assign unique I2C1 addresses 0x30 / 0x31 / 0x32
  pcfSetPin(PCF_P0_VL53_XSHUT_L, true);
  delay(15);
  g_hasVlL = vlLeft.begin(ADDR_VL53_LEFT, false, &Wire1);
  if (g_hasVlL) vlLeft.startRangeContinuous(50);

  pcfSetPin(PCF_P1_VL53_XSHUT_M, true);
  delay(15);
  g_hasVlM = vlMid.begin(ADDR_VL53_MID, false, &Wire1);
  if (g_hasVlM) vlMid.startRangeContinuous(50);

  pcfSetPin(PCF_P2_VL53_XSHUT_R, true);
  delay(15);
  g_hasVlR = vlRight.begin(ADDR_VL53_RIGHT, false, &Wire1);
  if (g_hasVlR) vlRight.startRangeContinuous(50);

  Serial.printf("[I2C1] PCF8574=OK | VL53 L:%d M:%d R:%d\n", g_hasVlL, g_hasVlM, g_hasVlR);
#endif
}

void triggerUltrasonic() {
  digitalWrite(PIN_US_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_US_TRIG, LOW);
}

// =============================================================================
// NEOPIXEL STRIPS (2x8 LEDs via 74AHCT125, Brightness Capped <= 128)
// =============================================================================
void updateNeoPixels() {
  static uint16_t step = 0;
  step++;
  uint8_t br = min(g_ledBright, NEO_MAX_BRIGHTNESS);
  neoFront.setBrightness(br);
  neoRear.setBrightness(br);

  if (g_estop) {
    bool flash = ((step / 4) % 2 == 0);
    uint32_t col = flash ? neoFront.Color(255, 0, 0) : 0;
    neoFront.fill(col);
    neoRear.fill(col);
  } else if (g_ledMode == "off") {
    neoFront.clear();
    neoRear.clear();
  } else if (g_ledMode == "headlight") {
    neoFront.fill(neoFront.Color(220, 235, 255));
    uint32_t rearCol = (g_cmdVx < -0.05f) ? neoRear.Color(255, 255, 255) : neoRear.Color(200, 0, 0);
    neoRear.fill(rearCol);
  } else if (g_ledMode == "police") {
    bool flip = ((step / 3) % 2 == 0);
    for (int i = 0; i < NEO_LEDS_PER_STRIP; ++i) {
      bool leftHalf = (i < 4);
      uint32_t c = (leftHalf ^ flip) ? neoFront.Color(255, 0, 0) : neoFront.Color(0, 80, 255);
      neoFront.setPixelColor(i, c);
      neoRear.setPixelColor(i, c);
    }
  } else if (g_ledMode == "hazard") {
    bool on = ((step / 6) % 2 == 0);
    uint32_t amb = on ? neoFront.Color(255, 130, 0) : 0;
    neoFront.fill(amb);
    neoRear.fill(amb);
  } else if (g_ledMode == "rainbow") {
    for (int i = 0; i < NEO_LEDS_PER_STRIP; ++i) {
      uint16_t hue = (step * 700 + i * 65536 / NEO_LEDS_PER_STRIP) & 0xFFFF;
      uint32_t c = neoFront.gamma32(neoFront.ColorHSV(hue));
      neoFront.setPixelColor(i, c);
      neoRear.setPixelColor(i, c);
    }
  } else {
    uint32_t c = neoFront.Color(g_ledR, g_ledG, g_ledB);
    neoFront.fill(c);
    neoRear.fill(c);
  }
  neoFront.show();
  neoRear.show();
}

// =============================================================================
// TFT 3.2" ILI9341 LANDSCAPE HUD (320x240, Rotation 1)
// =============================================================================
void initTftHud() {
#if ENABLE_TFT_HUD
  SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.begin(40000000);
  tft.setRotation(1);
  tft.fillScreen(ILI9341_BLACK);
  tft.fillRect(0, 0, 320, 32, ILI9341_NAVY);
  tft.setTextColor(ILI9341_CYAN);
  tft.setTextSize(2);
  tft.setCursor(10, 8);
  tft.print("CARGO V3 · 30x22cm");
#endif
}

void updateTftHud() {
#if ENABLE_TFT_HUD
  tft.fillRect(0, 34, 320, 206, ILI9341_BLACK);
  tft.setTextSize(2);

  tft.setTextColor(ILI9341_YELLOW);
  tft.setCursor(10, 44);
  tft.print("MAC: ");
  tft.print(g_macAddr);

  tft.setTextColor(g_wsConnected ? ILI9341_GREEN : ILI9341_RED);
  tft.setCursor(10, 72);
  tft.print(g_wsConnected ? "WS: CONNECTED" : "WS: OFFLINE");
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(190, 72);
  tft.printf("%ddBm", WiFi.RSSI());

  tft.setTextColor(g_lowBatt ? ILI9341_RED : ILI9341_GREEN);
  tft.setCursor(10, 102);
  tft.printf("BAT: %.2fV  %.2fA", g_battV, g_battA);

  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(10, 132);
  tft.printf("TOF: %d | %d | %d", g_tofL, g_tofM, g_tofR);

  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(10, 162);
  tft.printf("US:%dmm  HDG:%.0f", g_usFront, g_heading);

  uint16_t stCol = (g_estop || g_obstacleBlocked) ? ILI9341_RED : ILI9341_GREEN;
  tft.fillRect(10, 194, 300, 34, stCol);
  tft.setTextColor(ILI9341_BLACK);
  tft.setCursor(20, 203);
  if (g_estop)                tft.print("STATUS: E-STOP ACTIVE");
  else if (g_obstacleBlocked) tft.print("STATUS: OBSTACLE BRAKE");
  else if (g_watchdogTripped) tft.print("STATUS: WATCHDOG STOP");
  else                        tft.print("STATUS: READY (MAC OK)");
#endif
}

// =============================================================================
// WEBSOCKET PROTOCOL (MAC-Keyed Routing with FastAPI)
// =============================================================================
void sendRegisterPacket() {
  JsonDocument doc;
  doc["type"] = "register";
  doc["mac"]  = g_macAddr;
  doc["name"] = ROBOT_NAME;
  doc["ip"]   = WiFi.localIP().toString();
  doc["fw"]   = FW_VERSION;
  doc["rssi"] = WiFi.RSSI();
  String out;
  serializeJson(doc, out);
  webSocket.sendTXT(out);
}

void sendTelemetryPacket() {
  if (!g_wsConnected) return;
  JsonDocument doc;
  doc["type"]             = "telemetry";
  doc["mac"]              = g_macAddr;
  doc["ts_ms"]            = millis();
  doc["battery_v"]        = roundf(g_battV * 100.0f) / 100.0f;
  doc["battery_a"]        = roundf(g_battA * 100.0f) / 100.0f;
  doc["battery_w"]        = roundf(g_battW * 10.0f) / 10.0f;
  doc["battery_pct"]      = g_battPct;
  doc["low_battery"]      = g_lowBatt;
  doc["tof_left_mm"]      = g_tofL;
  doc["tof_mid_mm"]       = g_tofM;
  doc["tof_right_mm"]     = g_tofR;
  doc["us_front_mm"]      = g_usFront;
  doc["obstacle_blocked"] = g_obstacleBlocked;
  doc["obstacle_guard"]   = g_obstacleGuard;
  doc["pitch_deg"]        = roundf(g_pitch * 10.0f) / 10.0f;
  doc["roll_deg"]         = roundf(g_roll * 10.0f) / 10.0f;
  doc["yaw_deg"]          = roundf(g_yaw * 10.0f) / 10.0f;
  doc["heading_deg"]      = roundf(g_heading * 10.0f) / 10.0f;
  doc["gps_fix"]          = gps.location.isValid();
  doc["gps_sats"]         = gps.satellites.isValid() ? (int)gps.satellites.value() : 0;
  doc["gps_lat"]          = gps.location.isValid() ? gps.location.lat() : 0.0;
  doc["gps_lon"]          = gps.location.isValid() ? gps.location.lng() : 0.0;
  doc["gps_speed_kmh"]    = gps.speed.isValid() ? gps.speed.kmph() : 0.0;
  doc["rpm_left"]         = roundf(g_rpmL * 10.0f) / 10.0f;
  doc["rpm_right"]        = roundf(g_rpmR * 10.0f) / 10.0f;
  doc["pwm_left"]         = g_pwmL;
  doc["pwm_right"]        = g_pwmR;
  doc["estop"]            = g_estop;
  doc["watchdog_tripped"] = g_watchdogTripped;
  doc["led_mode"]         = g_ledMode;
  doc["rssi"]             = WiFi.RSSI();

  String out;
  serializeJson(doc, out);
  webSocket.sendTXT(out);
}

void handleIncomingCommand(const uint8_t* payload, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, len) != DeserializationError::Ok) return;

  // Strictly enforce target MAC match when field is present
  if (doc["mac"].is<const char*>()) {
    String targetMac = doc["mac"].as<String>();
    targetMac.toUpperCase();
    if (targetMac.length() > 0 && targetMac != g_macAddr) return;
  }

  String type = doc["type"] | "";
  if (type == "drive") {
    g_cmdVx = constrain((float)(doc["vx"] | 0.0f), -1.0f, 1.0f);
    g_cmdWz = constrain((float)(doc["wz"] | 0.0f), -1.0f, 1.0f);
    g_speedLimitPct = constrain((int)(doc["speed_limit"] | g_speedLimitPct), 20, 100);
    if (doc["obstacle_guard"].is<bool>()) {
      g_obstacleGuard = doc["obstacle_guard"].as<bool>();
    }
    g_lastCmdMs = millis();
    g_watchdogTripped = false;
  } else if (type == "estop") {
    g_estop = doc["active"] | true;
    if (g_estop) {
      g_cmdVx = 0.0f;
      g_cmdWz = 0.0f;
      stopMotorsImmediate();
      triggerBuzzer(250, 2);
    } else {
      triggerBuzzer(80, 1);
    }
  } else if (type == "led") {
    g_ledMode   = String((const char*)(doc["mode"] | "headlight"));
    g_ledR      = doc["r"] | g_ledR;
    g_ledG      = doc["g"] | g_ledG;
    g_ledB      = doc["b"] | g_ledB;
    g_ledBright = min((uint8_t)(doc["brightness"] | g_ledBright), NEO_MAX_BRIGHTNESS);
  } else if (type == "buzzer") {
    triggerBuzzer(doc["duration_ms"] | 180, doc["beeps"] | 1);
  } else if (type == "safety") {
    g_obstacleGuard = doc["obstacle_guard"] | true;
    g_stopDistMm    = constrain((int)(doc["stop_dist_mm"] | 250), 100, 800);
  } else if (type == "ping") {
    webSocket.sendTXT("{\"type\":\"pong\"}");
  }
}

void onWebSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      g_wsConnected = true;
      Serial.printf("[WS] Connected -> registering MAC %s\n", g_macAddr.c_str());
      sendRegisterPacket();
      triggerBuzzer(100, 2);
      break;
    case WStype_DISCONNECTED:
      g_wsConnected = false;
      stopMotorsImmediate();
      Serial.println("[WS] Disconnected — motors halted");
      break;
    case WStype_TEXT:
      handleIncomingCommand(payload, length);
      break;
    default:
      break;
  }
}

// =============================================================================
// 50 Hz CLOSED-LOOP MOTOR & SAFETY CONTROL STEP
// =============================================================================
void stepMotorControl(float dtSec) {
  // Compute real rear-wheel RPM from quadrature encoders
  noInterrupts();
  int32_t curL = g_encCountL;
  int32_t curR = g_encCountR;
  interrupts();

  int32_t dL = curL - g_prevEncL;
  int32_t dR = curR - g_prevEncR;
  g_prevEncL = curL;
  g_prevEncR = curR;

  g_rpmL = (dL / ENC_COUNTS_PER_REV) * (60.0f / dtSec);
  g_rpmR = (dR / ENC_COUNTS_PER_REV) * (60.0f / dtSec);

  uint32_t now = millis();
  bool activeCmd = (fabsf(g_cmdVx) > 0.01f || fabsf(g_cmdWz) > 0.01f);
  if (activeCmd && (now - g_lastCmdMs > WATCHDOG_TIMEOUT_MS)) {
    g_watchdogTripped = true;
    g_cmdVx = 0.0f;
    g_cmdWz = 0.0f;
  }

  if (g_estop || g_watchdogTripped || !g_wsConnected || (g_hasIna && g_battV < BATT_CUTOFF_V)) {
    stopMotorsImmediate();
    return;
  }

  // Active obstacle guard: block forward velocity when front < stopDistMm (allow reverse/turn!)
  int minFront = min(min(g_tofL, g_tofM), min(g_tofR, g_usFront));
  float effVx = g_cmdVx;
  g_obstacleBlocked = false;
  if (g_obstacleGuard && effVx > 0.0f && minFront < g_stopDistMm) {
    effVx = 0.0f;
    g_obstacleBlocked = true;
  }

  float scale = g_speedLimitPct / 100.0f;
  float tgtL = constrain((effVx - g_cmdWz) * scale, -1.0f, 1.0f);
  float tgtR = constrain((effVx + g_cmdWz) * scale, -1.0f, 1.0f);

  // Feedforward + PI velocity trim (keeps open-loop responsive even if encoder not yet calibrated)
  float ffL = tgtL * MOTOR_PWM_MAX;
  float ffR = tgtR * MOTOR_PWM_MAX;
  float errL = (tgtL * MAX_WHEEL_RPM) - g_rpmL;
  float errR = (tgtR * MAX_WHEEL_RPM) - g_rpmR;

  if (fabsf(tgtL) < 0.02f) g_intL = 0.0f;
  else g_intL = constrain(g_intL + errL * dtSec, -40.0f, 40.0f);

  if (fabsf(tgtR) < 0.02f) g_intR = 0.0f;
  else g_intR = constrain(g_intR + errR * dtSec, -40.0f, 40.0f);

  // Use clean feedforward + light PI correction (clamped to +/-180 PWM)
  int trimL = constrain((int)(g_pidKp * errL + g_pidKi * g_intL), -180, 180);
  int trimR = constrain((int)(g_pidKp * errR + g_pidKi * g_intR), -180, 180);

  g_pwmL = (fabsf(tgtL) < 0.02f) ? 0 : constrain((int)ffL + trimL, -MOTOR_PWM_MAX, MOTOR_PWM_MAX);
  g_pwmR = (fabsf(tgtR) < 0.02f) ? 0 : constrain((int)ffR + trimR, -MOTOR_PWM_MAX, MOTOR_PWM_MAX);

  writeMotorChannel(true, g_pwmL);
  writeMotorChannel(false, g_pwmR);
}

// =============================================================================
// SETUP & MAIN NON-BLOCKING LOOP
// =============================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== XE TU HANH CARGO V3 (30x22cm) · ESP32-S3 N16R8 ===");

  // 1. Outputs & Motors safe LOW immediately
  setupMotors();
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // 2. Encoders & HC-SR04 interrupts
  pinMode(PIN_ENC_L_A, INPUT_PULLUP);
  pinMode(PIN_ENC_L_B, INPUT_PULLUP);
  pinMode(PIN_ENC_R_A, INPUT_PULLUP);
  pinMode(PIN_ENC_R_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_L_A), isrEncL, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_R_A), isrEncR, RISING);

  pinMode(PIN_US_TRIG, OUTPUT);
  pinMode(PIN_US_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_US_ECHO), isrEcho, CHANGE);

  // 3. Dual I2C Buses
  Wire.begin(PIN_I2C0_SDA, PIN_I2C0_SCL, I2C0_FREQ_HZ);
  Wire1.begin(PIN_I2C1_SDA, PIN_I2C1_SCL, I2C1_FREQ_HZ);

  // 4. Peripherals
  neoFront.begin(); neoFront.setBrightness(g_ledBright); neoFront.clear(); neoFront.show();
  neoRear.begin();  neoRear.setBrightness(g_ledBright);  neoRear.clear();  neoRear.show();

  initFrontToFArray();  // Also releases TFT_RST & enables TFT_BL via PCF8574 P3/P4
  initTftHud();

#if ENABLE_INA219
  g_hasIna = ina219.begin(&Wire);
  Serial.println(g_hasIna ? "[OK] INA219 @ 0x40" : "[WARN] INA219 not found");
#endif
  initMPU6500();
  initBMM150();

#if ENABLE_GPS
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
#endif

  // 5. WiFi Station + Read Hardware MAC
  WiFi.mode(WIFI_STA);
  g_macAddr = WiFi.macAddress();
  g_macAddr.toUpperCase();
  Serial.printf("[WIFI] Hardware MAC: %s\n", g_macAddr.c_str());

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t tStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - tStart < 10000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] Connected IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WIFI] Connecting in background...");
  }

  // 6. WebSocket Client to FastAPI
  if (SERVER_USE_SSL) {
    webSocket.beginSSL(SERVER_HOST, SERVER_PORT, SERVER_WS_PATH);
  } else {
    webSocket.begin(SERVER_HOST, SERVER_PORT, SERVER_WS_PATH);
  }
  webSocket.onEvent(onWebSocketEvent);
  webSocket.setReconnectInterval(2000);
  webSocket.enableHeartbeat(15000, 3000, 2);

  updateTftHud();
  triggerBuzzer(120, 1);
}

void loop() {
  webSocket.loop();
  updateBuzzer();

#if ENABLE_GPS
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }
#endif

  uint32_t now = millis();
  static uint32_t lastPidMs = 0, lastSensMs = 0, lastTelMs = 0, lastLedMs = 0, lastTftMs = 0;

  // 50 Hz Motor PID & Safety Loop
  if (now - lastPidMs >= 20) {
    float dt = (now - lastPidMs) * 0.001f;
    lastPidMs = now;
    stepMotorControl(dt);
  }

  // 20 Hz Sensors Loop
  if (now - lastSensMs >= 50) {
    float dt = (now - lastSensMs) * 0.001f;
    lastSensMs = now;

    if (g_hasVlL && vlLeft.isRangeComplete())  g_tofL = vlLeft.readRangeResult();
    if (g_hasVlM && vlMid.isRangeComplete())   g_tofM = vlMid.readRangeResult();
    if (g_hasVlR && vlRight.isRangeComplete()) g_tofR = vlRight.readRangeResult();

    if (g_echoReady) {
      g_echoReady = false;
      g_usFront = (int)(g_echoWidthUs * 0.1715f);
    }
    triggerUltrasonic();

    readMPU6500(dt);
    readBMM150();

    if (g_hasIna) {
      g_battV = ina219.getBusVoltage_V();
      g_battA = ina219.getCurrent_mA() * 0.001f;
      g_battW = g_battV * g_battA;
      g_battPct = constrain((int)((g_battV - BATT_CUTOFF_V) / (12.6f - BATT_CUTOFF_V) * 100.0f), 0, 100);
      g_lowBatt = (g_battV > 4.0f && g_battV < BATT_WARN_V);
    }
  }

  // 25 Hz NeoPixel Animation
  if (now - lastLedMs >= 40) {
    lastLedMs = now;
    updateNeoPixels();
  }

  // 10 Hz Telemetry Push to FastAPI
  if (now - lastTelMs >= 100) {
    lastTelMs = now;
    sendTelemetryPacket();
  }

  // 4 Hz TFT 3.2" HUD Refresh
  if (now - lastTftMs >= 250) {
    lastTftMs = now;
    updateTftHud();
  }
}
