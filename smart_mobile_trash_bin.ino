#define BLYNK_PRINT Serial

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef BLYNK_TEMPLATE_ID
#define BLYNK_TEMPLATE_ID   "TMPLxxxxxxxxx"
#endif
#ifndef BLYNK_TEMPLATE_NAME
#define BLYNK_TEMPLATE_NAME "Smart Mobile Trash Bin"
#endif
#ifndef BLYNK_AUTH_TOKEN
#define BLYNK_AUTH_TOKEN    "GANTI_DENGAN_TOKEN_DEVICE"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID           "GANTI_NAMA_WIFI"
#endif
#ifndef WIFI_PASS
#define WIFI_PASS           "GANTI_PASSWORD_WIFI"
#endif

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <HX711.h>

#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif

const uint8_t PIN_ENA = 25;
const uint8_t PIN_IN1 = 26;
const uint8_t PIN_IN2 = 27;
const uint8_t PIN_IN3 = 14;
const uint8_t PIN_IN4 = 13;
const uint8_t PIN_ENB = 33;

const uint8_t PIN_TRIG = 5;
const uint8_t PIN_ECHO = 18;
const uint8_t PIN_IR = 35;
const uint8_t PIN_HX_DOUT = 32;
const uint8_t PIN_HX_SCK = 4;

const uint8_t PIN_BUZZER = 19;
const uint8_t PIN_LED_GREEN = 21;
const uint8_t PIN_LED_YELLOW = 22;
const uint8_t PIN_LED_RED = 23;

const uint32_t PWM_FREQ = 1000;
const uint8_t PWM_RESOLUTION = 8;
const uint8_t PWM_CH_LEFT = 0;
const uint8_t PWM_CH_RIGHT = 1;

const bool MOTOR_LEFT_INVERT = false;
const bool MOTOR_RIGHT_INVERT = false;
const uint8_t MOTOR_LEFT_TRIM_PCT = 100;
const uint8_t MOTOR_RIGHT_TRIM_PCT = 100;

const float DIST_BRAKE_CM = 28.0;
const float DIST_RELEASE_CM = 33.0;
const float DIST_SLOW_CM = 40.0;
const float DIST_MAX_CM = 200.0;
const uint8_t SPEED_NORMAL_PCT = 100;
const uint8_t SPEED_SLOW_PCT = 50;

const float WEIGHT_PARTIAL_G = 500.0;
const float WEIGHT_FULL_G = 1000.0;
const float WEIGHT_REARM_G = 950.0;
const float WEIGHT_CAPACITY_G = 1000.0;
const float CALIBRATION_FACTOR = -705.0;

const bool IR_ACTIVE_LOW = true;
const unsigned long IR_DEBOUNCE_MS = 500;
const unsigned long TRASH_STATUS_HOLD_MS = 3000;

const unsigned long DIST_INTERVAL_MS = 60;
const unsigned long WEIGHT_INTERVAL_MS = 120;
const unsigned long DASHBOARD_INTERVAL_MS = 2000;
const unsigned long RECONNECT_INTERVAL_MS = 10000;
const unsigned long ECHO_TIMEOUT_MS = 500;
const uint8_t DIST_HISTORY_SIZE = 3;
const unsigned long CONNECT_TIMEOUT_MS = 5000;

const unsigned long BUZZ_BLOCK_PERIOD_MS = 300;
const unsigned long BUZZ_BLOCK_ON_MS = 150;
const unsigned long BUZZ_NEAR_PERIOD_MS = 1200;
const unsigned long BUZZ_NEAR_ON_MS = 150;
const unsigned long BUZZ_FULL_PERIOD_MS = 2000;
const unsigned long BUZZ_FULL_ON_MS = 300;

const int VP_DISTANCE = V0;
const int VP_STATUS = V1;
const int VP_WEIGHT = V7;
const int VP_CAPACITY_PCT = V8;
const int VP_DEPOSIT_COUNT = V9;
const int VP_TRASH_STATUS = V10;
const int VP_CAPACITY_STATUS = V11;

const bool CALIBRATION_MODE = false;

enum MoveCommand : uint8_t {
  MOVE_STOP,
  MOVE_FORWARD,
  MOVE_BACKWARD,
  MOVE_LEFT,
  MOVE_RIGHT
};

HX711 scale;

MoveCommand g_command = MOVE_STOP;

float g_distanceCm = DIST_MAX_CM;
float g_effectiveDistanceCm = DIST_MAX_CM;
float g_distHistory[DIST_HISTORY_SIZE];
uint8_t g_distHistoryCount = 0;
uint8_t g_distHistoryIndex = 0;
unsigned long g_lastEchoMs = 0;
unsigned long g_lastDistMs = 0;
bool g_obstacleBlocked = false;
bool g_obstacleNear = false;

