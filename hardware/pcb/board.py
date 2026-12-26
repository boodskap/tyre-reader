"""Tyre pressure reader board for this reader's own copy of the indoor case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
# The XIAO lies with its USB socket to the left. While the firmware is loaded, the cable's plug lies above the board
# at x -16 to 10, y 62 to 74, so only flat parts may go there.
b = Board("tyre_reader", "Tyre reader board",
          outline=[(-32, 54.7), (-14.7, 54.7), (-14.7, 41.7, .5), (32, 41.7), (32, 76.7), (-32, 76.7)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-12.9, 43.9, 2.2), (-22.0, 62.5, 2.2)],
          texts=[("BUZZER: + ON THE LEFT", -7, 74.6, {"size": 0.8}), ("USB PLUG, FOR THE FIRMWARE", -3, 68, {"size": 1.0})],
          notes=["Pins as in tyre_reader.ino: D6 buzzer (LOW = on). D0 and D7 are free.",
                 "The XIAO must be the Sense version: its movement chip tells when the vehicle drives.",
                 "Runs from the battery pack alone. Don't power it from the vehicle."])
b.core(xiao=(21.2, 67.4), wio=(-0.4, 51.0), rot=90, d0=None, d6="BUZZER", d7=None)
for p in b.parts:
    if p.ref == "U1": p.mpn, p.note, p.value = "Seeed 102010469 (Sense)", "XIAO nRF52840 Sense, with its pins. Not the plain one", "XIAO nRF52840 Sense"
    if p.ref == "U2": p.note, p.value = "Wio-SX1262 for XIAO, face down on two 1x7 pin headers", "Wio-SX1262"
b.battery(plug=(-28.8, 58.4), fet=(17.0, 55.6), res=(21.6, 55.6))
b.radio_caps(c10u=(17.6, 44.0), c100n=(22.4, 44.0))
B = "Buzzer"
b.pnp_switch(2, "BUZZER", "BUZZ+", q=(17.6, 50.0), rb=(22.4, 51.0), rp=(22.4, 48.0), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-29.6, 70.4), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (-16.6, 70.2), 90, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
run(b)
