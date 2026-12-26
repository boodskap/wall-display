// Tests what the display says, and draws its pictures into build/*.pgm to be looked at.
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdlib.h>
#include <string>
#include <vector>

#include "../firmware/wall_display/epaper.h"
#include "../firmware/wall_display/kept_home.h"
#include "../firmware/wall_display/picture.h"
#include "../firmware/wall_display/receiver_answer.h"
#include "check.h"

constexpr int64_t NOW = 1798189500;  // Fri 25 Dec 2026, 14:35 in India

std::string answerFile() {
  std::ifstream f("answer.json");
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}
const SensorRow& named(const Home& h, const char* name) {
  for (size_t i = 0; i < h.count; i++) if (!strcmp(h.rows[i].name, name)) return h.rows[i];
  printf("no sensor %s\n", name);
  exit(1);
}
std::string said(const SensorRow& r, bool cutOff = false, bool clockGood = true, int64_t now = NOW) {
  char out[96];
  explain(r, cutOff, now, clockGood, out, sizeof(out));
  return out;
}
std::string value(uint8_t code, double v, const char* unit) {
  char out[14];
  valueText(code, v, unit, out, sizeof(out));
  return out;
}
std::string age(int64_t s) {
  char out[24];
  ageText(s, out, sizeof(out));
  return out;
}

void testReading(const Home& h) {
  CHECK(h.count == 10);
  CHECK(h.askedAt == NOW);
  SAME(named(h, "Roof tank").value, "72 %");
  SAME(named(h, "Roof tank").second, "Volume 724 litres");
  SAME(named(h, "Bedroom").value, "24.6 °C");
  SAME(named(h, "Under the sink").value, "Yes");
  SAME(named(h, "Fridge").limit, "8.0");
  SAME(named(h, "Fridge").second, "Freezer -18.2 °C");
  // A name in Tamil letters becomes the product and the number
  SAME(named(h, "Power 4A28").value, "1384 W");
  // A sensor that left out its main reading must not show another one in its place
  SAME(named(h, "Water meter").value, "");
  SAME(bigText(named(h, "Water meter"), false), "--");
}

void testWords(const Home& h) {
  SAME(said(named(h, "Roof tank")), "4 min old (14:31)");
  SAME(said(named(h, "Roof tank"), false, false), "4 min old");
  SAME(said(named(h, "Under the sink")), "Leak, 2 min old (14:33)");
  SAME(said(named(h, "Fridge")), "Above 8.0, 11 min old (14:24)");
  SAME(said(named(h, "Balcony tomatoes")), "Was 38 %, 5 h old (09:05)");
  SAME(said(named(h, "Front door")), "Battery low, 15 min old (14:20)");
  SAME(said(named(h, "Letterbox")), "Not heard yet");
  SAME(said(named(h, "Water meter")), "No value, 5 min old (14:30)");
  // Cut off from the receiver, nothing looks fresh, whatever it said before
  SAME(said(named(h, "Roof tank"), true), "Was 72 %, 4 min old (14:31)");
  SAME(bigText(named(h, "Roof tank"), true), "OLD");
  SAME(bigText(named(h, "Balcony tomatoes"), false), "SILENT");
  SAME(bigText(named(h, "Letterbox"), false), "SILENT");
  SAME(bigText(named(h, "Under the sink"), false), "ALERT");
  SAME(said(named(h, "Roof tank"), true, true, NOW + 86400), "Was 72 %, 24 h old (Fri 14:31)");
  SAME(said(named(h, "Roof tank"), true, true, NOW + 9 * 86400), "Was 72 %, 9 days old (25 Dec)");
  // An alarm of a sensor that then went silent stays an alarm, and says both
  SensorRow r = named(h, "Under the sink");
  r.silent = true;
  SAME(said(r), "Leak. Silent, 2 min old (14:33)");
  SAME(bigText(r, false), "SILENT");
  CHECK(rankOf(r, false) == kAlarm);

  SAME(age(-5), "1 min");
  SAME(age(59), "1 min");
  SAME(age(7199), "119 min");
  SAME(age(7200), "2 h");
  SAME(age(48 * 3600), "2 days");

  SAME(value(4, -0.5, "°C"), "-0.5 °C");
  SAME(value(7, 4.312, "kg"), "4.312 kg");
  SAME(value(7, 14.212, "kg"), "14.2 kg");
  SAME(value(12, 0.05, "litres/min"), "0.05");  // the unit does not fit
  SAME(value(71, 12.97163, "°"), "12.97163 °");
  SAME(value(200, 3, "x"), "3 x");              // a code from a newer receiver
  SAME(value(14, 0, ""), "Closed");
  SAME(value(16, 1, ""), "Yes");
  CHECK(canDraw("Küche 2 °C"));
  CHECK(!canDraw("समय"));
  CHECK(!canDraw("a\nb"));
}

