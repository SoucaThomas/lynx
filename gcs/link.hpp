// The link between the ground station GUI and the vehicle.
//
// The desktop talks USB-serial to the ground Blackpill, which relays over nRF24
// to the flight controller. Both ends share the *exact* wire structs and CRC
// from the firmware (src/proto/radio_proto.h) so the GUI and the FC can never
// drift out of sync.
//
//   SimLink    — a believable fake vehicle so the GUI runs with no hardware.
//   SerialLink — the real path; point it at the ground Blackpill's tty.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "proto/radio_proto.h" // nrf_ctrl_frame_t, nrf_telem_frame_t, radio_crc16
}

namespace gcs {

// Where the link is in its lifecycle (drives the connection UI).
enum class LinkState { Disconnected, Connecting, Connected, Stale };

inline const char *to_string(LinkState s) {
    switch (s) {
    case LinkState::Disconnected:
        return "DISCONNECTED";
    case LinkState::Connecting:
        return "CONNECTING";
    case LinkState::Connected:
        return "CONNECTED";
    case LinkState::Stale:
        return "STALE";
    }
    return "?";
}

// Decoded telemetry in human units (the FC sends fixed-point over the wire).
struct Telemetry {
    float roll_deg = 0, pitch_deg = 0, yaw_deg = 0;
    float batt_v = 0;
    int sats = 0;
    bool armed = false;
    bool failsafe = false;
    std::uint8_t seq = 0;
};

// Control state the GUI owns and pushes to the vehicle.
struct Control {
    float throttle = 0;                 // 0..1
    float roll = 0, pitch = 0, yaw = 0; // -1..1
    bool arm = false;
    bool kill = false;
    std::uint8_t mode = 0; // 0 MANUAL, 1 GUIDED/STABILIZE, 2 AUTO
};

struct Link {
    virtual ~Link() = default;

    virtual bool poll(double now, Telemetry &out) = 0;

    // Push the latest control state toward the vehicle.
    virtual void send(const Control &c) = 0;

    virtual LinkState state() const = 0;
    virtual float packet_rate() const { return 0.0f; } // Hz
    virtual unsigned crc_fails() const { return 0; }   // bad-CRC frames seen
    virtual const char *name() const = 0;

    bool connected() const { return state() == LinkState::Connected; }
};

// Map a decoded control struct to the firmware wire frame (shared CRC).
inline nrf_ctrl_frame_t encode_ctrl(const Control &c, std::uint8_t seq) {
    nrf_ctrl_frame_t f{};

    f.header = RADIO_HEADER_CTRL;
    f.seq = seq;
    f.throttle = (int16_t)std::lround(c.throttle * 1000.0f);
    f.roll = (int16_t)std::lround(c.roll * 500.0f);
    f.pitch = (int16_t)std::lround(c.pitch * 500.0f);
    f.yaw = (int16_t)std::lround(c.yaw * 500.0f);
    f.arm = (std::uint8_t)((c.arm ? RADIO_ARM_BIT : 0) | (c.kill ? RADIO_KILL_BIT : 0));
    f.mode = c.mode;
    f.crc = radio_crc16((const std::uint8_t *)&f, offsetof(nrf_ctrl_frame_t, crc));
    return f;
}

inline void decode_telem(const nrf_telem_frame_t &t, Telemetry &out) {
    out.roll_deg = t.roll_cdeg / 100.0f;
    out.pitch_deg = t.pitch_cdeg / 100.0f;
    out.yaw_deg = t.yaw_cdeg / 100.0f;
    out.batt_v = t.batt_mv / 1000.0f;
    out.sats = t.num_sats;
    out.armed = t.arm_state != 0;
    out.failsafe = t.failsafe != 0;
    out.seq = t.seq;
}

// ---------------------------------------------------------------------------
// SimLink - a believable fake so the GUI is useful with nothing plugged in
// ---------------------------------------------------------------------------
class SimLink : public Link {
  public:
    bool poll(double now, Telemetry &out) override {
        float t = (float)now;
        out.roll_deg = 18.0f * std::sin(t * 0.7f);
        out.pitch_deg = 9.0f * std::sin(t * 0.5f + 1.0f);
        out.yaw_deg = std::fmod(t * 12.0f + 360.0f, 360.0f);
        float v = 12.6f - 0.0008f * t - 0.7f * m_ctrl.throttle; // sags under load
        out.batt_v = v < 9.6f ? 9.6f : v;
        out.sats = 11;
        out.armed = m_ctrl.arm && !m_ctrl.kill;
        out.failsafe = m_ctrl.kill;
        out.seq = (std::uint8_t)((long)(now * 50.0) & 0xFF); // 50 Hz
        return true;
    }
    void send(const Control &c) override { m_ctrl = c; }
    LinkState state() const override { return LinkState::Connected; }
    float packet_rate() const override { return 50.0f; }
    const char *name() const override { return "SIM"; }

