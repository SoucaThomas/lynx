#ifndef MAHONY_H
#define MAHONY_H

// Mahony complementary attitude filter, IMU-only (gyro + accelerometer).
// The accelerometer corrects roll and pitch against gravity; without a
// magnetometer, yaw is pure gyro integration and will slowly drift until the
// mag is fused (a later bring-up step).
typedef struct {
    float q0, q1, q2, q3;      // orientation quaternion
    float ifb_x, ifb_y, ifb_z; // integral feedback, estimated gyro bias
} mahony_t;

void mahony_init(mahony_t *m);

// gx/gy/gz in rad/s; ax/ay/az in any consistent unit (normalised internally);
// dt in seconds. An all-zero accel sample is ignored so the estimate stays sane.
void mahony_update(mahony_t *m, float gx, float gy, float gz, float ax, float ay, float az,
                   float dt);

// Euler angles in radians: roll about X, pitch about Y, yaw about Z.
void mahony_to_euler(const mahony_t *m, float *roll, float *pitch, float *yaw);

#endif // MAHONY_H
