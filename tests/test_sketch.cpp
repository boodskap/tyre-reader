// Runs the sketch itself against a pretend vehicle with pretend caps. Runs on a computer: tests/run.sh
#include <cstdio>
#include <vector>

#include "tyre_reader.ino"

static int failures_ = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures_++; } } while (0)

uint32_t fakeMs = 0xFFFFF000;  // so that the clock starts again from 0 during the test
uint16_t fakeBatteryMv = 4000;
FakeSettings settings;
bool fakeMoved = false, fakeFeels = true, fakeRadioStarts = true;

typedef std::vector<uint8_t> Bytes;
static Bytes hex(const char* text) {
  Bytes b;
  unsigned v;
  for (; *text; text += 2) {
    std::sscanf(text, "%2x", &v);
    b.push_back(v);
  }
  return b;
}
// Head, address (written the usual way round) and fields, as they arrive by radio
static Bytes message(const char* address, const Bytes& fields, uint8_t type = 0) {
  Bytes b = {type, static_cast<uint8_t>(6 + fields.size())};
  const Bytes a = hex(address);
  b.insert(b.end(), a.rbegin(), a.rend());
  b.insert(b.end(), fields.begin(), fields.end());
  return b;
}
static Bytes field(uint8_t type, const Bytes& content) {
  Bytes b = {static_cast<uint8_t>(content.size() + 1), type};
  b.insert(b.end(), content.begin(), content.end());
  return b;
}
static Bytes capOfKind1(uint32_t number, int32_t pa, int32_t hundredthsC) {
  char address[13], data[40];
  std::snprintf(address, sizeof(address), "80EACA%06X", static_cast<unsigned>(number));
  std::snprintf(data, sizeof(data), "0001%s", address);
  Bytes d = hex(data);
  for (int i = 0; i < 4; i++) d.push_back(static_cast<uint32_t>(pa) >> 8 * i);
  for (int i = 0; i < 4; i++) d.push_back(static_cast<uint32_t>(hundredthsC) >> 8 * i);
  d.push_back(91);
  d.push_back(pa == 0);
  return message(address, field(0xFF, d));
}
static bool decodes(const Bytes& b, tyrecap::Reading& r) { return tyrecap::decode(b.data(), b.size(), r); }

static void testDecoding() {
  tyrecap::Reading r;
  // The recording in ra6070's description
  CHECK(decodes(message("80EACA108A78", field(0xFF, hex("000180EACA108A78E36D0000E60A00005B00"))), r));
  CHECK(r.number == 0x108A78 && r.kpa == 28 && r.tenthsC == 279 && r.kind == 1);
  // Two of ricallinson's recordings, one with a slightly low pressure flag
  CHECK(decodes(message("81EACA200204", field(0xFF, hex("000181eaca2002048acc0000740300006400"))), r) && r.kpa == 52 && r.tenthsC == 88);
  CHECK(decodes(message("82EACA3002ED", field(0xFF, hex("000182eaca3002ed549000001f0300005e01")), 4), r) && r.kpa == 37 && r.number == 0x3002ED);
  // Below zero degrees, a truck's pressure, and a cap in the open air
  CHECK(decodes(capOfKind1(0x123456, 830000, -1250), r) && r.kpa == 830 && r.tenthsC == -125);
  CHECK(decodes(capOfKind1(0x123456, -900, 2500), r) && r.kpa == 0);
  // andi38's recording: 26.1 psi with the air's own, so about 11.4 psi or 79 kPa
  const Bytes br = hex("0303a5270308425208ff281d130105a376");
  CHECK(decodes(message("AC1585C0FFEE", br), r));
  CHECK(r.number == 0xC0FFEE && r.kind == 2 && r.kpa == 79 && r.tenthsC == 190);

  // Things that are no caps
  CHECK(!decodes(message("80EACA108A79", field(0xFF, hex("000180EACA108A78E36D0000E60A00005B00"))), r));  // another address
  CHECK(!decodes(message("AC1585C0FFEE", field(0xFF, hex("281d130105a376"))), r));  // without the service number
  CHECK(!decodes(capOfKind1(0x123456, 90000000, 2500), r) && !decodes(capOfKind1(0x123456, 200000, 90000), r));
  CHECK(!decodes(message("80EACA108A78", field(0xFF, hex("4C00021500"))), r));
  CHECK(!decodes(message("80EACA108A78", {}), r) && !decodes({}, r));
  CHECK(!decodes(message("80EACA108A78", hex("1fff00")), r));  // a field longer than the message
  Bytes request = capOfKind1(0x123456, 200000, 2500);
  request[0] = 3;
  CHECK(!decodes(request, r));
  // Any damage or shortening must not read outside the message
  uint32_t dice = 1;
  for (int i = 0; i < 200000; i++) {
    Bytes b = i % 2 ? capOfKind1(0x123456, 200000, 2500) : message("AC1585C0FFEE", br);
    for (int k = 0; k < 3; k++) {
      dice = dice * 1664525 + 1013904223;
      b[(dice >> 8) % b.size()] = dice >> 24;
    }
    b.resize((dice >> 4) % (b.size() + 1));
    const Bytes exact(b);
    if (decodes(exact, r)) CHECK(r.kpa >= 0 && r.kpa <= 1600);
  }
}

