#include <IRremote.hpp>

const int IR_PIN = A4;
const int MOTOR_PINS[] = {10, 11, 12, 13};
const unsigned long REARM_DELAY_MS = 2000;

uint8_t rawBuffer[RAW_BUFFER_LENGTH];
uint16_t rawLength = 0;
uint16_t initialGapTicks = 0;
int capturedProtocol = UNKNOWN;
uint16_t capturedCommand = 0;
uint8_t capturedFlags = 0;
bool capturePending = true;
unsigned long lastCaptureMillis = 0;
bool ledOn = false;
unsigned long ledOnMillis = 0;

void copyFrame() {
  rawLength = IrReceiver.decodedIRData.rawlen;
  if (rawLength >= RAW_BUFFER_LENGTH) {
    rawLength = RAW_BUFFER_LENGTH - 1;
  }

  initialGapTicks = IrReceiver.decodedIRData.initialGapTicks;
  capturedProtocol = (int)IrReceiver.decodedIRData.protocol;
  capturedCommand = IrReceiver.decodedIRData.command;
  capturedFlags = IrReceiver.decodedIRData.flags;

  for (uint16_t i = 1; i < rawLength; i++) {
    rawBuffer[i] = IrReceiver.irparams.rawbuf[i];
  }
}

void printCapturedFrame() {
  Serial.print((capturedFlags & IRDATA_FLAGS_IS_REPEAT) ? "REPEAT " : "KEY ");
  Serial.print("Protocol=");
  Serial.print(capturedProtocol);
  Serial.print(" Command=0x");
  Serial.print(capturedCommand, HEX);
  Serial.print(" Flags=0x");
  Serial.println(capturedFlags, HEX);

  Serial.print("rawIRTimings[");
  Serial.print(rawLength);
  Serial.println("]:");
  Serial.print(" -");
  Serial.println((uint32_t)initialGapTicks * MICROS_PER_TICK);

  for (uint16_t i = 1; i < rawLength; i++) {
    Serial.print((i & 1) ? '+' : '-');
    Serial.print((uint32_t)rawBuffer[i] * MICROS_PER_TICK);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  // keytest 期間保持馬達停止
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(MOTOR_PINS[i], OUTPUT);
    digitalWrite(MOTOR_PINS[i], LOW);
  }

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("Single raw capture ready - 115200 baud");
}

void loop() {
  if (ledOn && (unsigned long)(millis() - ledOnMillis) >= 1000) {
    digitalWrite(LED_BUILTIN, LOW);
    ledOn = false;
  }

  if (!capturePending) {
    if ((unsigned long)(millis() - lastCaptureMillis) >= REARM_DELAY_MS) {
      IrReceiver.start();
      capturePending = true;
    }
    return;
  }

  if (!IrReceiver.decode()) {
    return;
  }

  if (IrReceiver.decodedIRData.protocol == NEC ||
      IrReceiver.decodedIRData.protocol == NEC2) {
    digitalWrite(LED_BUILTIN, HIGH);
    ledOn = true;
    ledOnMillis = millis();
  }

  // 只保留標準 NEC／NEC2 的完整 frame，忽略其他協定與碎片
  if ((IrReceiver.decodedIRData.protocol != NEC &&
       IrReceiver.decodedIRData.protocol != NEC2) ||
      IrReceiver.decodedIRData.rawlen < 60) {
    IrReceiver.resume();
    return;
  }

  copyFrame();
  IrReceiver.stop();
  capturePending = false;
  lastCaptureMillis = millis();
  printCapturedFrame();
}
