#include <Arduino.h>

namespace {

constexpr uint8_t HAND_TRIG_PIN = 27;
constexpr uint8_t HAND_ECHO_PIN = 26;
constexpr uint8_t BIN_TRIG_PIN = 32;
constexpr uint8_t BIN_ECHO_PIN = 34;
constexpr uint32_t ECHO_TIMEOUT_US = 30000;
constexpr uint32_t SENSOR_SETTLE_INTERVAL_MS = 60;
constexpr uint32_t POLL_INTERVAL_MS = 500;

void printDistance(const char *sensorName, uint8_t triggerPin,
                   uint8_t echoPin) {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin, LOW);

  const unsigned long duration =
      pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);
  Serial.print(sensorName);
  if (duration == 0) {
    Serial.println(": timeout (no echo)");
  } else {
    const float distanceCm = duration * 0.0343f / 2.0f;
    Serial.print(": ");
    Serial.print(distanceCm, 1);
    Serial.print(" cm, echo ");
    Serial.print(duration);
    Serial.println(" us");
  }

  delay(SENSOR_SETTLE_INTERVAL_MS);
}

}  // namespace

void setup() {
  Serial.begin(115200);

  pinMode(HAND_TRIG_PIN, OUTPUT);
  pinMode(HAND_ECHO_PIN, INPUT);
  pinMode(BIN_TRIG_PIN, OUTPUT);
  pinMode(BIN_ECHO_PIN, INPUT);
  digitalWrite(HAND_TRIG_PIN, LOW);
  digitalWrite(BIN_TRIG_PIN, LOW);

  Serial.println("Ultrasonic sensor test started.");
}

void loop() {
  printDistance("Hand sensor", HAND_TRIG_PIN, HAND_ECHO_PIN);
  printDistance("Bin sensor", BIN_TRIG_PIN, BIN_ECHO_PIN);
  Serial.println("---");
  delay(POLL_INTERVAL_MS);
}
