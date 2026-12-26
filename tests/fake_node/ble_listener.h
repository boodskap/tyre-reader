// Stands in for the Bluetooth radio. The test hands messages to the sketch with ble::hear().
#pragma once
#include <stddef.h>
#include <stdint.h>

extern bool fakeRadioStarts;
namespace ble {
typedef void (*Handler)(const uint8_t* packet, size_t size, int8_t dbm);
static Handler handler = nullptr;
static bool on = false;
inline bool start(Handler h) {
  handler = h;
  return on = fakeRadioStarts;
}
inline void stop() { on = false; }
inline bool keepGoing() { return on = on && fakeRadioStarts; }
inline bool hear(const uint8_t* packet, size_t size) {
  if (on) handler(packet, size, -60);
  return on;
}
}  // namespace ble
