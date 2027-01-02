#include <Arduino.h>

// 模組 B（soft SPI）：D2=CE、D3=CSN、D4=SCK、D5=MOSI、D6=MISO
#define NRF_CE_PIN 2
#define NRF_CSN_PIN 3
#define NRF_SCK_PIN 4
#define NRF_MOSI_PIN 5
#define NRF_MISO_PIN 6
#include "nrf24_softspi.h"

// K0～K3 接 D8～D11，8 顆按鈕的 G 接 GND
// K0前進、K1後退、K2左轉、K3右轉
const uint8_t BUTTON_PINS[4] = {8, 9, 10, 11};
const unsigned long SEND_INTERVAL_MS = 50;

NRF24SoftSPI nrf;
unsigned long lastSendMillis = 0;
uint8_t lastMask = 0xFF;

uint8_t readButtons() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (digitalRead(BUTTON_PINS[i]) == LOW) {
      mask |= (uint8_t)(1U << i);
    }
  }
  return mask;
}

bool verifyNrf() {
  return nrf.readReg(NRF_REG_RF_CH) == 76 &&
         nrf.readReg(NRF_REG_SETUP_AW) == 0x03 &&
         nrf.readReg(NRF_REG_RX_PW_P0) == 0x01 &&
         nrf.readReg(NRF_REG_CONFIG) == 0x0E;
}

void transmit(uint8_t value) {
  digitalWrite(NRF_CE_PIN, LOW);
  nrf.writeBuf(NRF_CMD_W_TX_PAYLOAD, &value, 1);

  // Auto-Ack 關閉，使用大於 10µs 的 CE pulse
  digitalWrite(NRF_CE_PIN, HIGH);
  delayMicroseconds(15);
  digitalWrite(NRF_CE_PIN, LOW);

  bool finished = false;
  unsigned long start = millis();
  while ((unsigned long)(millis() - start) < 20) {
    uint8_t status = nrf.status();
    if (status & (NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT)) {
      nrf.writeReg(NRF_REG_STATUS,
                   status & (NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT));
      if (status & NRF_STATUS_MAX_RT) {
        nrf.flushTx();
      }
      finished = true;
      break;
    }
  }

  if (!finished) {
    nrf.flushTx();
    nrf.writeReg(NRF_REG_STATUS, NRF_STATUS_TX_DS | NRF_STATUS_MAX_RT);
  }
}

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  }

  nrfSetup(nrf, false);
  delay(2);

  if (!verifyNrf()) {
    Serial.println("nRF init verify failed");
    while (true) {
    }
  }

  transmit(0); // 開機先送停止
  lastSendMillis = millis();
}

void loop() {
  if ((unsigned long)(millis() - lastSendMillis) < SEND_INTERVAL_MS) {
    return;
  }

  uint8_t mask = readButtons();
  transmit(mask);
  lastSendMillis = millis();

  if (mask != lastMask) {
    Serial.print("Buttons: 0x");
    Serial.println(mask, HEX);
    lastMask = mask;
  }
}