  private:
    Control m_ctrl{};
};

} // namespace gcs

// ---------------------------------------------------------------------------
// SerialLink — the real path (POSIX termios). Reads framed telemetry from the
// ground Blackpill and writes control frames back.
// ---------------------------------------------------------------------------
#if defined(__unix__) || defined(__APPLE__)

#include <dirent.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

namespace gcs {

// Enumerate likely ground-board serial ports (for the settings port picker).
inline std::vector<std::string> list_serial_ports() {
    std::vector<std::string> out;
    if (DIR *d = ::opendir("/dev")) {
        while (dirent *e = ::readdir(d)) {
            std::string n = e->d_name;
            // macOS: tty.usbserial-*, tty.usbmodem-*. Linux: ttyUSB*, ttyACM*.
            if (n.rfind("tty.usb", 0) == 0 || n.rfind("ttyUSB", 0) == 0 ||
                n.rfind("ttyACM", 0) == 0)
                out.push_back("/dev/" + n);
        }
        ::closedir(d);
    }
    return out;
}

class SerialLink : public Link {
  public:
    explicit SerialLink(const char *path, int baud = B115200) {
        m_fd = ::open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (m_fd < 0)
            return;
        termios tio{};
        if (tcgetattr(m_fd, &tio) != 0) {
            ::close(m_fd);
            m_fd = -1;
            return;
        }
        cfmakeraw(&tio);
        cfsetispeed(&tio, baud);
        cfsetospeed(&tio, baud);
        tio.c_cflag |= (CLOCAL | CREAD);
        tio.c_cflag &= ~CRTSCTS;
        tio.c_cc[VMIN] = 0;
        tio.c_cc[VTIME] = 0;
        tcsetattr(m_fd, TCSANOW, &tio);
    }
    ~SerialLink() override {
        if (m_fd >= 0)
            ::close(m_fd);
    }

    bool ok() const { return m_fd >= 0; }

    bool poll(double now, Telemetry &out) override {
        m_now = now;
        if (m_fd < 0)
            return false;

        std::uint8_t chunk[256];
        for (;;) {
            ssize_t n = ::read(m_fd, chunk, sizeof(chunk));
            if (n <= 0)
                break;
            m_buf.insert(m_buf.end(), chunk, chunk + n);
        }

        const std::size_t FRAME = sizeof(nrf_telem_frame_t);
        bool got = false;
        while (m_buf.size() >= FRAME) {
            if (m_buf[0] != RADIO_HEADER_TELEM) {
                m_buf.erase(m_buf.begin()); // resync to the next candidate header
                continue;
            }
            nrf_telem_frame_t t{};
            std::memcpy(&t, m_buf.data(), FRAME);
            std::uint16_t crc = radio_crc16(m_buf.data(), offsetof(nrf_telem_frame_t, crc));
            if (crc != t.crc) {
                m_crc_fails++;
                m_buf.erase(m_buf.begin()); // bad frame; slide one byte and retry
                continue;
            }
            decode_telem(t, out);
            m_buf.erase(m_buf.begin(), m_buf.begin() + FRAME);
            got = true;
            if (m_last_rx > 0) {
                float dt = (float)(now - m_last_rx);
                if (dt > 0)
                    m_rate = m_rate * 0.9f + (1.0f / dt) * 0.1f; // EMA
            }
            m_last_rx = now;
        }
        return got;
    }

    void send(const Control &c) override {
        if (m_fd < 0)
            return;
        nrf_ctrl_frame_t f = encode_ctrl(c, m_seq++);
        ssize_t r = ::write(m_fd, &f, sizeof(f));
        (void)r;
    }

    LinkState state() const override {
        if (m_fd < 0)
            return LinkState::Disconnected;
        if (m_last_rx < 0)
            return LinkState::Connecting; // port open, no frames yet
        return (m_now - m_last_rx) < 0.5 ? LinkState::Connected : LinkState::Stale;
    }
    float packet_rate() const override { return state() == LinkState::Connected ? m_rate : 0.0f; }
    unsigned crc_fails() const override { return m_crc_fails; }
    const char *name() const override { return "SERIAL"; }

  private:
    int m_fd = -1;
    std::vector<std::uint8_t> m_buf;
    std::uint8_t m_seq = 0;
    double m_last_rx = -1, m_now = 0;
    float m_rate = 0;
    unsigned m_crc_fails = 0;
};

} // namespace gcs

#endif // POSIX
