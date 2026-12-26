// Hears Bluetooth messages that anybody may read ("advertising") with the nRF52840's own radio. It
// only listens: it never sends anything, connects to nothing and has no name of its own. So it does
// not need the Bluetooth library, whose system part would take over the chip's clock, flash and USB
// events that sensor_node.h uses. Don't start Bluefruit in the same program.
//
// It works in the background through an interrupt, also while the LoRa radio is busy, and leaves
// messages in a small queue. It knows nothing about tyres: the sketch gives it a function that
// looks at each message. The radio's settings are those of the Bluetooth Core Specification for
// advertising at 1 Mbit/s, compared with Apache NimBLE's driver for the same chip.
//
// Current while it listens: about 5 to 7 mA by the chip's data sheet, not measured here.
#pragma once
#include <Arduino.h>

namespace ble {

constexpr size_t kLongest = 37;  // sender's address and 31 bytes of data
typedef void (*Handler)(const uint8_t* packet, size_t size, int8_t dbm);

struct State {
  Handler handler;
  volatile bool on;
  uint8_t channel;                   // 0 to 2: Bluetooth channels 37, 38 and 39
  volatile uint32_t good, damaged;   // messages since the start, for finding faults
  uint8_t packet[2 + kLongest + 3] __attribute__((aligned(4)));
};
static State state = {};

inline bool crystalRuns() {
  constexpr uint32_t wanted = CLOCK_HFCLKSTAT_SRC_Msk | CLOCK_HFCLKSTAT_STATE_Msk;
  return (NRF_CLOCK->HFCLKSTAT & wanted) == wanted;
}

// The radio needs the crystal clock. The USB part of the board's library uses it as well.
inline bool startCrystal() {
  if (crystalRuns()) return true;
  NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
  NRF_CLOCK->TASKS_HFCLKSTART = 1;
  for (int i = 0; i < 200 && !crystalRuns(); i++) delayMicroseconds(50);
  return crystalRuns();
}

inline void halt() {
  NRF_RADIO->INTENCLR = 0xFFFFFFFF;
  NRF_RADIO->SHORTS = 0;
  if (NRF_RADIO->STATE != RADIO_STATE_STATE_Disabled) {
    NRF_RADIO->EVENTS_DISABLED = 0;
    NRF_RADIO->TASKS_DISABLE = 1;
    for (int i = 0; i < 100 && !NRF_RADIO->EVENTS_DISABLED; i++) delayMicroseconds(5);
  }
  NRF_RADIO->EVENTS_END = 0;
  NVIC_ClearPendingIRQ(RADIO_IRQn);
}

inline void tune() {
  static const uint8_t megahertzOver2400[3] = {2, 26, 80};
  NRF_RADIO->FREQUENCY = megahertzOver2400[state.channel];
  NRF_RADIO->DATAWHITEIV = 37 + state.channel;
  NRF_RADIO->PACKETPTR = reinterpret_cast<uint32_t>(state.packet);
  NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_ADDRESS_RSSISTART_Msk;
  NRF_RADIO->INTENSET = RADIO_INTENSET_END_Msk;
  NRF_RADIO->TASKS_RXEN = 1;
}

// Starts to listen. Returns false if the clock does not start.
inline bool start(Handler handler) {
  if (state.on) return true;
  if (!startCrystal()) return false;
  state.handler = handler;
  NRF_POWER->DCDCEN = 1;  // the board's coil halves what the radio takes
  NRF_RADIO->POWER = 0;   // back to its first settings
  NRF_RADIO->POWER = 1;
  NRF_RADIO->MODE = RADIO_MODE_MODE_Ble_1Mbit << RADIO_MODE_MODE_Pos;
  // A head byte, a length byte, and the content, up to kLongest bytes
  NRF_RADIO->PCNF0 = 8UL << RADIO_PCNF0_LFLEN_Pos | 1UL << RADIO_PCNF0_S0LEN_Pos;
  NRF_RADIO->PCNF1 = kLongest << RADIO_PCNF1_MAXLEN_Pos | 3UL << RADIO_PCNF1_BALEN_Pos | RADIO_PCNF1_WHITEEN_Msk;
  // 8E89BED6 marks every advertising message
  NRF_RADIO->BASE0 = 0x89BED600;
  NRF_RADIO->PREFIX0 = 0x8E;
  NRF_RADIO->RXADDRESSES = 1;
  NRF_RADIO->CRCCNF = RADIO_CRCCNF_LEN_Three << RADIO_CRCCNF_LEN_Pos | RADIO_CRCCNF_SKIPADDR_Skip << RADIO_CRCCNF_SKIPADDR_Pos;
  NRF_RADIO->CRCPOLY = 0x00065B;
  NRF_RADIO->CRCINIT = 0x555555;
  halt();
  NVIC_SetPriority(RADIO_IRQn, 6);
  NVIC_EnableIRQ(RADIO_IRQn);
  state.on = true;
  tune();
  return true;
}

inline void stop() {
  if (!state.on) return;
  state.on = false;
  halt();
  NVIC_DisableIRQ(RADIO_IRQn);
  NRF_RADIO->POWER = 0;
  NRF_POWER->DCDCEN = 0;
  // Leave the clock on while the USB part runs, which needs it too
  if (!NRF_USBD->ENABLE) NRF_CLOCK->TASKS_HFCLKSTOP = 1;
}

// Call this about once a second. It moves to the next of the three channels, so that one busy
// channel can't hide a cap, and starts the clock again when pulling out the USB plug stopped it.
// Returns false if the radio could not go on.
inline bool keepGoing() {
  if (!state.on) return false;
  halt();
  if (!startCrystal()) {
    stop();
    return false;
  }
  state.channel = (state.channel + 1) % 3;
  tune();
  return true;
}

}  // namespace ble

extern "C" void RADIO_IRQHandler(void) {
  if (!NRF_RADIO->EVENTS_END) return;
  NRF_RADIO->EVENTS_END = 0;
  (void)NRF_RADIO->EVENTS_END;  // so that the interrupt is really over
  if (!ble::state.on) return;
  if (NRF_RADIO->CRCSTATUS == 1) {
    ble::state.good++;
    const size_t length = ble::state.packet[1];
    if (length <= ble::kLongest) ble::state.handler(ble::state.packet, length + 2, -static_cast<int8_t>(NRF_RADIO->RSSISAMPLE));
  } else {
    ble::state.damaged++;
  }
  NRF_RADIO->TASKS_START = 1;
}
