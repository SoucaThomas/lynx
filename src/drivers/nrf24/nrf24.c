#include "nrf24.h"

#include "drivers/clock/clock.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>

static inline void csn_low(void) { gpio_clear(NRF24_PORT, NRF24_CSN_PIN); }
static inline void csn_high(void) { gpio_set(NRF24_PORT, NRF24_CSN_PIN); }
static inline void ce_low(void) { gpio_clear(NRF24_PORT, NRF24_CE_PIN); }
static inline void ce_high(void) { gpio_set(NRF24_PORT, NRF24_CE_PIN); }

static void nrf24_cmd(uint8_t cmd) {
    csn_low();
    spi_xfer(NRF24_SPI, cmd);
    csn_high();
}

static void nrf24_write_regs(uint8_t reg, const uint8_t *buf, uint8_t len) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_W_REGISTER | reg);
    for (uint8_t i = 0; i < len; i++) {
        spi_xfer(NRF24_SPI, buf[i]);
    }
    csn_high();
}

// Enable ACK-payload + dynamic-payload. Some nRF24L01+ clones (and the non-plus
// chip) ignore FEATURE/DYNPD writes until the legacy ACTIVATE command is sent —
// so write, verify, and ACTIVATE-then-rewrite if it didn't take.
static void nrf24_enable_features(void) {
    nrf24_write_reg(NRF24_REG_FEATURE, 0x06);
    nrf24_write_reg(NRF24_REG_DYNPD, 0x01);
    if (nrf24_read_reg(NRF24_REG_FEATURE) != 0x06) {
        csn_low();
        spi_xfer(NRF24_SPI, 0x50); // ACTIVATE
        spi_xfer(NRF24_SPI, 0x73);
        csn_high();
        nrf24_write_reg(NRF24_REG_FEATURE, 0x06);
        nrf24_write_reg(NRF24_REG_DYNPD, 0x01);
    }
}

uint8_t nrf24_read_reg(uint8_t reg) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_R_REGISTER | reg); // returns STATUS, ignored
    uint8_t val = spi_xfer(NRF24_SPI, NRF24_CMD_NOP);
    csn_high();
    return val;
}

void nrf24_write_reg(uint8_t reg, uint8_t val) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_W_REGISTER | reg);
    spi_xfer(NRF24_SPI, val);
    csn_high();
}

nrf24_status_t nrf24_init(void) {
    rcc_periph_clock_enable(RCC_GPIOB);
    rcc_periph_clock_enable(RCC_SPI2);

    // SCK/MISO/MOSI on SPI2 alternate function (AF5).
    gpio_mode_setup(NRF24_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE,
                    NRF24_SCK_PIN | NRF24_MISO_PIN | NRF24_MOSI_PIN);
    gpio_set_af(NRF24_PORT, GPIO_AF5, NRF24_SCK_PIN | NRF24_MISO_PIN | NRF24_MOSI_PIN);
    gpio_set_output_options(NRF24_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            NRF24_SCK_PIN | NRF24_MOSI_PIN);

    // CSN and CE are software-driven GPIO outputs.
    gpio_mode_setup(NRF24_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, NRF24_CSN_PIN | NRF24_CE_PIN);
    csn_high();                           // deselect
    gpio_clear(NRF24_PORT, NRF24_CE_PIN); // CE low = standby
    // IRQ is an input; the EXTI hook-up comes with the RX path (step 11).
    gpio_mode_setup(NRF24_PORT, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, NRF24_IRQ_PIN);

    // Mode 0 (CPOL=0, CPHA=0), MSB first, 8-bit. SPI2 is on APB1 (48 MHz);
    spi_init_master(NRF24_SPI, SPI_CR1_BAUDRATE_FPCLK_DIV_16, SPI_CR1_CPOL_CLK_TO_0_WHEN_IDLE,
                    SPI_CR1_CPHA_CLK_TRANSITION_1, SPI_CR1_DFF_8BIT, SPI_CR1_MSBFIRST);
    spi_enable_software_slave_management(NRF24_SPI);
    spi_set_nss_high(NRF24_SPI);
    spi_enable(NRF24_SPI);

    delay_ms(5); // Tpd2stby: power-down → standby settle

    if (nrf24_read_reg(NRF24_REG_STATUS) != NRF24_STATUS_RESET) {
        return NRF24_ERR_STATUS;
    }
    return NRF24_OK;
}

