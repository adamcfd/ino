#include <Arduino.h>
#include "nrf24_softspi.h"

// 9-pin header：D2～D9 為八個按鍵，第 9 腳為 GND
// D2=前、D3=後、D4=左、D5=右、D6=停止，D7～D9 暫保留
const uint8_t BUTTON_PINS[8] = {2, 3, 4, 5, 6, 7, 8, 9};
const unsigned long SEND_INTERVAL_MS = 50;

NRF24SoftSPI nrf;
unsigned long lastSendMillis = 0;
uint8_t lastMask = 0xFF;

uint8_t readButtons() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 8; i++) {
    if (digitalRead(BUTTON_PINS[i]) == LOW) {
      mask |= (uint8_t)(1U << i);
    }
  }
  return mask;
}

void transmit(uint8_t value) {
  nrf.writeBuf(NRF_CMD_W_TX_PAYLOAD, &value, 1);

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
  }
}

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < 8; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  }

  nrfSetup(nrf, false);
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
