#include <IRremote.hpp>

const int IR_PIN = A4;

// 左馬達接反：邏輯左前使用 11，左後使用 10；右馬達 12＝右前、13＝右後
const int LEFT_FORWARD_PIN = 11;
const int LEFT_BACKWARD_PIN = 10;
const int RIGHT_FORWARD_PIN = 12;
const int RIGHT_BACKWARD_PIN = 13; // 也是 Uno 內建 L燈

// NEC 17 鍵方向鍵（IRremote 4.x command）
// Up=前進、Down=後退、Left=左轉、Right=右轉、OK=停止
const uint16_t CMD_FORWARD = 0x46;  // Up，完整 code 0xFF629D
const uint16_t CMD_BACKWARD = 0x15; // Down，完整 code 0xFFA857
const uint16_t CMD_LEFT = 0x44;     // Left，完整 code 0xFF22DD
const uint16_t CMD_RIGHT = 0x43;    // Right，完整 code 0xFFC23D
const uint16_t CMD_STOP = 0x40;     // OK，完整 code 0xFF02FD

const unsigned long COMMAND_TIMEOUT_MS = 500;

enum CarAction {
  ACTION_STOP,
  ACTION_FORWARD,
  ACTION_BACKWARD,
  ACTION_LEFT,
  ACTION_RIGHT,
  ACTION_UNKNOWN
};

CarAction currentAction = ACTION_STOP;
unsigned long lastCommandMillis = 0;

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

CarAction actionFromCommand(uint16_t command) {
  if (command == CMD_FORWARD) {
    return ACTION_FORWARD;
  }
  if (command == CMD_BACKWARD) {
    return ACTION_BACKWARD;
  }
  if (command == CMD_LEFT) {
    return ACTION_LEFT;
  }
  if (command == CMD_RIGHT) {
    return ACTION_RIGHT;
  }
  if (command == CMD_STOP) {
    return ACTION_STOP;
  }
  return ACTION_UNKNOWN;
}

void printAction(CarAction action) {
  switch (action) {
    case ACTION_FORWARD:
      Serial.println("Forward");
      break;
    case ACTION_BACKWARD:
      Serial.println("Backward");
      break;
    case ACTION_LEFT:
      Serial.println("Left");
      break;
    case ACTION_RIGHT:
      Serial.println("Right");
      break;
    case ACTION_STOP:
      Serial.println("Stop");
      break;
    default:
      Serial.println("Unknown command -> Stop");
      break;
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(LEFT_FORWARD_PIN, OUTPUT);
  pinMode(LEFT_BACKWARD_PIN, OUTPUT);
  pinMode(RIGHT_FORWARD_PIN, OUTPUT);
  pinMode(RIGHT_BACKWARD_PIN, OUTPUT);
  applyAction(ACTION_STOP);

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("NEC 17-key motor control ready");
}

void loop() {
  if (IrReceiver.decode()) {
    bool isRepeat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
    decode_type_t protocol = IrReceiver.decodedIRData.protocol;

    // 只處理 NEC／NEC2，其他協定視為未知並停車
    if (protocol != NEC && protocol != NEC2) {
      if (!isRepeat) {
        currentAction = ACTION_STOP;
        applyAction(currentAction);
        Serial.println("Non-NEC -> Stop");
      }
      IrReceiver.resume();
      return;
    }

    CarAction action = actionFromCommand(IrReceiver.decodedIRData.command);
    if (action == ACTION_UNKNOWN) {
      if (!isRepeat) {
        currentAction = ACTION_STOP;
        applyAction(currentAction);
        printAction(ACTION_UNKNOWN);
      }
    } else {
      currentAction = action;
      lastCommandMillis = millis();
      applyAction(currentAction);
      if (!isRepeat) {
        printAction(currentAction);
      }
    }

    IrReceiver.resume();
  }

  // 按鍵放開後沒有重複訊號時自動停車
  if (currentAction != ACTION_STOP &&
      (unsigned long)(millis() - lastCommandMillis) > COMMAND_TIMEOUT_MS) {
    currentAction = ACTION_STOP;
    applyAction(currentAction);
    Serial.println("Timeout -> Stop");
  }
}
