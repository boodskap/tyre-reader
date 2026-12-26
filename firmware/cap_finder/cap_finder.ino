// Shows the Bluetooth tyre caps near the reader, with the numbers that the settings tag_number_1 to
// tag_number_6 need. Load it first, open the Serial Monitor, and screw on one cap at a time. Then
// load tyre_reader. It needs no LoRa radio and sends nothing.
#include <Adafruit_TinyUSB.h>

#include "ble_listener.h"
#include "tyre_caps.h"

struct Seen {
  tyrecap::Reading reading;
  int8_t dbm;
};
constexpr uint8_t QUEUE = 48;
Seen queue[QUEUE];
volatile uint8_t queueIn = 0, queueOut = 0;

void heardSomething(const uint8_t* packet, size_t size, int8_t dbm) {
  Seen s;
  if (!tyrecap::decode(packet, size, s.reading)) return;
  const uint8_t next = (queueIn + 1) % QUEUE;
  if (next == queueOut) return;
  s.dbm = dbm;
  queue[queueIn] = s;
  queueIn = next;
}

void setup() { Serial.begin(115200); }

void loop() {
  static bool listening = false, welcomed = false;
  static uint32_t tunedAt = 0, saidAt = 0;
  if (!Serial) welcomed = false;
  if (Serial && !welcomed) {
    welcomed = true;
    Serial.println("Listening for tyre caps. Screw one on, or let a little air out of a tyre.");
  }
  if (millis() - tunedAt >= 1000 || !listening) {
    tunedAt = millis();
    listening = listening ? ble::keepGoing() : ble::start(heardSomething);
  }
  while (queueOut != queueIn) {
    const Seen s = queue[queueOut];
    queueOut = (queueOut + 1) % QUEUE;
    Serial.printf("cap %06lX   number for the settings: %lu   %ld kPa   %d C   kind %u   signal %d dBm\n",
                  static_cast<unsigned long>(s.reading.number), static_cast<unsigned long>(s.reading.number),
                  static_cast<long>(s.reading.kpa), s.reading.tenthsC / 10, s.reading.kind, s.dbm);
  }
  if (millis() - saidAt >= 30000) {
    saidAt = millis();
    // Other Bluetooth things show that the listening works even without a cap near
    Serial.printf("(%s, %lu Bluetooth messages heard so far)\n", listening ? "listening" : "the radio did not start",
                  static_cast<unsigned long>(ble::state.good));
  }
  delay(20);
}
