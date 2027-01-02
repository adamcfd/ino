#include <Arduino.h>
#include <Servo.h>

// 直接使用 8-key 測試，不經過 IR
const uint8_t SERVO_PIN = 8;
const uint8_t LEFT_BUTTON_PIN = 6;  // K6
const uint8_t RIGHT_BUTTON_PIN = 7; // K7

const int SERVO_MIN_ANGLE = 0;
const int SERVO_MAX_ANGLE = 180;
const int SERVO_START_ANGLE = 90;
const unsigned long SERVO_STEP_MS = 50;
const int SERVO_STEP_DEGREE = 4;

Servo steeringServo;
int servoAngle = SERVO_START_ANGLE;
unsigned long lastServoMoveMillis = 0;

void setup() {
  Serial.begin(115200);

  pinMode(LEFT_BUTTON_PIN, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON_PIN, INPUT_PULLUP);

  steeringServo.attach(SERVO_PIN);
  steeringServo.write(servoAngle);
  lastServoMoveMillis = millis();

  Serial.println("9g test ready - 115200 baud");
  Serial.println("K6 left, K7 right; release holds angle");
}

void loop() {
  bool leftPressed = digitalRead(LEFT_BUTTON_PIN) == LOW;
  bool rightPressed = digitalRead(RIGHT_BUTTON_PIN) == LOW;

  // 都沒按或同時按兩鍵時，保留目前角度
  if (leftPressed == rightPressed) {
    return;
  }

  unsigned long now = millis();
  if ((unsigned long)(now - lastServoMoveMillis) < SERVO_STEP_MS) {
    return;
  }
  lastServoMoveMillis = now;

  int nextAngle = servoAngle;
  if (leftPressed) {
    nextAngle -= SERVO_STEP_DEGREE;
    if (nextAngle < SERVO_MIN_ANGLE) {
      nextAngle = SERVO_MIN_ANGLE;
    }
  } else {
    nextAngle += SERVO_STEP_DEGREE;
    if (nextAngle > SERVO_MAX_ANGLE) {
      nextAngle = SERVO_MAX_ANGLE;
    }
  }

  if (nextAngle != servoAngle) {
    servoAngle = nextAngle;
    steeringServo.write(servoAngle);
    Serial.print("angle=");
    Serial.println(servoAngle);
  }
}
