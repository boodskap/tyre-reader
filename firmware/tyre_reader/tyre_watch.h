// Decides what the caps' messages mean: which tyre is low, which has not been heard, and when it is
// worth listening. No Arduino code, so that it can be tested on a computer.
#pragma once
#include <stdint.h>

#include "tyre_caps.h"

namespace tyres {

constexpr uint8_t kMost = 6;
constexpr uint32_t kMinute = 60000, kHour = 60 * kMinute;

// Whether the vehicle is being used, from an accelerometer that says once a second if it felt
// something. A slammed door is over in a moment. An engine and a road go on.
class Motion {
 public:
  static constexpr uint32_t kPauseMs = 10000;       // movements this close together belong together
  static constexpr uint8_t kNeeded = 5;             // so many looks with movement count as driving
  static constexpr uint32_t kStopMs = 5 * kMinute;  // still for so long: parked. Longer than a red light

  void look(bool moved, uint32_t now) {
    if (moved) {
      row_ = seen_ && now - last_ <= kPauseMs ? (row_ < 255 ? row_ + 1 : 255) : 1;
      seen_ = true;
      last_ = now;
      if (row_ >= kNeeded) driving_ = true;
    } else if (seen_ && now - last_ > kStopMs) {
      seen_ = false;
      driving_ = false;
      row_ = 0;
    }
  }
  bool driving() const { return driving_; }

 private:
  bool driving_ = false, seen_ = false;
  uint8_t row_ = 0;
  uint32_t last_ = 0;
};

// When to listen: always while driving. While parked for ten minutes, and then for ten minutes
// every four hours, because listening costs most of the battery.
class Plan {
 public:
  static constexpr uint32_t kWindow = 10 * kMinute, kEvery = 4 * kHour;

  bool listen(bool driving, uint32_t now) {
    if (driving || !started_) since_ = now;
    started_ = true;
    const uint32_t parked = now - since_;
    if (parked >= kEvery) since_ = now;
    return driving || now - since_ < kWindow;
  }

 private:
  bool started_ = false;
  uint32_t since_ = 0;
};

class Tyre {
 public:
  static constexpr uint32_t kSilentMs = 30 * kMinute;  // of driving, without a word: something is wrong
  static constexpr uint32_t kOldMs = 6 * kHour;        // older numbers are not told any more
  static constexpr uint8_t kSureAfter = 2;             // low messages in a row
  static constexpr int32_t kBackKpa = 10;              // this far above the limit it is good again

  // The number of the cap on this tyre, 0 for none. Another number starts afresh.
  void setNumber(uint32_t number) {
    if (number == number_) return;
    *this = Tyre();
    number_ = number;
  }
  bool used() const { return number_ != 0; }
  uint32_t number() const { return number_; }

  void hear(const tyrecap::Reading& r, int32_t limitKpa, uint32_t now) {
    kpa_ = r.kpa;
    tenthsC_ = r.tenthsC;
    heardAt_ = now;
    heard_ = true;
    drivenMs_ = 0;
    if (r.kpa < limitKpa) {
      if (below_ < kSureAfter) below_++;
      if (below_ >= kSureAfter) low_ = true;
    } else {
      below_ = 0;
      if (r.kpa >= limitKpa + kBackKpa || limitKpa == 0) low_ = false;
    }
  }
  // Time passed. drivenMs: how much of it the reader listened while driving.
  void pass(uint32_t drivenMs, uint32_t now) {
    if (!used()) return;
    drivenMs_ = drivenMs_ + drivenMs > kSilentMs ? kSilentMs : drivenMs_ + drivenMs;
    if (heard_ && now - heardAt_ >= kOldMs) heard_ = false;
  }
  bool silent() const { return used() && drivenMs_ >= kSilentMs; }
  bool known() const { return used() && heard_ && !silent(); }
  bool low() const { return used() && low_; }  // stays until the cap itself says that it is over
  int32_t kpa() const { return kpa_; }
  int16_t tenthsC() const { return tenthsC_; }

 private:
  uint32_t number_ = 0, heardAt_ = 0, drivenMs_ = 0;
  int32_t kpa_ = 0;
  int16_t tenthsC_ = 0;
  uint8_t below_ = 0;
  bool heard_ = false, low_ = false;
};

// When the buzzer tells about one tyre: at once, and twice more at ten minutes' distance while driving.
class Reminder {
 public:
  static constexpr uint8_t kTimes = 3;
  static constexpr uint32_t kEvery = 10 * kMinute;

  bool due(bool low, bool driving, uint32_t now) {
    if (!low) {
      times_ = 0;
      return false;
    }
    if (times_ >= kTimes || (times_ > 0 && (!driving || now - last_ < kEvery))) return false;
    times_++;
    last_ = now;
    return true;
  }

 private:
  uint8_t times_ = 0;
  uint32_t last_ = 0;
};

}  // namespace tyres