void testOrder(const Home& h) {
  uint8_t order[MOST_SENSORS];
  putInOrder(h, false, order);
  const char* wanted[] = {"Under the sink", "Balcony tomatoes", "Letterbox", "Fridge", "Water meter", "Front door", "Roof tank", "Kitchen LPG", "Bedroom", "Power 4A28"};
  for (size_t i = 0; i < 10; i++) SAME(h.rows[order[i]].name, wanted[i]);
  CHECK(needAttention(h, false) == 6);
  CHECK(needAttention(h, true) == 10);
  CHECK(pagesFor(0) == 1 && pagesFor(5) == 1 && pagesFor(6) == 2 && pagesFor(64) == 13);
}

void testBadAnswers(const std::string& good) {
  auto h = std::make_unique<Home>();
  h->count = 3;
  h->askedAt = 7;
  // Cut off anywhere, the answer is refused and the old state stays
  for (size_t n = 0; n < good.size() - 3; n += 97) {
    std::istringstream part(good.substr(0, n));
    CHECK(!readAnswer(part, NOW, *h));
  }
  std::istringstream html("<html>Router</html>"), other("{\"a\":1}");
  CHECK(!readAnswer(html, NOW, *h));
  CHECK(!readAnswer(other, NOW, *h));
  CHECK(h->count == 3 && h->askedAt == 7);

  // A sensor about which almost nothing is said does not look fine
  std::istringstream poor("{\"sensors\":[{\"id\":5,\"heard\":true,\"ageS\":10}]}");
  CHECK(readAnswer(poor, NOW, *h));
  CHECK(h->count == 1 && rankOf(h->rows[0], false) == kSilent);
  SAME(h->rows[0].name, "Sensor 0005");

  std::string many = "{\"sensors\":[";
  for (int i = 1; i <= 70; i++) many += std::string(i > 1 ? "," : "") + "{\"id\":" + std::to_string(i) + ",\"name\":\"ääääääääääääääääääää\"}";
  std::istringstream all(many + "]}");
  CHECK(readAnswer(all, NOW, *h));
  CHECK(h->count == MOST_SENSORS);
  CHECK(canDraw(h->rows[0].name) && strlen(h->rows[0].name) == 32);
}

