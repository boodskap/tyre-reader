// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, D6 = 6, PIN_PDM_PWR = 20 };
extern uint32_t fakeMs;
inline uint32_t millis() { return fakeMs; }
void delay(uint32_t ms);
inline void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t pin, uint8_t level);
