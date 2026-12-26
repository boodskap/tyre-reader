// Stands in for the shared sensor_node.h: settings, a battery, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
struct FakeSettings {
  sensorlink::Items<sensorlink::kMaxSettings> product;
  FakeSettings() {
    for (const sensorlink::Item& i : PRODUCT_SETTINGS) product.add(i.code, i.value);
  }
  void change(uint8_t code, int32_t value) { product.change(code, value); }
};
extern FakeSettings settings;
inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