// What stays in memory while the chip sleeps
void testKept(const Home& h) {
  auto kept = std::make_unique<KeptHome>();
  auto back = std::make_unique<Home>();
  const auto same = [&](const Home& a, size_t i, bool second) {
    const SensorRow &x = a.rows[i], &y = back->rows[i];
    SAME(y.name, x.name);
    SAME(y.value, x.value);
    SAME(y.second, second ? x.second : "");
    SAME(y.alarm, x.alarm);
    SAME(y.limit, x.limit);
    CHECK(x.id == y.id && x.product == y.product && x.heard == y.heard && x.silent == y.silent && x.low == y.low && x.high == y.high && x.batteryLow == y.batteryLow && x.heardAt == y.heardAt);
  };
  kept->pack(h);
  kept->unpack(*back);
  CHECK(back->count == h.count && back->askedAt == h.askedAt);
  for (size_t i = 0; i < h.count; i++) same(h, i, true);

  // Before the first answer: empty memory is an empty home
  memset(static_cast<void*>(kept.get()), 0, sizeof(KeptHome));
  kept->unpack(*back);
  CHECK(back->count == 0 && back->askedAt == 0);

  // The longest texts everywhere, but no alarms: all of it fits
  auto full = std::make_unique<Home>();
  memset(static_cast<void*>(full.get()), 0, sizeof(Home));
  full->count = MOST_SENSORS;
  full->askedAt = NOW;
  for (size_t i = 0; i < MOST_SENSORS; i++) {
    SensorRow& r = full->rows[i];
    r.id = 65535 - i;
    r.heard = r.batteryLow = true;
    r.heardAt = NOW - static_cast<int64_t>(i) * 100000;
    memset(r.name, 'n', sizeof(r.name) - 1);
    memset(r.value, 'v', sizeof(r.value) - 1);
    memset(r.second, 's', sizeof(r.second) - 1);
    memset(r.limit, 'l', sizeof(r.limit) - 1);
  }
  kept->pack(*full);
  kept->unpack(*back);
  CHECK(back->count == MOST_SENSORS);
  for (size_t i = 0; i < MOST_SENSORS; i++) same(*full, i, true);

  // An alarm at every sensor but the first: the ones that come first on the screen keep their second value
  for (size_t i = 1; i < MOST_SENSORS; i++) memset(full->rows[i].alarm, 'a', sizeof(full->rows[i].alarm) - 1);
  kept->pack(*full);
  kept->unpack(*back);
  CHECK(back->rows[1].second[0] && !back->rows[0].second[0] && !back->rows[MOST_SENSORS - 1].second[0]);
  for (size_t i = 0; i < MOST_SENSORS; i++) same(*full, i, back->rows[i].second[0]);
}

void testPauses() {
  CHECK(pauseMinutes(30, false, 0) == 30);
  CHECK(pauseMinutes(30, true, 0) == 60);
  CHECK(pauseMinutes(30, false, 6) == 60);
  CHECK(pauseMinutes(240, true, 9) == 480);
}

// Behaves as the controller's data sheet says, as far as the driver needs it.
struct FakeScreen {
  bool there = true, stuck = false;
  bool asleep = false, inReset = false;
  uint32_t busyFor = 0, waited = 0;
  uint8_t now = 0;
  size_t place = 0;
  int refreshes = 0;
  std::vector<uint8_t> values, black = std::vector<uint8_t>(15000), red = black, shown = black;

  void begin() {}
  void reset(bool low) {
    if (inReset && !low) { asleep = false; busyFor = 5; }
    inReset = low;
  }
  void command(uint8_t c) {
    if (asleep || inReset) return;
    CHECK(!there || busyFor == 0 || stuck);  // it hears nothing while it is busy
    now = c;
    values.clear();
    if (c == 0x12) busyFor = 5;
    if (c == 0x20) { CHECK(update == 0xF7); CHECK(black == red); shown = black; refreshes++; busyFor = 4000; }
  }
  void data(const uint8_t* d, size_t n) {
    if (asleep || inReset) return;
    for (size_t i = 0; i < n; i++) {
      if (now == 0x24 || now == 0x26) {
        CHECK(place < 15000);
        if (place < 15000) (now == 0x24 ? black : red)[place++] = d[i];
        continue;
      }
      values.push_back(d[i]);
    }
    if (now == 0x4F) { CHECK(values == std::vector<uint8_t>({0, 0})); place = 0; }
    if (now == 0x01) CHECK(values[0] + values[1] * 256 == 299);
    if (now == 0x44) CHECK(values == std::vector<uint8_t>({0, 49}));
    if (now == 0x45) CHECK(values[2] + values[3] * 256 == 299);
    if (now == 0x22) update = values[0];
    if (now == 0x10) asleep = true;
  }
  bool busy() { return there && (stuck || busyFor > 0); }
  void wait(uint32_t ms) { waited += ms; busyFor = busyFor > ms ? busyFor - ms : 0; }
  uint8_t update = 0;
};

