#ifndef NRF24_H
#define NRF24_H

#include <stdbool.h>
#include <stdint.h>

#define NRF24_SPI      SPI2
#define NRF24_PORT     GPIOB
#define NRF24_SCK_PIN  GPIO13
#define NRF24_MISO_PIN GPIO14
#define NRF24_MOSI_PIN GPIO15
#define NRF24_CSN_PIN  GPIO12
#define NRF24_CE_PIN   GPIO9 // PB9: CONTEXT.md says PB11, but the F411 48-pin pkg has no PB11
#define NRF24_IRQ_PIN  GPIO10

// SPI command bytes
#define NRF24_CMD_R_REGISTER    0x00 // OR with the 5-bit register address
#define NRF24_CMD_W_REGISTER    0x20
#define NRF24_CMD_R_RX_PAYLOAD  0x61
#define NRF24_CMD_W_TX_PAYLOAD  0xA0
#define NRF24_CMD_FLUSH_TX      0xE1
#define NRF24_CMD_FLUSH_RX      0xE2
#define NRF24_CMD_W_ACK_PAYLOAD 0xA8 // OR with the pipe number
#define NRF24_CMD_NOP           0xFF

// Registers
#define NRF24_REG_CONFIG      0x00
#define NRF24_REG_EN_AA       0x01
#define NRF24_REG_EN_RXADDR   0x02
#define NRF24_REG_SETUP_AW    0x03
#define NRF24_REG_SETUP_RETR  0x04
#define NRF24_REG_RF_CH       0x05
#define NRF24_REG_RF_SETUP    0x06
#define NRF24_REG_STATUS      0x07
#define NRF24_REG_RX_ADDR_P0  0x0A
#define NRF24_REG_TX_ADDR     0x10
#define NRF24_REG_RX_PW_P0    0x11
#define NRF24_REG_FIFO_STATUS 0x17
#define NRF24_REG_DYNPD       0x1C
#define NRF24_REG_FEATURE     0x1D

// STATUS bits (write 1 to clear the IRQ flags)
#define NRF24_STATUS_RX_DR  (1 << 6) // data ready in RX FIFO
#define NRF24_STATUS_TX_DS  (1 << 5) // data sent
#define NRF24_STATUS_MAX_RT (1 << 4) // max retransmits

// FIFO_STATUS bits
#define NRF24_FIFO_RX_EMPTY 0x01

// Power-on STATUS: RX FIFO empty (RX_P_NO = 0b111 → 0x0E), no IRQ flags set.
#define NRF24_STATUS_RESET 0x0E

#define NRF24_ADDR_LEN 5
#define NRF24_PAYLOAD  32

typedef enum {
    NRF24_OK = 0,
    NRF24_ERR_STATUS, // STATUS register did not read its reset value
} nrf24_status_t;

nrf24_status_t nrf24_init(void);

void nrf24_config_rx(const uint8_t addr[NRF24_ADDR_LEN]);

// Configure as a PTX talking to `addr` (used by the ground transmitter).
void nrf24_config_tx(const uint8_t addr[NRF24_ADDR_LEN]);

// Send one payload, blocking until sent (TX_DS) or given up (MAX_RT). Returns
// true if the packet was acknowledged.
bool nrf24_transmit(const uint8_t *buf, uint8_t len);

uint8_t nrf24_get_clear_irq(void);

void nrf24_read_payload(uint8_t *buf, uint8_t len);

void nrf24_write_ack_payload(const uint8_t *buf, uint8_t len);

uint8_t nrf24_read_reg(uint8_t reg);
void nrf24_write_reg(uint8_t reg, uint8_t val);

#endif // NRF24_H
