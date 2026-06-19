// Lynx ground transmitter — runs on a second Blackpill + nRF24, bare-metal (no
// RTOS). Sends control frames at 50 Hz so the flight controller's task_radio
// can be brought up. The stick values are a test pattern for now; real stick
// ADCs replace them later. Reuses the FC's nrf24 driver and wire protocol so
// the two ends can never drift out of sync.

#include <stddef.h>

#include "drivers/clock/clock.h"
#include "drivers/led/led.h"
#include "drivers/nrf24/nrf24.h"
#include "drivers/uart/uart.h"
#include "proto/radio_proto.h"

int main(void) {
    clock_init();
    led_init();
    uart_init();
    printu(C_BOLD C_CYAN "lynx ground TX\n" C_RESET);

    if (nrf24_init() != NRF24_OK) {
        printu(C_RED "nrf24 init failed" C_RESET "\n");
    }
    nrf24_config_tx(radio_addr);

    uint8_t seq = 0;
    for (;;) {
        nrf_ctrl_frame_t f = {0};
        f.header = RADIO_HEADER_CTRL;
        f.seq = seq++;

        // Test pattern: throttle ramps 0→1000, sticks sweep ±, so the FC prints
        // visibly moving values. Replace with real stick ADC reads later.
        f.throttle = (int16_t)(((uint32_t)f.seq * 1000u) / 256u);
        f.roll = (int16_t)(((int)f.seq - 128) * 3);
        f.pitch = (int16_t)(-f.roll);
        f.yaw = (int16_t)(f.roll / 2);
        f.arm = 0;
        f.mode = 0;
        f.crc = radio_crc16((const uint8_t *)&f, offsetof(nrf_ctrl_frame_t, crc));

        if (nrf24_transmit((const uint8_t *)&f, sizeof(f))) {
            led_toggle(); // toggles only while the FC is receiving + ACKing

            // The FC's telemetry rides back as the ACK payload (sets RX_DR).
            if (nrf24_read_reg(NRF24_REG_STATUS) & NRF24_STATUS_RX_DR) {
                uint8_t buf[NRF24_PAYLOAD];
                nrf24_read_payload(buf, NRF24_PAYLOAD);
                nrf24_get_clear_irq();
                const nrf_telem_frame_t *t = (const nrf_telem_frame_t *)buf;
                if (t->header == RADIO_HEADER_TELEM &&
                    radio_crc16(buf, offsetof(nrf_telem_frame_t, crc)) == t->crc) {
                    printu("telem rpy %d %d %d cdeg  batt %u  arm %u  fs %u\n", t->roll_cdeg,
                           t->pitch_cdeg, t->yaw_cdeg, t->batt_mv, t->arm_state, t->failsafe);
                }
            }
        }
        delay_ms(20); // 50 Hz
    }
}
