#define BLYNK_TEMPLATE_ID "TMPL6z60szwqY"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "2Ozk0GnghjAQ4EAjc3rdwUd9Wh4tBH5Y"

#include <BlynkSimpleEsp32.h>
#include <Arduino.h>
#include <ESP32Servo.h>
#include <WiFi.h>

namespace {

constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";

constexpr uint8_t HAND_TRIG_PIN = 26;
constexpr uint8_t HAND_ECHO_PIN = 34;
constexpr uint8_t BIN_TRIG_PIN = 27;
constexpr uint8_t BIN_ECHO_PIN = 35;
constexpr uint8_t SERVO_PIN = 25;
constexpr uint8_t LED_PIN = 19;
constexpr uint8_t BUZZER_PIN = 18;

constexpr float HAND_DETECTION_DISTANCE_CM = 20.0f;
constexpr float BIN_CAPACITY_FULL_DISTANCE_CM = 4.0f;
constexpr float BIN_CAPACITY_MEDIUM_DISTANCE_CM = 8.0f;
constexpr uint32_t ECHO_TIMEOUT_US = 30000;
constexpr uint32_t SENSOR_POLL_INTERVAL_MS = 100;
constexpr uint32_t BLYNK_RECONNECT_INTERVAL_MS = 5000;
constexpr uint32_t LID_OPEN_DURATION_MS = 5000;
constexpr uint32_t SERVO_MOVEMENT_DURATION_MS = 4000;
constexpr int STOP_US = 1500;
constexpr int SPEED_US = 200;
constexpr int OPEN_PULSE_US = STOP_US - SPEED_US;
constexpr int CLOSE_PULSE_US = STOP_US + SPEED_US;
constexpr unsigned int ALARM_FREQUENCY_HZ = 2000;

enum class LidPhase {
  Closed,
  Opening,
  Open,
  Closing,
};

Servo lidServo;
LidPhase lidPhase = LidPhase::Closed;
bool mediumLevelLedActive = false;
bool fullLevelBuzzerActive = false;
bool hasReadSensors = false;
bool lidIsOpen = false;
bool hasHandDistance = false;
bool hasBinDistance = false;
bool wasBlynkConnected = false;
float lastHandDistanceCm = 0.0f;
float lastBinDistanceCm = 0.0f;
uint32_t lidPhaseStartedAt = 0;
uint32_t lastSensorReadAt = 0;
uint32_t lastBlynkConnectAttemptAt = 0;

const char *getCapacityState(float distanceCm) {
  if (distanceCm <= BIN_CAPACITY_FULL_DISTANCE_CM) {
    return "Full";
  }
  if (distanceCm <= BIN_CAPACITY_MEDIUM_DISTANCE_CM) {
    return "Medium";
  }
  return "Low";
}

void publishLidState() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V2, lidIsOpen ? 1 : 0);
  }
}

void openLid() {
  if (lidPhase == LidPhase::Opening) {
    return;
  }
  if (lidPhase == LidPhase::Open) {
    lidPhaseStartedAt = millis();
    return;
  }

  lidServo.writeMicroseconds(OPEN_PULSE_US);
  lidPhase = LidPhase::Opening;
  lidPhaseStartedAt = millis();
  Serial.println("Lid opening.");
}

void processLid(uint32_t now) {
  if (lidPhase == LidPhase::Opening &&
      static_cast<uint32_t>(now - lidPhaseStartedAt) >=
          SERVO_MOVEMENT_DURATION_MS) {
    lidServo.writeMicroseconds(STOP_US);
    lidPhase = LidPhase::Open;
    lidIsOpen = true;
    lidPhaseStartedAt = now;
    publishLidState();
    Serial.println("Lid opened.");
  } else if (lidPhase == LidPhase::Open &&
             static_cast<uint32_t>(now - lidPhaseStartedAt) >=
                 LID_OPEN_DURATION_MS) {
    lidServo.writeMicroseconds(CLOSE_PULSE_US);
    lidPhase = LidPhase::Closing;
    lidPhaseStartedAt = now;
    Serial.println("Lid closing.");
  } else if (lidPhase == LidPhase::Closing &&
             static_cast<uint32_t>(now - lidPhaseStartedAt) >=
                 SERVO_MOVEMENT_DURATION_MS) {
    lidServo.writeMicroseconds(STOP_US);
    lidPhase = LidPhase::Closed;
    lidIsOpen = false;
    publishLidState();
    Serial.println("Lid closed.");
  }
}

