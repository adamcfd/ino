#include <Arduino.h>
#include <IRremote.hpp>
#include <Servo.h>

// IR 感應器維持接在 A4，不使用 8-key 鍵盤
// micro servo：Signal=D8、VCC=5V、GND=GND
const int IR_PIN = A4;
const uint8_t SERVO_PIN = 8;
const int SERVO_MIN_ANGLE = 0;
const int SERVO_MAX_ANGLE = 180;
const int SERVO_START_ANGLE = 90;
const int SERVO_STEP_DEGREE = 15;
const unsigned long IR_TIMEOUT_MS = 100;

// 沿用目前的左馬達接反與前後方向修正
const int LEFT_FORWARD_PIN = 11;
const int LEFT_BACKWARD_PIN = 10;
const int RIGHT_FORWARD_PIN = 12;
const int RIGHT_BACKWARD_PIN = 13;

enum CarAction {
  ACTION_STOP,
  ACTION_FORWARD,
  ACTION_BACKWARD,
  ACTION_LEFT,
  ACTION_RIGHT
};

CarAction currentAction = ACTION_STOP;
unsigned long lastIRMillis = 0;
uint16_t lastCommand = 0;
Servo steeringServo;
int servoAngle = SERVO_START_ANGLE;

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

void updateAction(CarAction action) {
  if (action != currentAction) {
    currentAction = action;
    applyAction(currentAction);
  }
}

CarAction actionFromCommand(uint16_t command) {
  switch (command) {
    case 0x18: // 向上／前進
      return ACTION_FORWARD;
    case 0x52: // 向下／後退
      return ACTION_BACKWARD;
    case 0x08: // 向左
      return ACTION_LEFT;
    case 0x5A: // 向右
      return ACTION_RIGHT;
    case 0x16: // servo 右轉，只 stop 車身
    case 0x0D: // servo 左轉，只 stop 車身
    case 0x1C: // OK
    default:
      return ACTION_STOP;
  }
}

void moveServo(int delta) {
  int nextAngle = servoAngle + delta;
  if (nextAngle < SERVO_MIN_ANGLE) {
    nextAngle = SERVO_MIN_ANGLE;
  }
  if (nextAngle > SERVO_MAX_ANGLE) {
    nextAngle = SERVO_MAX_ANGLE;
  }

  if (nextAngle != servoAngle) {
    servoAngle = nextAngle;
    steeringServo.write(servoAngle);
  }
}

void setup() {
  pinMode(LEFT_FORWARD_PIN, OUTPUT);
  pinMode(LEFT_BACKWARD_PIN, OUTPUT);
  pinMode(RIGHT_FORWARD_PIN, OUTPUT);
  pinMode(RIGHT_BACKWARD_PIN, OUTPUT);
  applyAction(ACTION_STOP);

  steeringServo.attach(SERVO_PIN);
  steeringServo.write(servoAngle);

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  lastIRMillis = millis();
}

void loop() {
  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.protocol == NEC ||
        IrReceiver.decodedIRData.protocol == NEC2) {
      uint16_t command = IrReceiver.decodedIRData.command;
      bool isRepeat = (IrReceiver.decodedIRData.flags &
                       IRDATA_FLAGS_IS_REPEAT) != 0;

      if (isRepeat) {
        command = lastCommand;
      } else {
        lastCommand = command;
      }

      lastIRMillis = millis();
      updateAction(actionFromCommand(command));

      // 只在每次實際按鍵時轉 15°，忽略 repeat
      if (!isRepeat) {
        if (command == 0x16) {
          moveServo(SERVO_STEP_DEGREE);   // 右轉
        } else if (command == 0x0D) {
          moveServo(-SERVO_STEP_DEGREE); // 左轉
        }
      }
    }
    IrReceiver.resume();
  }

  // 車身在沒有新輸入後 100ms 停止；servo 保留角度
  if (currentAction != ACTION_STOP &&
      (unsigned long)(millis() - lastIRMillis) >= IR_TIMEOUT_MS) {
    updateAction(ACTION_STOP);
  }
}
