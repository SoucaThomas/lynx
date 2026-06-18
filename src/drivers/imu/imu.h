#ifndef IMU_H
#define IMU_H

#include <stdint.h>

#define MPU6500_ADDR         0x68 // AD0 -> GND
#define MPU6500_REG_WHO_AM_I 0x75
#define MPU6500_WHO_AM_I     0x70

#define IMU_PORT    GPIOB
#define IMU_SCL_PIN GPIO6
#define IMU_SDA_PIN GPIO7

typedef enum {
    IMU_OK = 0,
    IMU_ERR_WHOAMI,
} imu_status_t;

imu_status_t imu_init(void);
uint8_t imu_read_reg(uint8_t reg);

#endif // IMU_H