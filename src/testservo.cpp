#include <Arduino.h>
#include <ESP32Servo.h>

namespace {

constexpr uint8_t SERVO_PIN = 25;
constexpr uint32_t SERVO_INTERVAL_MS = 5000;
constexpr int SERVO_MIN_ANGLE = 0;
constexpr int SERVO_MAX_ANGLE = 90;

Servo testServo;
int currentAngle = SERVO_MIN_ANGLE;
uint32_t lastMoveAt = 0;

}  // namespace

void setup() {
  Serial.begin(115200);

  testServo.setPeriodHertz(50);
  testServo.attach(SERVO_PIN, 500, 2400);
  testServo.write(currentAngle);
  lastMoveAt = millis();

  Serial.println("Servo test started at 0 degrees.");
}

void loop() {
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastMoveAt) < SERVO_INTERVAL_MS) {
    return;
  }

  currentAngle =
      currentAngle == SERVO_MIN_ANGLE ? SERVO_MAX_ANGLE : SERVO_MIN_ANGLE;
  testServo.write(currentAngle);
  lastMoveAt = now;

  Serial.print("Servo moved to ");
  Serial.print(currentAngle);
  Serial.println(" degrees.");
}
