// Tyre pressure reader: Seeed XIAO nRF52840 Sense + Wio-SX1262 + a buzzer, in the cab of a vehicle. It
// hears the bought Bluetooth caps on up to six tyres, beeps when one is low, and tells the home receiver
// or a LoRaWAN gateway. Sleeping, LoRa, LoRaWAN and settings are in sensor_node.h, which every sensor
// product shares.
#include "sensor_node.h"

#include "ble_listener.h"
#include "tyre_caps.h"
#include "tyre_watch.h"
#include "wake_up.h"

constexpr uint8_t PIN_BUZZER = D6;
constexpr uint8_t FAULT_AFTER = 3;          // failures in a row, so that one bad moment is no fault
constexpr uint32_t CHECK_EVERY_MS = 60000;  // how often the accelerometer is checked, or tried again

// What a report says besides the numbers
struct News {
  bool low, fault;
  bool operator!=(const News& o) const { return low != o.low || fault != o.fault; }
};
News onItsWay = {}, told = {};
bool everTold = false;

tyres::Tyre tyre[tyres::kMost];
tyres::Reminder reminder[tyres::kMost];
tyres::Motion motion;
tyres::Plan plan;
bool feeling = false;  // the accelerometer runs
bool feelingTried = false;
uint32_t feelingCheckedAt = 0;
uint8_t feelingFailures = 0, listenFailures = 0;
bool listening = false;
uint32_t tendedAt = 0;

// ---------- What the caps say ----------

// The interrupt puts messages from the chosen caps in here, and the program takes them out.
constexpr uint8_t QUEUE = 48;
tyrecap::Reading queue[QUEUE];
volatile uint8_t queueIn = 0, queueOut = 0;
volatile uint32_t chosen[tyres::kMost] = {};

void heardSomething(const uint8_t* packet, size_t size, int8_t) {
  tyrecap::Reading r;
  if (!tyrecap::decode(packet, size, r)) return;
  bool mine = false;
  for (uint8_t i = 0; i < tyres::kMost; i++) mine |= chosen[i] != 0 && chosen[i] == r.number;
  const uint8_t next = (queueIn + 1) % QUEUE;
  if (!mine || next == queueOut) return;  // full: caps repeat themselves
  queue[queueIn] = r;
  queueIn = next;
}

void takeReadings(uint32_t now) {
  const int32_t limit = setting(sensorlink::kLowKpa);
  while (queueOut != queueIn) {
    const tyrecap::Reading r = queue[queueOut];
    queueOut = (queueOut + 1) % QUEUE;
    for (tyres::Tyre& t : tyre) if (t.used() && t.number() == r.number) t.hear(r, limit, now);
  }
}

// ---------- Movement ----------

void feel(uint32_t now) {
  if (!feelingTried || now - feelingCheckedAt >= CHECK_EVERY_MS) {
    feelingTried = true;
    feelingCheckedAt = now;
    if (!feeling || !wakeup::healthy(MOVEMENT_STEPS)) feeling = wakeup::start(MOVEMENT_STEPS);
    if (feeling) feelingFailures = 0;
    else if (feelingFailures < FAULT_AFTER) feelingFailures++;
  }
  bool answers = true;
  const bool moved = feeling && wakeup::moved(answers);
  if (!answers) feeling = false;  // tried again at the next check
  motion.look(moved, now);
}

// Without the accelerometer it listens all the time: that costs battery, but misses nothing.
bool driving() { return motion.driving() || feelingFailures >= FAULT_AFTER; }

// ---------- Buzzer ----------

void sound(uint32_t ms) {
  digitalWrite(PIN_BUZZER, BUZZER_ON);
  delay(ms);
  digitalWrite(PIN_BUZZER, !BUZZER_ON);
  delay(200);
}

// One long beep, and then as many short ones as the tyre's number
void soundTyre(uint8_t number) {
  sound(900);
  for (uint8_t i = 0; i < number; i++) sound(120);
  delay(600);
}

// ---------- Once a second ----------

// Measuring the battery costs charge, so not every second.
bool batteryIsGood() {
  static uint32_t lookedAt = 0;
  static bool looked = false, good = false;
  if (!looked || millis() - lookedAt >= 10000) {
    good = readBatteryMv() >= BATTERY_STOP_MV;
    lookedAt = millis();
    looked = true;
  }
  return good;
}

