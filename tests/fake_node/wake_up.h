// Stands in for the accelerometer on the XIAO Sense.
#pragma once
#include <stdint.h>

extern bool fakeMoved, fakeFeels;
namespace wakeup {
inline bool start(uint8_t) { return fakeFeels; }
inline bool healthy(uint8_t) { return fakeFeels; }
inline bool moved(bool& good) {
  good = fakeFeels;
  const bool was = fakeMoved;
  fakeMoved = false;
  return good && was;
}
}  // namespace wakeup
