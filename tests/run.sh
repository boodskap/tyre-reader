#!/bin/sh
# Checks that need no hardware. Needs g++.
# The LoRa messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
# Both sketches have their own copy, because the Arduino IDE wants every file in the sketch's folder
cmp firmware/tyre_reader/tyre_caps.h firmware/cap_finder/tyre_caps.h
cmp firmware/tyre_reader/ble_listener.h firmware/cap_finder/ble_listener.h
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board, sensor_node.h, the accelerometer and the Bluetooth radio
cp firmware/tyre_reader/*.ino firmware/tyre_reader/*.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -fsanitize=address,undefined -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