void tend() {
  const uint32_t now = millis();
  uint32_t passed = now - tendedAt;
  if (passed > tyres::kMinute) passed = tyres::kMinute;
  tendedAt = now;
  const uint8_t codes[tyres::kMost] = {sensorlink::kTagNumber1, sensorlink::kTagNumber2, sensorlink::kTagNumber3,
                                       sensorlink::kTagNumber4, sensorlink::kTagNumber5, sensorlink::kTagNumber6};
  for (uint8_t i = 0; i < tyres::kMost; i++) {
    tyre[i].setNumber(setting(codes[i]));
    chosen[i] = tyre[i].number();
  }
  takeReadings(now);
  for (tyres::Tyre& t : tyre) t.pass(listening && driving() ? passed : 0, now);

  feel(now);
  if (plan.listen(driving(), now) && batteryIsGood()) {
    listening = listening ? ble::keepGoing() : ble::start(heardSomething);
    if (listening) listenFailures = 0;
    else if (listenFailures < FAULT_AFTER) listenFailures++;
  } else if (listening) {
    ble::stop();
    listening = false;
  }

  for (uint8_t i = 0; i < tyres::kMost; i++) {
    if (reminder[i].due(tyre[i].low(), driving(), now) && BUZZER_USED && batteryIsGood()) soundTyre(i + 1);
  }
}

// ---------- What sensor_node.h asks for ----------

News newsNow() {
  News n = {false, feelingFailures >= FAULT_AFTER || listenFailures >= FAULT_AFTER};
  bool any = false;
  for (const tyres::Tyre& t : tyre) {
    any |= t.used();
    n.low |= t.low();
    n.fault |= t.silent();
  }
  if (!any) n.fault = true;  // nobody has said which caps are on this vehicle
  return n;
}

void prepareSensor() {
  digitalWrite(PIN_BUZZER, !BUZZER_ON);
  pinMode(PIN_BUZZER, OUTPUT);
  // The board's microphone is never used, so it stays off.
  pinMode(PIN_PDM_PWR, OUTPUT);
  digitalWrite(PIN_PDM_PWR, LOW);
  if (BUZZER_USED) sound(60);  // the buzzer works
  tendedAt = millis();
}

// Asked every second while the sensor sleeps.
bool reportNow() {
  tend();
  return (!everTold || newsNow() != told) && batteryIsGood();
}

void measure(sensorlink::Report& report, float chipC) {
  tend();
  onItsWay = newsNow();
  bool all = true;
  uint8_t most = 0;  // the highest tyre in use
  int16_t warmest = INT16_MIN;
  for (uint8_t i = 0; i < tyres::kMost; i++) {
    if (!tyre[i].used()) continue;
    most = i + 1;
    all &= tyre[i].known();
    if (tyre[i].known() && tyre[i].tenthsC() > warmest) warmest = tyre[i].tenthsC();
  }
  // "Not low" is only told when every chosen tyre has been heard. The receiver takes the first
  // value as the main one.
  if (onItsWay.low || (most > 0 && all)) report.values.add(sensorlink::kTyreLow, onItsWay.low);
  report.values.add(sensorlink::kSensorFault, onItsWay.fault);
  for (uint8_t i = 0; i < most; i++) {
    if (tyre[i].known()) report.values.add(sensorlink::kTyre1 + i, tyre[i].kpa());
  }
  if (most > 4) {  // a report has room for only twelve values
    if (warmest != INT16_MIN) report.values.add(sensorlink::kWarmest, warmest);
  } else {
    for (uint8_t i = 0; i < most; i++) {
      const int16_t t = tyre[i].tenthsC();
      if (tyre[i].known()) report.values.add(sensorlink::kTyreTemperature1 + i, (t + (t < 0 ? -5 : 5)) / 10);
    }
  }
  // Roughly how warm the reader is, to see whether its place is too hot for the battery
  report.values.add(sensorlink::kTemperature, static_cast<int32_t>(chipC * 10));
}

void reported(bool delivered) {
  if (!delivered) return;
  told = onItsWay;
  everTold = true;
}

void setup() { beginNode(); }
void loop() { runNode(); }
