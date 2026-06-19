#ifndef NRF24_H
#define NRF24_H

#include <stdint.h>

#define NRF24_SPI      SPI2
#define NRF24_PORT     GPIOB
#define NRF24_SCK_PIN  GPIO13
#define NRF24_MISO_PIN GPIO14
#define NRF24_MOSI_PIN GPIO15
#define NRF24_CSN_PIN  GPIO12
#define NRF24_CE_PIN   GPIO9 // PB9: CONTEXT.md says PB11, but the F411 48-pin pkg has no PB11
#define NRF24_IRQ_PIN  GPIO10

#define NRF24_CMD_R_REGISTER 0x00 // OR with the 5-bit register address
#define NRF24_CMD_W_REGISTER 0x20
#define NRF24_CMD_NOP        0xFF

// Registers
#define NRF24_REG_CONFIG 0x00
#define NRF24_REG_STATUS 0x07

// Power-on STATUS: RX FIFO empty (RX_P_NO = 0b111 → 0x0E), no IRQ flags set.
#define NRF24_STATUS_RESET 0x0E

typedef enum {
    NRF24_OK = 0,
    NRF24_ERR_STATUS, // STATUS register did not read its reset value
} nrf24_status_t;

nrf24_status_t nrf24_init(void);

uint8_t nrf24_read_reg(uint8_t reg);
void nrf24_write_reg(uint8_t reg, uint8_t val);

#endif // NRF24_H