bool g_irRaw = false;
bool g_irStable = false;
unsigned long g_irChangeMs = 0;
unsigned long g_lastDepositMs = 0;
uint32_t g_depositCount = 0;

float g_weightG = 0.0;
bool g_weightPrimed = false;
unsigned long g_lastWeightMs = 0;
bool g_fullNotified = false;

unsigned long g_lastDashboardMs = 0;
unsigned long g_lastConnectMs = 0;

String g_overallStatus = "Normal";

void pwmInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_ENB, PWM_FREQ, PWM_RESOLUTION);
  ledcAttach(PIN_ENA, PWM_FREQ, PWM_RESOLUTION);
#else
  ledcSetup(PWM_CH_LEFT, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(PIN_ENB, PWM_CH_LEFT);
  ledcSetup(PWM_CH_RIGHT, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(PIN_ENA, PWM_CH_RIGHT);
#endif
}

void pwmSetLeft(uint8_t percent) {
  uint32_t duty = (uint32_t)percent * 255 / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_ENB, duty);
#else
  ledcWrite(PWM_CH_LEFT, duty);
#endif
}

void pwmSetRight(uint8_t percent) {
  uint32_t duty = (uint32_t)percent * 255 / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_ENA, duty);
#else
  ledcWrite(PWM_CH_RIGHT, duty);
#endif
}

void setWheel(uint8_t pinInA, uint8_t pinInB, bool isLeft, int8_t dir, uint8_t percent) {
  bool invert = isLeft ? MOTOR_LEFT_INVERT : MOTOR_RIGHT_INVERT;
  if (invert) dir = -dir;
  uint8_t trim = isLeft ? MOTOR_LEFT_TRIM_PCT : MOTOR_RIGHT_TRIM_PCT;
  uint16_t outPct = (uint16_t)percent * trim / 100;
  if (outPct > 100) outPct = 100;
  digitalWrite(pinInA, dir > 0 ? HIGH : LOW);
  digitalWrite(pinInB, dir < 0 ? HIGH : LOW);
  if (dir == 0) {
    if (isLeft) pwmSetLeft(0); else pwmSetRight(0);
    return;
  }
  if (isLeft) pwmSetLeft((uint8_t)outPct); else pwmSetRight((uint8_t)outPct);
}

void driveWheels(int8_t leftDir, int8_t rightDir, uint8_t percent) {
  setWheel(PIN_IN3, PIN_IN4, true, leftDir, percent);
  setWheel(PIN_IN1, PIN_IN2, false, rightDir, percent);
}

void coastWheels() {
  driveWheels(0, 0, 0);
}

void brakeWheels() {
  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, HIGH);
  digitalWrite(PIN_IN3, HIGH);
  digitalWrite(PIN_IN4, HIGH);
  pwmSetLeft(100);
  pwmSetRight(100);
}

float readUltrasonicCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long duration = pulseIn(PIN_ECHO, HIGH, 12000UL);
  if (duration == 0) return -1.0;
  return (float)duration * 0.0343f / 2.0f;
}

void pushDistanceSample(float value) {
  g_distHistory[g_distHistoryIndex] = value;
  g_distHistoryIndex = (g_distHistoryIndex + 1) % DIST_HISTORY_SIZE;
  if (g_distHistoryCount < DIST_HISTORY_SIZE) g_distHistoryCount++;
}

float medianDistance() {
  if (g_distHistoryCount == 0) return -1.0;
  float a[DIST_HISTORY_SIZE];
  for (uint8_t i = 0; i < g_distHistoryCount; i++) a[i] = g_distHistory[i];
  if (g_distHistoryCount == 1) return a[0];
  if (g_distHistoryCount == 2) return a[0] < a[1] ? a[0] : a[1];
  if (a[0] > a[1]) { float t = a[0]; a[0] = a[1]; a[1] = t; }
  if (a[1] > a[2]) { float t = a[1]; a[1] = a[2]; a[2] = t; }
  if (a[0] > a[1]) { float t = a[0]; a[0] = a[1]; a[1] = t; }
  return a[1];
}

