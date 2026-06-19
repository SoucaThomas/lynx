#include "radio.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/nrf24/nrf24.h"
#include "proto/radio_proto.h"
#include "shared_state.h"

#include "libopencm3/cm3/nvic.h"
#include "libopencm3/stm32/exti.h"
#include "libopencm3/stm32/gpio.h"
#include "libopencm3/stm32/rcc.h"

#define RADIO_STACK_WORDS (configMINIMAL_STACK_SIZE * 2) // printu + frame buffer
#define RADIO_PRIORITY    (tskIDLE_PRIORITY + 5)

#define DEG_PER_RAD 57.2957795f

static SemaphoreHandle_t nrf24_irq_sem;

// nRF24 IRQ is active-low on PB10 → EXTI10 falling edge.
void exti15_10_isr(void) {
    if (exti_get_flag_status(EXTI10)) {
        exti_reset_request(EXTI10);
        BaseType_t hpw = pdFALSE;
        xSemaphoreGiveFromISR(nrf24_irq_sem, &hpw);
        portYIELD_FROM_ISR(hpw);
    }
}

// Validate a 32-byte frame and, if good, publish it as rc_cmd.
static void handle_frame(const uint8_t *buf) {
    const nrf_ctrl_frame_t *f = (const nrf_ctrl_frame_t *)buf;

    if (f->header != RADIO_HEADER_CTRL) {
        return;
    }
    if (radio_crc16(buf, offsetof(nrf_ctrl_frame_t, crc)) != f->crc) {
        return; // corrupt — drop
    }

    rc_cmd_t cmd;
    cmd.throttle = (float)f->throttle / 1000.0f;
    cmd.roll = (float)f->roll / 500.0f;
    cmd.pitch = (float)f->pitch / 500.0f;
    cmd.yaw = (float)f->yaw / 500.0f;
    cmd.armed = (f->arm & RADIO_ARM_BIT) != 0;
    cmd.kill = (f->arm & RADIO_KILL_BIT) != 0;
    cmd.seq = f->seq;
    cmd.mode = (fm_mode_t)f->mode;
    ss_set_rc_cmd(&cmd);

    g_state.last_pkt_tick = xTaskGetTickCount(); // atomic 32-bit write

    state_est_t est = ss_get_state_est();
    arm_state_t arm;
    failsafe_mode_t fs;
    ss_get_arm_fs(&arm, &fs);

    nrf_telem_frame_t t = {0};
    t.header = RADIO_HEADER_TELEM;
    t.seq = f->seq;
    t.roll_cdeg = (int16_t)(est.roll_rad * DEG_PER_RAD * 100.0f);
    t.pitch_cdeg = (int16_t)(est.pitch_rad * DEG_PER_RAD * 100.0f);
    t.yaw_cdeg = (int16_t)(est.yaw_rad * DEG_PER_RAD * 100.0f);
    t.batt_mv = g_state.batt_mv;
    t.arm_state = (uint8_t)arm;
    t.failsafe = (uint8_t)fs;
    t.num_sats = 0;
    t.crc = radio_crc16((const uint8_t *)&t, offsetof(nrf_telem_frame_t, crc));
    nrf24_write_ack_payload((const uint8_t *)&t, sizeof(t));
}

static void radio_task(void *arg) {
    (void)arg;

    nrf24_config_rx(radio_addr); // RX mode, start listening

    for (;;) {
        xSemaphoreTake(nrf24_irq_sem, portMAX_DELAY);

        uint8_t status = nrf24_read_reg(NRF24_REG_STATUS);
        if (status & NRF24_STATUS_RX_DR) {
            // Drain every payload the FIFO holds (up to 3 may be queued).
            while (!(nrf24_read_reg(NRF24_REG_FIFO_STATUS) & NRF24_FIFO_RX_EMPTY)) {
                uint8_t frame[NRF24_PAYLOAD];
                nrf24_read_payload(frame, NRF24_PAYLOAD);
                handle_frame(frame);
            }
        }
        nrf24_get_clear_irq();
    }
}

void radio_start(void) {
    nrf24_irq_sem = xSemaphoreCreateBinary();
    configASSERT(nrf24_irq_sem);

    // PB10 input + EXTI10 falling edge (nRF24 IRQ is active-low).
    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_mode_setup(GPIOB, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, GPIO10);
    rcc_periph_clock_enable(RCC_SYSCFG);
    exti_select_source(EXTI10, GPIOB);
    exti_set_trigger(EXTI10, EXTI_TRIGGER_FALLING);
    exti_enable_request(EXTI10);
    nvic_set_priority(NVIC_EXTI15_10_IRQ, 6 << (8 - 4)); // ≥ syscall priority
    nvic_enable_irq(NVIC_EXTI15_10_IRQ);

    BaseType_t ok = xTaskCreate(radio_task, "radio", RADIO_STACK_WORDS, NULL, RADIO_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok;
}