void testScreen() {
  std::vector<uint8_t> image(15000);
  for (size_t i = 0; i < image.size(); i++) image[i] = static_cast<uint8_t>(i * 7 + i / 50);
  FakeScreen fake;
  EPaper<FakeScreen> screen(fake);
  CHECK(screen.show(image.data()));
  CHECK(fake.shown == image && fake.asleep && fake.refreshes == 1);
  image[0] ^= 0xFF;
  CHECK(screen.show(image.data()));  // wakes it again
  CHECK(fake.shown == image && fake.asleep && fake.refreshes == 2);
  // No screen, or one that hangs, is noticed and does not hold the display up
  FakeScreen none;
  none.there = false;
  CHECK(!EPaper<FakeScreen>(none).show(image.data()) && none.waited < 2000);
  FakeScreen hangs;
  hangs.stuck = true;
  CHECK(!EPaper<FakeScreen>(hangs).show(image.data()) && hangs.waited < 25000);
}

Adafruit_GFX paper;
Picture<Adafruit_GFX> picture(paper, 0, 1);

void drawAll(const Home& h) {
  picture.begin();
  View v;
  v.home = &h;
  v.now = NOW;
  v.clockGood = true;
  v.nextInMinutes = 30;
  v.batteryMv = 3900;
  v.wifi = "Home";
  v.address = "192.168.1.50";
  const auto save = [](const char* name) { paper.save(std::string("build/") + name + ".pgm"); };
  picture.sensors(v); save("page_1");
  v.page = 1; picture.sensors(v); save("page_2");
  v.page = 0; v.trouble = Trouble::kNoAnswer; v.now += 3600; picture.sensors(v); save("no_receiver");
  v.trouble = Trouble::kNone; v.now = NOW; v.clockGood = false; v.batteryMv = 3550; v.batteryLow = true; picture.sensors(v); save("no_clock");
  Home fine = h;
  fine.count = 3;
  v.clockGood = true; v.batteryMv = 0; v.batteryLow = false; v.home = &fine; picture.sensors(v); save("all_fine");
  fine.count = 0; picture.sensors(v); save("no_sensors");
  v.trouble = Trouble::kNoWifi; picture.sensors(v); save("no_wifi");
  picture.setup("WallDisplay", "wm8wmwm7wm", "192.168.4.1"); save("setup");
  picture.batteryEmpty("Stopped on 25 Dec at 14:35."); save("battery_empty");
  // The widest text that can come up
  Home wide = h;
  for (size_t i = 0; i < 5; i++) {
    strcpy(wide.rows[i].name, "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
    strcpy(wide.rows[i].value, "WWWWWWWWWWWWW");
    strcpy(wide.rows[i].second, "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
  }
  v.home = &wide; v.trouble = Trouble::kNone; picture.sensors(v); save("wide");
  CHECK(paper.outside == 0);
}

int main() {
  setenv("TZ", "IST-5:30", 1);
  tzset();
  const std::string answer = answerFile();
  auto h = std::make_unique<Home>();
  std::istringstream in(answer);
  CHECK(readAnswer(in, NOW, *h));
  testReading(*h);
  testWords(*h);
  testOrder(*h);
  testBadAnswers(answer);
  testKept(*h);
  testPauses();
  testScreen();
  drawAll(*h);
  CHECK(sizeof(KeptHome) < 7100);  // it must fit into the 8 kB that stay on while the chip sleeps
  printf(failures ? "%d checks failed\n" : "The display's tests passed. Its pictures are in tests/build.\n", failures);
  return failures != 0;
}
