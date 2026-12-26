#include <Arduino.h>
#include <Servo.h>

// 8 顆按鈕的 G 全部接 GND
// K0→D2、K1→D3、K2→D4、K3→D5；K4/K5 不使用
// K6→D6、K7→D7；D8 給 9g 舵機 Signal
const uint8_t BUTTON_PINS[8] = {2, 3, 4, 5, 0xFF, 0xFF, 6, 7};
const uint8_t SERVO_PIN = 8;
const int SERVO_MIN_ANGLE = 0;
const int SERVO_MAX_ANGLE = 180;
const int SERVO_START_ANGLE = 90;
const unsigned long SERVO_STEP_MS = 50;
const int SERVO_STEP_DEGREE = 4;

// K0 前進、K1 後退、K2 右轉、K3 左轉；K6 左轉、K7 右轉控制舵機
const uint8_t KEY_FORWARD = 1U << 0;
const uint8_t KEY_BACKWARD = 1U << 1;
const uint8_t KEY_CAR_RIGHT = 1U << 2;
const uint8_t KEY_CAR_LEFT = 1U << 3;
const uint8_t KEY_SERVO_LEFT = 1U << 6;  // K6
const uint8_t KEY_SERVO_RIGHT = 1U << 7; // K7
const uint8_t DIRECTION_MASK = KEY_FORWARD | KEY_BACKWARD |
                               KEY_CAR_LEFT | KEY_CAR_RIGHT;
const uint8_t SERVO_MASK = KEY_SERVO_LEFT | KEY_SERVO_RIGHT;

Servo steeringServo;
int servoAngle = SERVO_START_ANGLE;
unsigned long lastServoMoveMillis = 0;

// 左馬達接反：邏輯左前使用 11，左後使用 10；右馬達 12＝右前、13＝右後
const int LEFT_FORWARD_PIN = 11;
const int LEFT_BACKWARD_PIN = 10;
const int RIGHT_FORWARD_PIN = 12;
const int RIGHT_BACKWARD_PIN = 13; // 也是 Uno 內建 L燈

enum CarAction {
  ACTION_STOP,
  ACTION_FORWARD,
  ACTION_BACKWARD,
  ACTION_LEFT,
  ACTION_RIGHT,
  ACTION_UNKNOWN
};

CarAction currentAction = ACTION_STOP;

void writeMotors(bool leftForward, bool leftBackward,
                 bool rightForward, bool rightBackward) {
  digitalWrite(LEFT_FORWARD_PIN, leftForward ? HIGH : LOW);
  digitalWrite(LEFT_BACKWARD_PIN, leftBackward ? HIGH : LOW);
  digitalWrite(RIGHT_FORWARD_PIN, rightForward ? HIGH : LOW);
  digitalWrite(RIGHT_BACKWARD_PIN, rightBackward ? HIGH : LOW);
}

void applyAction(CarAction action) {
  switch (action) {
    case ACTION_FORWARD:
      // 保留先前實測的前後方向修正
      writeMotors(false, true, false, true);
      break;
    case ACTION_BACKWARD:
      writeMotors(true, false, true, false);
      break;
    case ACTION_LEFT:
      writeMotors(false, true, true, false);
      break;
    case ACTION_RIGHT:
      writeMotors(true, false, false, true);
      break;
    case ACTION_STOP:
    default:
      writeMotors(false, false, false, false);
      break;
  }
}

uint8_t readButtons() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 8; i++) {
    if (BUTTON_PINS[i] != 0xFF && digitalRead(BUTTON_PINS[i]) == LOW) {
      mask |= (uint8_t)(1U << i);
    }
  }
  return mask;
}

CarAction actionFromMask(uint8_t mask) {
  switch (mask & DIRECTION_MASK) {
    case 0:
      return ACTION_STOP;
    case KEY_FORWARD: // K0
      return ACTION_FORWARD;
    case KEY_BACKWARD: // K1
      return ACTION_BACKWARD;
    case KEY_CAR_RIGHT: // K2
      return ACTION_RIGHT;
    case KEY_CAR_LEFT: // K3
      return ACTION_LEFT;
    default:
      // 多個方向鍵同時按下視為停止
      return ACTION_UNKNOWN;
  }
}

void updateServo(uint8_t mask) {
  uint8_t servoButtons = mask & SERVO_MASK;

  // 兩鍵同時按下或全部放開時，保持目前角度
  if (servoButtons != KEY_SERVO_LEFT &&
      servoButtons != KEY_SERVO_RIGHT) {
    return;
  }

  unsigned long now = millis();
  if ((unsigned long)(now - lastServoMoveMillis) < SERVO_STEP_MS) {
    return;
  }
  lastServoMoveMillis = now;

  if (servoButtons == KEY_SERVO_LEFT) {
    servoAngle -= SERVO_STEP_DEGREE;
    if (servoAngle < SERVO_MIN_ANGLE) {
      servoAngle = SERVO_MIN_ANGLE;
    }
  } else {
    servoAngle += SERVO_STEP_DEGREE;
    if (servoAngle > SERVO_MAX_ANGLE) {
      servoAngle = SERVO_MAX_ANGLE;
    }
  }

  steeringServo.write(servoAngle);
}

void setup() {
  // 按鈕使用內部上拉電阻，按下為 LOW
  for (uint8_t i = 0; i < 8; i++) {
    if (BUTTON_PINS[i] != 0xFF) {
      pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    }
  }

  steeringServo.attach(SERVO_PIN);
  steeringServo.write(servoAngle);
  lastServoMoveMillis = millis();

  pinMode(LEFT_FORWARD_PIN, OUTPUT);
  pinMode(LEFT_BACKWARD_PIN, OUTPUT);
  pinMode(RIGHT_FORWARD_PIN, OUTPUT);
  pinMode(RIGHT_BACKWARD_PIN, OUTPUT);
  applyAction(ACTION_STOP);
}

void loop() {
  uint8_t buttons = readButtons();
  CarAction action = actionFromMask(buttons);
  if (action == ACTION_UNKNOWN) {
    action = ACTION_STOP;
  }

  if (action != currentAction) {
    currentAction = action;
    applyAction(currentAction);
  }

  updateServo(buttons);
}
