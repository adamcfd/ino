// 左馬達接反：邏輯左前使用 11，左後使用 10；右馬達 12＝右前、13＝右後
const int LEFT_FORWARD_PIN = 11;
const int LEFT_BACKWARD_PIN = 10;
const int RIGHT_FORWARD_PIN = 12;
const int RIGHT_BACKWARD_PIN = 13;

void writeMotors(bool leftForward, bool leftBackward,
                 bool rightForward, bool rightBackward) {
  digitalWrite(LEFT_FORWARD_PIN, leftForward ? HIGH : LOW);
  digitalWrite(LEFT_BACKWARD_PIN, leftBackward ? HIGH : LOW);
  digitalWrite(RIGHT_FORWARD_PIN, rightForward ? HIGH : LOW);
  digitalWrite(RIGHT_BACKWARD_PIN, rightBackward ? HIGH : LOW);
}

void stopMotors() {
  writeMotors(false, false, false, false);
}

void runStep(const char *label, bool leftForward, bool leftBackward,
             bool rightForward, bool rightBackward) {
  Serial.println(label);
  writeMotors(leftForward, leftBackward, rightForward, rightBackward);
  delay(5000);
  stopMotors();
  delay(200);
}

void setup() {
  Serial.begin(9600);

  pinMode(LEFT_FORWARD_PIN, OUTPUT);
  pinMode(LEFT_BACKWARD_PIN, OUTPUT);
  pinMode(RIGHT_FORWARD_PIN, OUTPUT);
  pinMode(RIGHT_BACKWARD_PIN, OUTPUT);
  stopMotors();

  // 測試前請將車輪懸空
  delay(1000);
  runStep("Forward", false, true, false, true);
  runStep("Backward", true, false, true, false);
  runStep("Left", false, true, true, false);
  runStep("Right", true, false, false, true);

  Serial.println("Motor test complete");
}

void loop() {
  // 測試完成後保持停止
}
