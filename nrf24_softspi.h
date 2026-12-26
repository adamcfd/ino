#ifndef NRF24_SOFTSPI_H
#define NRF24_SOFTSPI_H

#include <Arduino.h>

// 兩片 Uno 使用相同的 software SPI 腳位
#ifndef NRF_CE_PIN
#define NRF_CE_PIN A0
#endif
#ifndef NRF_CSN_PIN
#define NRF_CSN_PIN A1
#endif
#ifndef NRF_SCK_PIN
#define NRF_SCK_PIN A2
#endif
#ifndef NRF_MOSI_PIN
#define NRF_MOSI_PIN A3
#endif
#ifndef NRF_MISO_PIN
#define NRF_MISO_PIN A5
#endif

#define NRF_CMD_R_REGISTER       0x00
#define NRF_CMD_W_REGISTER       0x20
#define NRF_CMD_R_RX_PAYLOAD     0x61
#define NRF_CMD_W_TX_PAYLOAD     0xA0
#define NRF_CMD_FLUSH_TX         0xE1
#define NRF_CMD_FLUSH_RX         0xE2
#define NRF_CMD_NOP              0xFF

#define NRF_REG_CONFIG           0x00
#define NRF_REG_EN_AA            0x01
#define NRF_REG_EN_RXADDR        0x02
#define NRF_REG_SETUP_AW         0x03
#define NRF_REG_SETUP_RETR       0x04
#define NRF_REG_RF_CH            0x05
#define NRF_REG_RF_SETUP         0x06
#define NRF_REG_STATUS           0x07
#define NRF_REG_RX_ADDR_P0       0x0A
#define NRF_REG_TX_ADDR          0x10
#define NRF_REG_RX_PW_P0         0x11
#define NRF_REG_FIFO_STATUS      0x17
#define NRF_REG_DYNPD            0x1C
#define NRF_REG_FEATURE          0x1D

#define NRF_STATUS_RX_DR         0x40
#define NRF_STATUS_TX_DS         0x20
#define NRF_STATUS_MAX_RT        0x10

class NRF24SoftSPI {
public:
  void begin() {
    pinMode(NRF_CE_PIN, OUTPUT);
    pinMode(NRF_CSN_PIN, OUTPUT);
    pinMode(NRF_SCK_PIN, OUTPUT);
    pinMode(NRF_MOSI_PIN, OUTPUT);
    pinMode(NRF_MISO_PIN, INPUT);

    digitalWrite(NRF_CE_PIN, LOW);
    digitalWrite(NRF_CSN_PIN, HIGH);
    digitalWrite(NRF_SCK_PIN, LOW);
    digitalWrite(NRF_MOSI_PIN, LOW);
  }

  uint8_t transfer(uint8_t out) {
    uint8_t in = 0;

    for (int8_t bit = 7; bit >= 0; bit--) {
      uint8_t mask = (uint8_t)(1U << bit);
      digitalWrite(NRF_SCK_PIN, LOW);
      digitalWrite(NRF_MOSI_PIN, (out & mask) ? HIGH : LOW);
      delayMicroseconds(1);
      digitalWrite(NRF_SCK_PIN, HIGH);
      delayMicroseconds(1);
      if (digitalRead(NRF_MISO_PIN)) {
        in |= mask;
      }
      digitalWrite(NRF_SCK_PIN, LOW);
    }
    return in;
  }

  uint8_t command(uint8_t cmd, uint8_t *data = 0, uint8_t len = 0,
                  bool write = false) {
    digitalWrite(NRF_CSN_PIN, LOW);
    uint8_t status = transfer(cmd);

    for (uint8_t i = 0; i < len; i++) {
      uint8_t in = transfer(write ? data[i] : NRF_CMD_NOP);
      if (!write) {
        data[i] = in;
      }
    }

    digitalWrite(NRF_CSN_PIN, HIGH);
    return status;
  }

  uint8_t readReg(uint8_t reg) {
    uint8_t value = 0;
    command(NRF_CMD_R_REGISTER | reg, &value, 1, false);
    return value;
  }

  void writeReg(uint8_t reg, uint8_t value) {
    command(NRF_CMD_W_REGISTER | reg, &value, 1, true);
  }

  void readBuf(uint8_t cmd, uint8_t *data, uint8_t len) {
    command(cmd, data, len, false);
  }

  void writeBuf(uint8_t cmd, uint8_t *data, uint8_t len) {
    command(cmd, data, len, true);
  }

  uint8_t status() {
    return command(NRF_CMD_NOP);
  }

  void flushTx() {
    command(NRF_CMD_FLUSH_TX);
  }

  void flushRx() {
    command(NRF_CMD_FLUSH_RX);
  }
};

void nrfSetup(NRF24SoftSPI &nrf, bool receiver) {
  uint8_t address[5] = {0x11, 0x22, 0x33, 0x44, 0x55};

  nrf.begin();
  delay(10);

  // Backward-compatible fixed payload, no auto-ACK
  nrf.writeReg(NRF_REG_EN_AA, 0x00);
  nrf.writeReg(NRF_REG_EN_RXADDR, 0x01);
  nrf.writeReg(NRF_REG_SETUP_AW, 0x03);
  nrf.writeReg(NRF_REG_SETUP_RETR, 0x00);
  nrf.writeReg(NRF_REG_RF_CH, 76);
  nrf.writeReg(NRF_REG_RF_SETUP, 0x06);
  nrf.writeReg(NRF_REG_RX_PW_P0, 0x01);
  nrf.writeReg(NRF_REG_FEATURE, 0x00);
  nrf.writeReg(NRF_REG_DYNPD, 0x00);
  nrf.writeBuf(NRF_REG_RX_ADDR_P0, address, 5);
  nrf.writeBuf(NRF_REG_TX_ADDR, address, 5);
  nrf.flushTx();
  nrf.flushRx();
  nrf.writeReg(NRF_REG_STATUS, 0x70);

  // CRC 2 bytes + PWR_UP; receiver also sets PRIM_RX
  nrf.writeReg(NRF_REG_CONFIG, receiver ? 0x0F : 0x0E);
  digitalWrite(NRF_CE_PIN, receiver ? HIGH : LOW);
}

#endif