void serviceDistance() {
  unsigned long now = millis();
  if (now - g_lastDistMs < DIST_INTERVAL_MS) return;
  g_lastDistMs = now;

  float measured = readUltrasonicCm();
  if (measured > 1.0 && measured <= DIST_MAX_CM) {
    pushDistanceSample(measured);
    g_lastEchoMs = now;
  }

  float smoothed = medianDistance();
  if (smoothed > 0.0) g_distanceCm = smoothed;

  bool echoValid = (now - g_lastEchoMs) <= ECHO_TIMEOUT_MS;
  if (!echoValid) {
    g_distHistoryCount = 0;
    g_distHistoryIndex = 0;
    g_distanceCm = DIST_MAX_CM;
  }
  g_effectiveDistanceCm = echoValid ? g_distanceCm : DIST_MAX_CM;

  if (g_effectiveDistanceCm < DIST_BRAKE_CM) {
    g_obstacleBlocked = true;
  } else if (g_effectiveDistanceCm > DIST_RELEASE_CM) {
    g_obstacleBlocked = false;
  }
  g_obstacleNear = g_effectiveDistanceCm <= DIST_SLOW_CM;
}

bool irActive() {
  int level = digitalRead(PIN_IR);
  return IR_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
}

void serviceTrashInput() {
  bool reading = irActive();
  unsigned long now = millis();

  if (reading != g_irRaw) {
    g_irRaw = reading;
    g_irChangeMs = now;
  }

  if ((now - g_irChangeMs) >= IR_DEBOUNCE_MS && g_irStable != g_irRaw) {
    g_irStable = g_irRaw;
    if (g_irStable) {
      g_depositCount++;
      g_lastDepositMs = now;
      Serial.print("Sampah masuk, total setoran: ");
      Serial.println(g_depositCount);
    }
  }
}

void serviceWeight() {
  unsigned long now = millis();
  if (now - g_lastWeightMs < WEIGHT_INTERVAL_MS) return;
  g_lastWeightMs = now;

  if (!scale.is_ready()) return;

  float sample = scale.get_units(1);
  if (isnan(sample) || sample < 0.0) return;

  if (!g_weightPrimed) {
    g_weightG = sample;
    g_weightPrimed = true;
  } else {
    g_weightG = g_weightG * 0.8f + sample * 0.2f;
  }

  if (g_weightG < 5.0) g_weightG = 0.0;
}

String capacityStatusText() {
  if (g_weightG > WEIGHT_FULL_G) return "Hampir penuh";
  if (g_weightG > WEIGHT_PARTIAL_G) return "Terisi sebagian";
  return "Kosong";
}

String trashStatusText() {
  if (g_depositCount > 0 && (millis() - g_lastDepositMs) < TRASH_STATUS_HOLD_MS) return "Sampah masuk";
  return "Menunggu sampah";
}

void serviceMotion() {
  if (!Blynk.connected()) {
    brakeWheels();
    return;
  }

  if (g_obstacleBlocked && g_command != MOVE_BACKWARD) {
    brakeWheels();
    return;
  }

  uint8_t percent = g_obstacleNear ? SPEED_SLOW_PCT : SPEED_NORMAL_PCT;

  switch (g_command) {
    case MOVE_FORWARD:
      driveWheels(1, 1, percent);
      break;
    case MOVE_BACKWARD:
      driveWheels(-1, -1, percent);
      break;
    case MOVE_LEFT:
      driveWheels(-1, 1, percent);
      break;
    case MOVE_RIGHT:
      driveWheels(1, -1, percent);
      break;
    default:
      coastWheels();
      break;
  }
}

