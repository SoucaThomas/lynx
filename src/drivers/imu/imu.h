#ifndef IMU_H
#define IMU_H

#include "shared_state.h"
#include <stdint.h>

#define MPU6500_ADDR           0x68
#define MPU6500_REG_WHO_AM_I   0x75
#define MPU6500_WHO_AM_I       0x70
#define MPU6500_REG_PWR_MGMT_1 0x6B
#define MPU6500_ACCEL_XOUT_H   0x3B

#define IMU_PORT    GPIOB
#define IMU_SCL_PIN GPIO6
#define IMU_SDA_PIN GPIO7

typedef enum {
    IMU_OK = 0,
    IMU_ERR_WHOAMI,
} imu_status_t;

imu_status_t imu_init(void);

uint8_t imu_read_reg(uint8_t reg);
void imu_write_reg(uint8_t reg, uint8_t val);

void imu_read_sample(imu_sample_t *out);

#endif // IMU_H