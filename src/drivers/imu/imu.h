#ifndef IMU_H
#define IMU_H

#include "shared_state.h"
#include <stdint.h>

#define MPU6500_ADDR             0x68
#define MPU6500_REG_WHO_AM_I     0x75
#define MPU6500_WHO_AM_I         0x70
#define MPU6500_REG_PWR_MGMT_1   0x6B
#define MPU6500_REG_SMPLRT_DIV   0x19
#define MPU6500_REG_CONFIG       0x1A
#define MPU6500_REG_GYRO_CONFIG  0x1B
#define MPU6500_REG_ACCEL_CONFIG 0x1C
#define MPU6500_ACCEL_XOUT_H     0x3B
#define MPU6500_REG_INT_PIN_CFG  0x37
#define MPU6500_REG_INT_ENABLE   0x38
#define MPU6500_REG_INT_STATUS   0x3A
#define MPU6500_GYRO_LSB_PER_DPS 16.4f   // → dps; ×(π/180) for rad/s
#define MPU6500_ACCEL_LSB_PER_G  2048.0f // → g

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

void imu_calibrate_gyro(void);

void imu_enable_data_ready_int(void);

#endif // IMU_H