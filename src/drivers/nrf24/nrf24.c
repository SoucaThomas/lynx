#include "nrf24.h"

#include "drivers/clock/clock.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>

static inline void csn_low(void) { gpio_clear(NRF24_PORT, NRF24_CSN_PIN); }
static inline void csn_high(void) { gpio_set(NRF24_PORT, NRF24_CSN_PIN); }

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
