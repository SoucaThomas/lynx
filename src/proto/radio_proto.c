#include "radio_proto.h"

// Shared 5-byte pipe address ("LYNX" + 1). RX pipe 0 and TX address must match.
const uint8_t radio_addr[RADIO_ADDR_LEN] = {0x4C, 0x59, 0x4E, 0x58, 0x01};

uint16_t radio_crc16(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}
