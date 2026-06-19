#include "imu.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/stm32/rcc.h>

static int16_t gyro_bias_x, gyro_bias_y, gyro_bias_z;

imu_status_t imu_init(void) {
    rcc_periph_clock_enable(RCC_I2C1);

    i2c_peripheral_disable(I2C1);
    i2c_set_speed(I2C1, i2c_speed_fm_400k, 48);

    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_mode_setup(IMU_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, IMU_SCL_PIN | IMU_SDA_PIN);
    gpio_set_output_options(IMU_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, IMU_SCL_PIN | IMU_SDA_PIN);
    gpio_set_af(IMU_PORT, GPIO_AF4, IMU_SCL_PIN | IMU_SDA_PIN);

    i2c_peripheral_enable(I2C1);

    if (imu_read_reg(MPU6500_REG_WHO_AM_I) != MPU6500_WHO_AM_I) {
        return IMU_ERR_WHOAMI;
    }

    imu_write_reg(MPU6500_REG_PWR_MGMT_1, 0x00);
    imu_write_reg(MPU6500_REG_CONFIG, 0x03);     // DLPF_CFG=3
    imu_write_reg(MPU6500_REG_SMPLRT_DIV, 0x04); // 1 kHz / (1+4) = 200 Hz

    imu_write_reg(MPU6500_REG_GYRO_CONFIG, 0x18);  // FS_SEL=3 → ±2000 dps
    imu_write_reg(MPU6500_REG_ACCEL_CONFIG, 0x18); // AFS_SEL=3 → ±16 g

    return IMU_OK;
}

uint8_t imu_read_reg(uint8_t reg) {
    uint8_t val;
    i2c_transfer7(I2C1, MPU6500_ADDR, &reg, 1, &val, 1);

    return val;
}

void imu_write_reg(uint8_t reg, uint8_t val) {
    uint8_t buf[2] = {reg, val};
    i2c_transfer7(I2C1, MPU6500_ADDR, buf, 2, NULL, 0);
}

void imu_read_sample(imu_sample_t *out) {
    uint8_t reg = MPU6500_ACCEL_XOUT_H;
    uint8_t buf[14];
    i2c_transfer7(I2C1, MPU6500_ADDR, &reg, 1, buf, sizeof(buf));

    out->ax = (int16_t)((buf[0] << 8) | buf[1]);
    out->ay = (int16_t)((buf[2] << 8) | buf[3]);
    out->az = (int16_t)((buf[4] << 8) | buf[5]);
    // buf[6..7] = temperature — no field for it in imu_sample_t, skip.
    out->gx = (int16_t)((int16_t)((buf[8] << 8) | buf[9]) - gyro_bias_x);
    out->gy = (int16_t)((int16_t)((buf[10] << 8) | buf[11]) - gyro_bias_y);
    out->gz = (int16_t)((int16_t)((buf[12] << 8) | buf[13]) - gyro_bias_z);

    out->timestamp = 0; // TODO
}

void imu_calibrate_gyro(void) {
    enum { N = 512 };
    int32_t sx = 0, sy = 0, sz = 0;

    // Read raw (bias zeroed) and average. The board must be still during this.
    gyro_bias_x = 0;
    gyro_bias_y = 0;
    gyro_bias_z = 0;
    for (int i = 0; i < N; i++) {
        imu_sample_t s;
        imu_read_sample(&s);
        sx += s.gx;
        sy += s.gy;
        sz += s.gz;
    }
    gyro_bias_x = (int16_t)(sx / N);
    gyro_bias_y = (int16_t)(sy / N);
    gyro_bias_z = (int16_t)(sz / N);
}

void imu_enable_data_ready_int(void) {
    imu_write_reg(MPU6500_REG_INT_PIN_CFG, 0x10);
    imu_write_reg(MPU6500_REG_INT_ENABLE, 0x01);
}