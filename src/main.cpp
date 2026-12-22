#define BLYNK_TEMPLATE_ID "TMPL6z60szwqY"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "2Ozk0GnghjAQ4EAjc3rdwUd9Wh4tBH5Y"

#include <BlynkSimpleEsp32.h>
#include <Arduino.h>
#include <ESP32Servo.h>
#include <WiFi.h>

namespace {

constexpr char WIFI_SSID[] = "Wokwi-GUEST";
constexpr char WIFI_PASSWORD[] = "";

constexpr uint8_t HAND_TRIG_PIN = 27;
constexpr uint8_t HAND_ECHO_PIN = 26;
constexpr uint8_t BIN_TRIG_PIN = 32;
constexpr uint8_t BIN_ECHO_PIN = 34;
constexpr uint8_t SERVO_PIN = 25;
constexpr uint8_t LED_PIN = 19;
constexpr uint8_t BUZZER_PIN = 18;

constexpr float HAND_DETECTION_DISTANCE_CM = 20.0f;
constexpr float BIN_FULL_DISTANCE_CM = 10.0f;
constexpr float BIN_CAPACITY_FULL_DISTANCE_CM = 3.0f;
constexpr float BIN_CAPACITY_MEDIUM_DISTANCE_CM = 8.0f;
constexpr uint32_t ECHO_TIMEOUT_US = 30000;
constexpr uint32_t SENSOR_POLL_INTERVAL_MS = 100;
constexpr uint32_t BLYNK_RECONNECT_INTERVAL_MS = 5000;
constexpr uint32_t LID_OPEN_DURATION_MS = 3000;
constexpr int LID_CLOSED_ANGLE = 0;
constexpr int LID_OPEN_ANGLE = 90;
constexpr unsigned int ALARM_FREQUENCY_HZ = 2000;

Servo lidServo;
bool binFullAlarmActive = false;
bool hasReadSensors = false;
bool lidIsOpen = false;
bool hasHandDistance = false;
bool hasBinDistance = false;
bool wasBlynkConnected = false;
float lastHandDistanceCm = 0.0f;
float lastBinDistanceCm = 0.0f;
uint32_t lidOpenedAt = 0;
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
  lidServo.write(LID_OPEN_ANGLE);
  lidIsOpen = true;
  lidOpenedAt = millis();
  publishLidState();
  Serial.println("Lid opened.");
}

void closeLid() {
  lidServo.write(LID_CLOSED_ANGLE);
  lidIsOpen = false;
  publishLidState();
  Serial.println("Lid closed.");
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

void setBinFullAlarm(bool active) {
  if (active == binFullAlarmActive) {
    return;
  }

  binFullAlarmActive = active;
  digitalWrite(LED_PIN, active ? HIGH : LOW);
  if (active) {
    tone(BUZZER_PIN, ALARM_FREQUENCY_HZ);
    Serial.println("Bin full: LED and buzzer turned on.");
  } else {
    noTone(BUZZER_PIN);
    Serial.println("Bin not full: LED and buzzer turned off.");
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
  lidServo.write(LID_CLOSED_ANGLE);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Blynk.config(BLYNK_AUTH_TOKEN);
  Serial.println("Smart waste bin initialized.");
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

  if (lidIsOpen) {
    if (static_cast<uint32_t>(now - lidOpenedAt) >= LID_OPEN_DURATION_MS) {
      closeLid();
    }
  }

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

    if (!lidIsOpen && handDistanceCm <= HAND_DETECTION_DISTANCE_CM) {
      openLid();
      Serial.println("Hand detected: lid opened.");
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

  setBinFullAlarm(binDistanceCm <= BIN_FULL_DISTANCE_CM);
}
