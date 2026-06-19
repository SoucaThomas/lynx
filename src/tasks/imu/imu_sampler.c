#include "imu_sampler.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/imu/imu.h"
#include "shared_state.h"

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/exti.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

static SemaphoreHandle_t imu_int_sem;

#define IMU_STACK_WORDS configMINIMAL_STACK_SIZE
#define IMU_PRIORITY    (tskIDLE_PRIORITY + 6)

void exti0_isr(void) { // name must match startup.c weak slot
    exti_reset_request(EXTI0);
    BaseType_t hpw = pdFALSE;
    xSemaphoreGiveFromISR(imu_int_sem, &hpw);
    portYIELD_FROM_ISR(hpw);
}

static void imu_sample_task(void *arg) {
    (void)arg;

    for (;;) {
        xSemaphoreTake(imu_int_sem, portMAX_DELAY);

        imu_sample_t s;
        imu_read_sample(&s); // blocking I2C

        s.timestamp = xTaskGetTickCount();
        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);

        g_state.imu_sample = s;

        xSemaphoreGive(g_state.imu_sample_mutex);
        xSemaphoreGive(g_state.imu_data_ready);
    }
}

void task_imu_sampler_start(void) {
    imu_int_sem = xSemaphoreCreateBinary();
    configASSERT(imu_int_sem);

    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_mode_setup(GPIOB, GPIO_MODE_INPUT, GPIO_PUPD_NONE, GPIO0);
    rcc_periph_clock_enable(RCC_SYSCFG);

    exti_select_source(EXTI0, GPIOB);
    exti_set_trigger(EXTI0, EXTI_TRIGGER_RISING);
    exti_enable_request(EXTI0);
    nvic_set_priority(NVIC_EXTI0_IRQ, 6 << (8 - 4));

    nvic_enable_irq(NVIC_EXTI0_IRQ);
    imu_enable_data_ready_int();

    BaseType_t ok =
        xTaskCreate(imu_sample_task, "imu sample", IMU_STACK_WORDS, NULL, IMU_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok;
}
