#include "imu.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/stm32/rcc.h>

imu_status_t imu_init(void) {
    rcc_periph_clock_enable(RCC_I2C1);

    i2c_peripheral_disable(I2C1);
    i2c_set_speed(I2C1, i2c_speed_sm_100k, 48);

    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_mode_setup(IMU_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, IMU_SCL_PIN | IMU_SDA_PIN);
    gpio_set_output_options(IMU_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, IMU_SCL_PIN | IMU_SDA_PIN);
    gpio_set_af(IMU_PORT, GPIO_AF4, IMU_SCL_PIN | IMU_SDA_PIN);

    i2c_peripheral_enable(I2C1);

    if (imu_read_reg(MPU6500_REG_WHO_AM_I) != MPU6500_WHO_AM_I) {
        return IMU_ERR_WHOAMI;
    }

    return IMU_OK;
}

uint8_t imu_read_reg(uint8_t reg) {
    uint8_t val;
    i2c_transfer7(I2C1, MPU6500_ADDR, &reg, 1, &val, 1);

    return val;
}