// ---------- The vehicle ----------

struct Cap {
  uint32_t number;
  int32_t kpa;
  int32_t celsius;
  bool works;
};
static std::vector<Cap> caps;
static bool engine = false;
static int longBeeps = 0, shortBeeps = 0;
static uint32_t beepFrom = 0, listenedS = 0;
static bool buzzing = false;
static bool receiverThere = true;
static int early = 0;
static sensorlink::Report last;

void delay(uint32_t ms) { fakeMs += ms; }
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin != D6) return;
  const bool on = level == BUZZER_ON;
  if (on && !buzzing) beepFrom = fakeMs;
  if (!on && buzzing) (fakeMs - beepFrom > 500 ? longBeeps : shortBeeps)++;
  buzzing = on;
}
static void speak() {
  for (const Cap& c : caps) {
    if (!c.works) continue;
    const Bytes m = capOfKind1(c.number, c.kpa * 1000, c.celsius * 100);
    for (int i = 0; i < 3; i++) ble::hear(m.data(), m.size());
  }
}
static void round() {
  sensorlink::Report r;
  measure(r, 31.4f);
  CHECK(!buzzing && r.values.count <= sensorlink::kMaxValues);
  reported(receiverThere);
  last = r;
}
static void pass(uint32_t seconds) {
  for (uint32_t i = 0; i < seconds; i++) {
    fakeMoved = engine;
    if (i % 60 == 30) speak();
    // Somebody else's cap, and more messages than the queue holds
    for (int k = 0; k < 40; k++) {
      const Bytes m = capOfKind1(0x999999, 10000, 2500);
      ble::hear(m.data(), m.size());
    }
    if (reportNow()) {
      early++;
      round();
    }
    listenedS += ble::on;
    delay(1000);
  }
}
static bool has(uint8_t code) { return last.values.find(code) != nullptr; }
static int32_t value(uint8_t code) { return last.values.get(code, -9999); }

