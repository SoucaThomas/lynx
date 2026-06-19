#ifndef RADIO_PROTO_H
#define RADIO_PROTO_H

#include <stddef.h>
#include <stdint.h>

#define RADIO_HEADER_CTRL  0xFC // ground → FC control frame
#define RADIO_HEADER_TELEM 0xFD // FC → ground telemetry (ACK payload)

// Both ends must use the same 5-byte pipe address (defined in radio_proto.c).
#define RADIO_ADDR_LEN 5
extern const uint8_t radio_addr[RADIO_ADDR_LEN];

// arm byte bit flags
#define RADIO_ARM_BIT  0x01
#define RADIO_KILL_BIT 0x02

// Control frame: ground → FC, 32 bytes
typedef struct __attribute__((packed)) {
    uint8_t header;   // RADIO_HEADER_CTRL
    uint8_t seq;      // rolling 0-255
    int16_t throttle; // 0 to 1000
    int16_t roll;     // -500 to +500
    int16_t pitch;    // -500 to +500
    int16_t yaw;      // -500 to +500
    uint8_t arm;      // bit0=arm, bit1=kill
    uint8_t mode;     // 0=MANUAL 1=GUIDED 2=AUTO
    uint8_t _pad[18];
    uint16_t crc; // CRC-16/CCITT over bytes 0..29
} nrf_ctrl_frame_t;

// Telemetry ACK frame: FC → ground, 32 bytes
typedef struct __attribute__((packed)) {
    uint8_t header; // RADIO_HEADER_TELEM
    uint8_t seq;    // mirrors rx seq
    int16_t roll_cdeg;
    int16_t pitch_cdeg;
    int16_t yaw_cdeg;
    uint16_t batt_mv;
    uint8_t arm_state;
    uint8_t failsafe;
    uint8_t num_sats;
    uint8_t _pad[17];
    uint16_t crc;
} nrf_telem_frame_t;

// CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection).
uint16_t radio_crc16(const uint8_t *data, size_t len);

#endif // RADIO_PROTO_H
