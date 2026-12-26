// Understands what Bluetooth tyre caps send, without any Arduino code, so that it can be tested on
// a computer. A cap broadcasts short messages that anybody near can read. Every brand writes its
// numbers differently, so only two well-documented kinds are read, and everything else is ignored:
//
// 1. "TPMS1_108A78" to "TPMS4_...", used with the app TPMSII. Maker's data of 18 bytes:
//      00 01 | 80 EA CA 10 8A 78 | pressure in Pa (4) | 1/100 °C (4) | battery % | 1 = no pressure
//    The lowest byte of the two numbers comes first. The pressure is above that of the air outside.
// 2. "BR", used with the app SYTPMS, with the service number 27A5. Maker's data of 7 bytes:
//      state | battery in 1/10 V | °C | pressure in 1/10 psi (2, highest byte first) | check (2)
//    This pressure includes that of the air outside.
//
// Sources, by people who compared recordings with the makers' apps: github.com/ra6070/BLE-TPMS,
// github.com/ricallinson/tpms, github.com/andi38/TPMS and github.com/bkbilly/tpms_ble.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace tyrecap {

struct Reading {
  uint32_t number;   // the last 6 hexadecimal digits of the cap's Bluetooth address
  int32_t kpa;       // above the air outside, as a tyre gauge shows it
  int16_t tenthsC;
  uint8_t kind;      // 1 or 2, see above
};

constexpr int32_t kAirPa = 101325;         // air at sea level. 1000 m up it is about 11000 less
constexpr int32_t kHighestPa = 1600000;    // more than any cap can measure
constexpr int32_t kLowestPa = -20000;      // a cap in the open air may read a little under 0

inline int32_t lowFirst(const uint8_t* b) {
  return static_cast<int32_t>(static_cast<uint32_t>(b[0]) | static_cast<uint32_t>(b[1]) << 8 | static_cast<uint32_t>(b[2]) << 16 | static_cast<uint32_t>(b[3]) << 24);
}

// Puts the numbers into out if they are believable.
inline bool accept(int32_t pa, int32_t hundredthsC, uint8_t kind, Reading& out) {
  if (pa < kLowestPa || pa > kHighestPa || hundredthsC < -4000 || hundredthsC > 15000) return false;
  out.kpa = pa <= 0 ? 0 : (pa + 500) / 1000;
  out.tenthsC = static_cast<int16_t>(hundredthsC / 10);
  out.kind = kind;
  return true;
}

// Reads one Bluetooth advertising message, as it comes from the radio: 2 bytes of head, the sender's
// address with its last byte first, and then fields of length, type and content. Returns false if it
// does not come from a cap that this program knows.
inline bool decode(const uint8_t* packet, size_t size, Reading& out) {
  if (size < 8) return false;
  const uint8_t type = packet[0] & 0x0F;
  const size_t length = packet[1];
  // Only the kinds that carry an address and data: open, not connectable, scan answer, scannable
  if ((type != 0 && type != 2 && type != 4 && type != 6) || length < 6 || length > 37 || size < length + 2) return false;
  const uint8_t* address = packet + 2;
  const uint8_t* maker = nullptr;
  size_t makerSize = 0;
  bool service27a5 = false;
  for (size_t at = 8; at < length + 2;) {
    const size_t field = packet[at];
    if (field == 0) break;                          // padding
    if (at + 1 + field > length + 2) return false;  // damaged
    const uint8_t what = packet[at + 1];
    const uint8_t* content = packet + at + 2;
    if (what == 0xFF) {
      maker = content;
      makerSize = field - 1;
    } else if (what == 0x02 || what == 0x03) {
      for (size_t i = 0; i + 2 < field; i += 2) service27a5 |= content[i] == 0xA5 && content[i + 1] == 0x27;
    }
    at += 1 + field;
  }
  if (!maker) return false;
  out.number = static_cast<uint32_t>(address[2]) << 16 | static_cast<uint32_t>(address[1]) << 8 | address[0];
  if (makerSize == 18 && maker[0] == 0x00 && maker[1] == 0x01) {
    // The cap repeats its own address, which tells it from other things with the same maker's number
    for (int i = 0; i < 6; i++) if (maker[2 + i] != address[5 - i]) return false;
    return accept(lowFirst(maker + 8), lowFirst(maker + 12), 1, out);
  }
  if (makerSize == 7 && service27a5) {
    if (maker[1] < 15 || maker[1] > 40) return false;  // no such battery
    const int32_t tenthsPsi = maker[3] << 8 | maker[4];
    return accept(static_cast<int32_t>(tenthsPsi * 689.476f) - kAirPa, static_cast<int8_t>(maker[2]) * 100, 2, out);
  }
  return false;
}

}  // namespace tyrecap
