#include <Arduino.h>

// 模組 B（soft SPI）：D2=CE、D3=CSN、D4=SCK、D5=MOSI、D6=MISO
#define NRF_CE_PIN 2
#define NRF_CSN_PIN 3
#define NRF_SCK_PIN 4
#define NRF_MOSI_PIN 5
#define NRF_MISO_PIN 6
#include "nrf24_softspi.h"

// 沿用目前的左馬達接反與前後方向修正
const int LEFT_FORWARD_PIN = 11;
const int LEFT_BACKWARD_PIN = 10;
const int RIGHT_FORWARD_PIN = 12;
const int RIGHT_BACKWARD_PIN = 13;

const unsigned long RECEIVE_TIMEOUT_MS = 300;

NRF24SoftSPI nrf;
unsigned long lastReceiveMillis = 0;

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
  if (action == ACTION_UNKNOWN) {
    action = ACTION_STOP;
  }

  if (action != currentAction) {
    currentAction = action;
    applyAction(currentAction);
  }
}

CarAction actionFromMask(uint8_t mask) {
  switch (mask) {
    case 0:
      return ACTION_STOP;
    case 1: // K0
      return ACTION_FORWARD;
    case 2: // K1
      return ACTION_BACKWARD;
    case 4: // K2
      return ACTION_LEFT;
    case 8: // K3
      return ACTION_RIGHT;
    default:
      // 多鍵同時按下視為停止
      return ACTION_UNKNOWN;
  }
}

bool verifyNrf() {
  return nrf.readReg(NRF_REG_RF_CH) == 76 &&
         nrf.readReg(NRF_REG_SETUP_AW) == 0x03 &&
         nrf.readReg(NRF_REG_RX_PW_P0) == 0x01 &&
         nrf.readReg(NRF_REG_CONFIG) == 0x0F;
}

void setup() {
  Serial.begin(9600);

  pinMode(LEFT_FORWARD_PIN, OUTPUT);
  pinMode(LEFT_BACKWARD_PIN, OUTPUT);
  pinMode(RIGHT_FORWARD_PIN, OUTPUT);
  pinMode(RIGHT_BACKWARD_PIN, OUTPUT);
  applyAction(ACTION_STOP);

  nrfSetup(nrf, true);
  delay(2);

  if (!verifyNrf()) {
    Serial.println("nRF init verify failed");
    while (true) {
    }
  }

  lastReceiveMillis = millis();
}

void loop() {
  uint8_t status = nrf.status();
  if (status & NRF_STATUS_RX_DR) {
    uint8_t mask = 0;
    nrf.readBuf(NRF_CMD_R_RX_PAYLOAD, &mask, 1);
    nrf.writeReg(NRF_REG_STATUS, NRF_STATUS_RX_DR);
    lastReceiveMillis = millis();
    updateAction(actionFromMask(mask));
  }

  // 遙控器失聯或封包超時時停止馬達
  if ((unsigned long)(millis() - lastReceiveMillis) >= RECEIVE_TIMEOUT_MS) {
    updateAction(ACTION_STOP);
  }
}