bool readDistanceCm(uint8_t triggerPin, uint8_t echoPin, float &distanceCm) {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin, LOW);

  const unsigned long duration =
      pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) {
    return false;
  }

  distanceCm = duration * 0.0343f / 2.0f;
  return true;
}

void updateBinIndicators(float distanceCm) {
  const bool mediumOrFull = distanceCm <= BIN_CAPACITY_MEDIUM_DISTANCE_CM;
  const bool full = distanceCm <= BIN_CAPACITY_FULL_DISTANCE_CM;

  if (mediumOrFull != mediumLevelLedActive) {
    mediumLevelLedActive = mediumOrFull;
    digitalWrite(LED_PIN, mediumOrFull ? HIGH : LOW);
    Serial.println(mediumOrFull ? "Bin medium or full: LED turned on."
                                : "Bin below medium: LED turned off.");
  }

  if (full != fullLevelBuzzerActive) {
    fullLevelBuzzerActive = full;
    if (full) {
      tone(BUZZER_PIN, ALARM_FREQUENCY_HZ);
      Serial.println("Bin full: buzzer turned on.");
    } else {
      noTone(BUZZER_PIN);
      Serial.println("Bin below full: buzzer turned off.");
    }
  }
}

}  // namespace

BLYNK_WRITE(V3) {
  if (param.asInt() == 1) {
    openLid();
    Serial.println("Manual open requested from Blynk.");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(HAND_TRIG_PIN, OUTPUT);
  pinMode(HAND_ECHO_PIN, INPUT);
  pinMode(BIN_TRIG_PIN, OUTPUT);
  pinMode(BIN_ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(HAND_TRIG_PIN, LOW);
  digitalWrite(BIN_TRIG_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  noTone(BUZZER_PIN);

  lidServo.setPeriodHertz(50);
  lidServo.attach(SERVO_PIN, 500, 2400);
  lidServo.writeMicroseconds(STOP_US);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Blynk.config(BLYNK_AUTH_TOKEN);
  Serial.println("Production smart waste bin initialized.");
}

void loop() {
  uint32_t now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (static_cast<uint32_t>(now - lastBlynkConnectAttemptAt) >=
               BLYNK_RECONNECT_INTERVAL_MS) {
      lastBlynkConnectAttemptAt = now;
      Blynk.connect(1000);
    }
  }

  now = millis();
  const bool blynkConnected = Blynk.connected();
  if (blynkConnected && !wasBlynkConnected) {
    publishLidState();
    if (hasHandDistance) {
      Blynk.virtualWrite(V0, lastHandDistanceCm);
    }
    if (hasBinDistance) {
      Blynk.virtualWrite(V1, lastBinDistanceCm);
      Blynk.virtualWrite(V4, getCapacityState(lastBinDistanceCm));
    }
  }
  wasBlynkConnected = blynkConnected;

  processLid(now);

  if (hasReadSensors &&
      static_cast<uint32_t>(now - lastSensorReadAt) <
          SENSOR_POLL_INTERVAL_MS) {
    return;
  }
  hasReadSensors = true;
  lastSensorReadAt = now;

  float handDistanceCm = 0.0f;
  if (readDistanceCm(HAND_TRIG_PIN, HAND_ECHO_PIN, handDistanceCm)) {
    lastHandDistanceCm = handDistanceCm;
    hasHandDistance = true;
    if (Blynk.connected()) {
      Blynk.virtualWrite(V0, handDistanceCm);
    }

    Serial.print("Hand distance: ");
    Serial.print(handDistanceCm, 1);
    Serial.println(" cm");

    if (lidPhase == LidPhase::Closed &&
        handDistanceCm <= HAND_DETECTION_DISTANCE_CM) {
      openLid();
    }
  } else {
    Serial.println("Hand sensor timeout; skipping this reading.");
  }

  float binDistanceCm = 0.0f;
  if (!readDistanceCm(BIN_TRIG_PIN, BIN_ECHO_PIN, binDistanceCm)) {
    Serial.println("Bin-level sensor timeout; keeping current alarm state.");
    return;
  }

  lastBinDistanceCm = binDistanceCm;
  hasBinDistance = true;
  if (Blynk.connected()) {
    Blynk.virtualWrite(V1, binDistanceCm);
    Blynk.virtualWrite(V4, getCapacityState(binDistanceCm));
  }

  Serial.print("Bin distance: ");
  Serial.print(binDistanceCm, 1);
  Serial.println(" cm");

  updateBinIndicators(binDistanceCm);
}