int main() {
  using namespace sensorlink;
  testDecoding();
  CHECK(sizeof(PRODUCT_SETTINGS) / sizeof(PRODUCT_SETTINGS[0]) <= kMaxSettings);

  // New, with no caps chosen: it must not look as if all were well
  setup();
  CHECK(shortBeeps == 1);
  pass(5);
  CHECK(early == 1 && value(kSensorFault) == 1 && !has(kTyreLow) && !has(kTyre1) && value(kTemperature) == 314);

  // Four caps
  caps = {{0x108A78, 230, 35, true}, {0x2002AA, 228, 36, true}, {0x3002ED, 215, 33, true}, {0x400176, 216, -4, true}};
  for (int i = 0; i < 4; i++) settings.change(kTagNumber1 + i, caps[i].number);
  engine = true;
  pass(120);
  round();
  CHECK(value(kSensorFault) == 0 && value(kTyreLow) == 0 && last.values.list[0].code == kTyreLow);
  CHECK(value(kTyre1) == 230 && value(kTyre2) == 228 && value(kTyre3) == 215 && value(kTyre4) == 216);
  CHECK(value(kTyreTemperature1) == 35 && value(kTyreTemperature4) == -4 && !has(kTyre5) && !has(kWarmest));
  CHECK(last.values.count == 11);

  // Tyre 3 loses air: told once, with one long beep and three short ones, and twice again
  early = longBeeps = shortBeeps = 0;
  caps[2].kpa = 150;
  pass(120);
  CHECK(early == 1 && value(kTyreLow) == 1 && value(kTyre3) == 150 && longBeeps == 1 && shortBeeps == 3);
  pass(3600);
  CHECK(early == 1 && longBeeps == 3 && shortBeeps == 9);
  // A little above the limit is not enough
  caps[2].kpa = 185;
  pass(120);
  CHECK(early == 1);
  caps[2].kpa = 215;
  pass(120);
  CHECK(early == 2 && value(kTyreLow) == 0);

  // One wrong message is no low tyre
  engine = true;
  {
    const Bytes m = capOfKind1(0x108A78, 20000, 3000);
    ble::hear(m.data(), m.size());
  }
  pass(1);
  CHECK(early == 2);
  pass(120);
  CHECK(early == 2 && longBeeps == 3);

  // A cap falls silent while driving: a fault after half an hour, and its old number is not told
  caps[1].works = false;
  pass(25 * 60);
  CHECK(early == 2);
  pass(10 * 60);
  CHECK(early == 3 && value(kSensorFault) == 1 && !has(kTyre2) && !has(kTyreLow) && value(kTyre1) == 230);
  caps[1].works = true;
  pass(120);
  CHECK(early == 4 && value(kSensorFault) == 0 && value(kTyre2) == 228);

  // Parked: it listens for a quarter of an hour, and then ten minutes every four hours
  engine = false;
  listenedS = 0;
  pass(3600);
  CHECK(listenedS >= 14 * 60 && listenedS <= 16 * 60);
  listenedS = 0;
  pass(24 * 3600);
  CHECK(listenedS >= 50 * 60 && listenedS <= 65 * 60 && early == 4);
  // A tyre gone flat in the night is found then
  caps[0].kpa = 40;
  longBeeps = 0;
  pass(5 * 3600);
  CHECK(early == 5 && value(kTyreLow) == 1 && longBeeps == 1);
  // The caps sleep while parked: silence is no fault, old numbers go, and the low tyre stays told
  for (Cap& c : caps) c.works = false;
  pass(13 * 3600);
  round();
  CHECK(value(kSensorFault) == 0 && value(kTyreLow) == 1 && !has(kTyre1) && !has(kTyre3));
  // A slammed door does not wake it for long
  listenedS = 0;
  engine = true;
  pass(2);
  engine = false;
  pass(600);
  CHECK(listenedS <= 600);
  for (Cap& c : caps) c.works = true;
  caps[0].kpa = 230;
  engine = true;
  pass(180);
  round();
  CHECK(value(kTyreLow) == 0);

  // The receiver is out of reach: the news waits
  receiverThere = false;
  early = 0;
  caps[3].kpa = 100;
  pass(120);
  CHECK(early > 1);
  receiverThere = true;
  pass(2);
  early = 0;
  pass(600);
  CHECK(early == 0 && value(kTyreLow) == 1);
  caps[3].kpa = 216;
  pass(120);

  // Six tyres of a truck, with another limit: one temperature, and never more than twelve values
  caps.push_back({0x500001, 790, 51, true});
  caps.push_back({0x500002, 800, 47, true});
  for (int i = 0; i < 4; i++) caps[i].kpa = 800;
  settings.change(kTagNumber5, 0x500001);
  settings.change(kTagNumber6, 0x500002);
  settings.change(kLowKpa, 700);
  pass(180);
  round();
  CHECK(value(kTyreLow) == 0 && value(kTyre5) == 790 && value(kTyre6) == 800 && value(kWarmest) == 510 && !has(kTyreTemperature1));
  CHECK(last.values.count == 10);

  // The accelerometer fails: a fault, and it goes on listening all the time
  engine = false;
  fakeFeels = false;
  pass(20 * 60);
  listenedS = 0;
  pass(3600);
  CHECK(value(kSensorFault) == 1 && listenedS == 3600);
  fakeFeels = true;
  pass(120);
  CHECK(value(kSensorFault) == 0);
  // The Bluetooth radio fails
  engine = true;
  fakeRadioStarts = false;
  pass(20);
  CHECK(value(kSensorFault) == 1);
  fakeRadioStarts = true;
  pass(20);
  CHECK(value(kSensorFault) == 0);
  // An empty battery: no listening and no beeps
  fakeBatteryMv = 3200;
  caps[0].kpa = 0;
  longBeeps = 0;
  listenedS = 0;
  pass(600);
  CHECK(listenedS <= 10 && longBeeps == 0);

  std::printf(failures_ ? "%d checks FAILED\n" : "All checks passed\n", failures_);
  return failures_ != 0;
}
