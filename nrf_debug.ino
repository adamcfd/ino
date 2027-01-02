#include <Arduino.h>

// 小車端模組 B（soft SPI）：D2=CE、D3=CSN、D4=SCK、D5=MOSI、D6=MISO
#define NRF_CE_PIN 2
#define NRF_CSN_PIN 3
#define NRF_SCK_PIN 4
#define NRF_MOSI_PIN 5
#define NRF_MISO_PIN 6
#include "nrf24_softspi.h"

// 不驅動馬達或舵機，只透過 USB Serial 观察收到的封包
NRF24SoftSPI nrf;
uint32_t packetCount = 0;
unsigned long lastHeartbeatMillis = 0;

bool verifyNrf() {
  return nrf.readReg(NRF_REG_RF_CH) == 76 &&
         nrf.readReg(NRF_REG_SETUP_AW) == 0x03 &&
         nrf.readReg(NRF_REG_RX_PW_P0) == 0x01 &&
         nrf.readReg(NRF_REG_CONFIG) == 0x0F;
}

const char *actionName(uint8_t mask) {
  switch (mask) {
    case 0:
      return "STOP";
    case 1:
      return "FORWARD (K0)";
    case 2:
      return "BACKWARD (K1)";
    case 4:
      return "LEFT (K2)";
    case 8:
      return "RIGHT (K3)";
    default:
      return "MULTI/UNKNOWN";
  }
}

void setup() {
  Serial.begin(115200);

  nrfSetup(nrf, true);
  delay(2);

  if (!verifyNrf()) {
    Serial.println("nRF init verify failed");
    while (true) {
    }
  }

  Serial.println("nRF RX debug ready");
  Serial.println("115200 baud; waiting for remote2...");
  lastHeartbeatMillis = millis();
}

void loop() {
  uint8_t status = nrf.status();
  if (status & NRF_STATUS_RX_DR) {
    uint8_t mask = 0;
    nrf.readBuf(NRF_CMD_R_RX_PAYLOAD, &mask, 1);
    uint8_t fifoStatus = nrf.readReg(NRF_REG_FIFO_STATUS);
    nrf.writeReg(NRF_REG_STATUS, NRF_STATUS_RX_DR);
    packetCount++;

    Serial.print("RX #");
    Serial.print(packetCount);
    Serial.print(" mask=0x");
    Serial.print(mask, HEX);
    Serial.print(" (");
    Serial.print(mask, DEC);
    Serial.print(") ");
    Serial.print(actionName(mask));
    Serial.print(" status=0x");
    Serial.print(status, HEX);
    Serial.print(" fifo=0x");
    Serial.println(fifoStatus, HEX);
  }

  if ((unsigned long)(millis() - lastHeartbeatMillis) >= 1000) {
    Serial.print("HEARTBEAT packets=");
    Serial.println(packetCount);
    lastHeartbeatMillis = millis();
  }
}