void setAllLeds(bool green, bool yellow, bool red) {
  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
  digitalWrite(PIN_LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
}

void updateBuzzer(unsigned long periodMs, unsigned long onMs) {
  if (periodMs == 0) {
    digitalWrite(PIN_BUZZER, LOW);
    return;
  }
  bool on = (millis() % periodMs) < onMs;
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void serviceIndicators() {
  if (g_obstacleBlocked) {
    setAllLeds(false, false, true);
    updateBuzzer(BUZZ_BLOCK_PERIOD_MS, BUZZ_BLOCK_ON_MS);
    g_overallStatus = "Rintangan";
    return;
  }

  if (g_obstacleNear) {
    setAllLeds(false, true, false);
    updateBuzzer(BUZZ_NEAR_PERIOD_MS, BUZZ_NEAR_ON_MS);
    g_overallStatus = "Waspada";
    return;
  }

  if (g_weightG > WEIGHT_FULL_G) {
    setAllLeds(false, false, true);
    updateBuzzer(BUZZ_FULL_PERIOD_MS, BUZZ_FULL_ON_MS);
    g_overallStatus = "Penuh";
    return;
  }

  if (g_weightG > WEIGHT_PARTIAL_G) {
    setAllLeds(false, true, false);
    updateBuzzer(0, 0);
    g_overallStatus = "Terisi sebagian";
    return;
  }

  setAllLeds(true, false, false);
  updateBuzzer(0, 0);
  g_overallStatus = "Normal";
}

void serviceFullNotification() {
  if (g_weightG > WEIGHT_FULL_G && !g_fullNotified) {
    if (!Blynk.connected()) return;
    g_fullNotified = true;
    String message = "Berat isi bin ";
    message += String(g_weightG, 0);
    message += " gram. Segera lakukan pengosongan.";
    Blynk.logEvent("bin_full", message);
    Serial.print("Notifikasi bin penuh terkirim: ");
    Serial.println(message);
    return;
  }

  if (g_weightG < WEIGHT_REARM_G) {
    g_fullNotified = false;
  }
}

void serviceDashboard() {
  serviceFullNotification();

  unsigned long now = millis();
  if (now - g_lastDashboardMs < DASHBOARD_INTERVAL_MS) return;
  g_lastDashboardMs = now;

  if (!Blynk.connected()) return;

  float percent = g_weightG / WEIGHT_CAPACITY_G * 100.0f;
  if (percent > 100.0f) percent = 100.0f;
  if (percent < 0.0f) percent = 0.0f;

  int distance = (int)(g_effectiveDistanceCm + 0.5f);

  Blynk.virtualWrite(VP_DISTANCE, distance);
  Blynk.virtualWrite(VP_STATUS, g_overallStatus);
  Blynk.virtualWrite(VP_WEIGHT, g_weightG);
  Blynk.virtualWrite(VP_CAPACITY_PCT, percent);
  Blynk.virtualWrite(VP_DEPOSIT_COUNT, g_depositCount);
  Blynk.virtualWrite(VP_TRASH_STATUS, trashStatusText());
  Blynk.virtualWrite(VP_CAPACITY_STATUS, capacityStatusText());
}

void restartDistanceGrace() {
  g_lastEchoMs = 0;
  g_distHistoryCount = 0;
  g_distHistoryIndex = 0;
  g_lastKnownMs = millis();
  g_sensorWarned = false;
}

void serviceConnection() {
  if (Blynk.connected()) return;

  unsigned long now = millis();
  if (now - g_lastConnectMs < RECONNECT_INTERVAL_MS) return;
  g_lastConnectMs = now;

  if (WiFi.status() != WL_CONNECTED) return;

  brakeWheels();
  Serial.println("Menghubungkan ke Blynk...");
  unsigned long blockedFromMs = millis();
  Blynk.connect(CONNECT_TIMEOUT_MS);
  if (millis() - blockedFromMs >= ECHO_TIMEOUT_MS) restartDistanceGrace();
}

BLYNK_CONNECTED() {
  Blynk.virtualWrite(VP_STATUS, g_overallStatus);
  Blynk.virtualWrite(VP_DEPOSIT_COUNT, g_depositCount);
}

BLYNK_WRITE(V2) {
  bool pressed = param.asInt() == 1;
  if (pressed) {
    g_command = MOVE_FORWARD;
  } else if (g_command == MOVE_FORWARD) {
    g_command = MOVE_STOP;
  }
}

BLYNK_WRITE(V3) {
  bool pressed = param.asInt() == 1;
  if (pressed) {
    g_command = MOVE_BACKWARD;
  } else if (g_command == MOVE_BACKWARD) {
    g_command = MOVE_STOP;
  }
}

BLYNK_WRITE(V4) {
  bool pressed = param.asInt() == 1;
  if (pressed) {
    g_command = MOVE_LEFT;
  } else if (g_command == MOVE_LEFT) {
    g_command = MOVE_STOP;
  }
}

BLYNK_WRITE(V5) {
  bool pressed = param.asInt() == 1;
  if (pressed) {
    g_command = MOVE_RIGHT;
  } else if (g_command == MOVE_RIGHT) {
    g_command = MOVE_STOP;
  }
}

BLYNK_WRITE(V6) {
  if (param.asInt() == 1) g_command = MOVE_STOP;
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_IR, INPUT);

  pwmInit();
  coastWheels();
  setAllLeds(true, false, false);
  digitalWrite(PIN_BUZZER, LOW);

  scale.begin(PIN_HX_DOUT, PIN_HX_SCK);
  scale.set_scale(CALIBRATION_FACTOR);
  if (scale.wait_ready_timeout(2000)) {
    scale.tare(10);
    Serial.println("Load cell siap dan sudah di-tare (bin harus kosong saat boot)");
  } else {
    Serial.println("HX711 tidak terdeteksi, cek kabel DT dan SCK");
  }

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void loop() {
  if (CALIBRATION_MODE) {
    if (scale.is_ready()) {
      Serial.print("raw=");
      Serial.println(scale.read());
    }
    delay(500);
    return;
  }

  Blynk.run();
  serviceConnection();
  serviceDistance();
  serviceTrashInput();
  serviceWeight();
  serviceMotion();
  serviceIndicators();
  serviceDashboard();
}
