#include <IRremote.hpp>

const int IR_PIN = A1;           // 紅外線接收器腳位（對應 diagram.json 的 uno:A1）
const int LED_PIN = LED_BUILTIN; // 內建 L 燈 (Pin 13)

uint8_t lastCommand = 0;         // 用來記住「最後一次按下的按鍵代碼」
bool hasValidKey = false;        // 確認是否已經按過有效按鍵

void setup() {
  Serial.begin(9600);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("IR 長按連續測試開始！請長按遙控器任意鍵...");
}

void loop() {
  if (IrReceiver.decode()) {
    // 檢查這個訊號是不是「長按產生的重複碼 (Repeat Flag)」
    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) {
      if (hasValidKey) {
        digitalWrite(LED_PIN, HIGH);
        Serial.print("長按連續觸發 → Command: 0x");
        Serial.println(lastCommand, HEX);
      }
    } else {
      // 如果是新按下的按鍵，記錄下來並印出
      lastCommand = IrReceiver.decodedIRData.command;
      hasValidKey = true;

      digitalWrite(LED_PIN, HIGH);
      Serial.print("按下按鍵 → Command: 0x");
      Serial.println(lastCommand, HEX);
    }

    delay(50);                 // 短暫亮燈提示（避免拖慢連續接收速度）
    digitalWrite(LED_PIN, LOW);

    IrReceiver.resume();       // 準備接收下一個訊號
  }
}