void nrf24_config_rx(const uint8_t addr[NRF24_ADDR_LEN]) {
    ce_low(); // configure in standby

    nrf24_write_reg(NRF24_REG_EN_AA, 0x01);     // auto-ACK pipe 0
    nrf24_write_reg(NRF24_REG_EN_RXADDR, 0x01); // pipe 0 open
    nrf24_write_reg(NRF24_REG_SETUP_AW, 0x03);  // 5-byte addresses
    nrf24_write_reg(
        NRF24_REG_SETUP_RETR,
        0x53); // ARD 1500 us: a 32-byte ACK payload at 250 kbps needs > 500 us to return
    nrf24_write_reg(NRF24_REG_RF_CH, 108);     // 2.508 GHz
    nrf24_write_reg(NRF24_REG_RF_SETUP, 0x26); // 250 kbps, PA HIGH
    nrf24_write_reg(NRF24_REG_RX_PW_P0, NRF24_PAYLOAD);
    nrf24_enable_features(); // ACK payload + dynamic payload (clone-safe)

    // RX pipe 0 address must match the TX address for auto-ACK.
    nrf24_write_regs(NRF24_REG_RX_ADDR_P0, addr, NRF24_ADDR_LEN);
    nrf24_write_regs(NRF24_REG_TX_ADDR, addr, NRF24_ADDR_LEN);

    nrf24_cmd(NRF24_CMD_FLUSH_RX);
    nrf24_cmd(NRF24_CMD_FLUSH_TX);
    nrf24_get_clear_irq();

    nrf24_write_reg(NRF24_REG_CONFIG, 0x0F); // PWR_UP, PRIM_RX, 2-byte CRC, IRQs on

    ce_high();   // start listening
    delay_ms(2); // Tstby2a: standby → RX active
}

void nrf24_config_tx(const uint8_t addr[NRF24_ADDR_LEN]) {
    ce_low();

    nrf24_write_reg(NRF24_REG_EN_AA, 0x01);
    nrf24_write_reg(NRF24_REG_EN_RXADDR, 0x01); // pipe 0 receives the ACK
    nrf24_write_reg(NRF24_REG_SETUP_AW, 0x03);
    nrf24_write_reg(
        NRF24_REG_SETUP_RETR,
        0x53); // ARD 1500 us: a 32-byte ACK payload at 250 kbps needs > 500 us to return
    nrf24_write_reg(NRF24_REG_RF_CH, 108);
    nrf24_write_reg(NRF24_REG_RF_SETUP, 0x26);
    nrf24_enable_features(); // ACK payload + dynamic payload (clone-safe)

    // TX address, and pipe-0 RX address must match it for auto-ACK.
    nrf24_write_regs(NRF24_REG_TX_ADDR, addr, NRF24_ADDR_LEN);
    nrf24_write_regs(NRF24_REG_RX_ADDR_P0, addr, NRF24_ADDR_LEN);

    nrf24_cmd(NRF24_CMD_FLUSH_TX);
    nrf24_get_clear_irq();

    nrf24_write_reg(NRF24_REG_CONFIG, 0x0E); // PWR_UP, PRIM_RX=0 (TX), 2-byte CRC
    delay_ms(2);                             // Tpd2stby
}

bool nrf24_transmit(const uint8_t *buf, uint8_t len) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_W_TX_PAYLOAD);
    for (uint8_t i = 0; i < len; i++) {
        spi_xfer(NRF24_SPI, buf[i]);
    }
    csn_high();

    ce_high(); // a >10 µs CE pulse triggers the transmission
    delay_us(15);
    ce_low();

    uint8_t status;
    do {
        status = nrf24_read_reg(NRF24_REG_STATUS);
    } while (!(status & (NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT)));

    if (status & NRF24_STATUS_MAX_RT) {
        nrf24_cmd(NRF24_CMD_FLUSH_TX); // payload is not auto-removed on MAX_RT
    }
    nrf24_write_reg(NRF24_REG_STATUS, NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT);
    return (status & NRF24_STATUS_TX_DS) != 0;
}

uint8_t nrf24_get_clear_irq(void) {
    uint8_t status = nrf24_read_reg(NRF24_REG_STATUS);
    nrf24_write_reg(NRF24_REG_STATUS,
                    status & (NRF24_STATUS_RX_DR | NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT));
    return status;
}

void nrf24_read_payload(uint8_t *buf, uint8_t len) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_R_RX_PAYLOAD);
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = spi_xfer(NRF24_SPI, NRF24_CMD_NOP);
    }
    csn_high();
}

void nrf24_write_ack_payload(const uint8_t *buf, uint8_t len) {
    csn_low();
    spi_xfer(NRF24_SPI, NRF24_CMD_W_ACK_PAYLOAD | 0x00); // pipe 0
    for (uint8_t i = 0; i < len; i++) {
        spi_xfer(NRF24_SPI, buf[i]);
    }
    csn_high();
}
