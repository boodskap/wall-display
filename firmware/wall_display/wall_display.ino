// Wall display: Seeed XIAO ESP32C3 + 4.2 inch e-paper, 400 x 300, black and white.
//
// It sleeps, wakes every half hour or at a press of the button, asks the home receiver for all
// readings over Wi-Fi, draws them and sleeps again. The picture needs no power to stay.
//
// That is also its danger: a dead display goes on showing its last picture. So every picture says
// until when it is valid, every reading says how old it is, and old readings are never shown large.
//
// home_view.h decides what is said, picture.h draws it, receiver_answer.h reads the receiver's
// answer, epaper.h drives the screen, setup_page.h is the page for the phone. All of them but the
// last are tested on a computer.
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_sntp.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "epaper.h"
#include "home_view.h"
#include "kept_home.h"
#include "picture.h"
#include "receiver_answer.h"
#include "screen_wires.h"
#include "setup_page.h"

GFXcanvas1 paper(400, 300);  // the picture in memory, 15 kB
Picture<GFXcanvas1> picture(paper, 0, 1);
Settings settings;
Home home;  // what the receiver said last

// Stays in memory while the chip sleeps, but not when the battery pack is taken out.
constexpr uint32_t KEPT_MARK = 0x57445332;
struct Kept {
  uint32_t mark;
  KeptHome home;
  int64_t clockSetAt;       // when the internet last gave the time, 0 for never
  uint32_t clockMisses;     // updates since then that wanted the time
  uint32_t failuresInARow;
  uint32_t page;
  uint8_t wifiPlace[6];     // the access point that worked last, which saves a search
  int32_t wifiChannel;      // 0 for none
  bool showsEmpty;          // the screen says that the battery is empty
};
RTC_DATA_ATTR Kept kept;

// Said here already, because the Arduino IDE leaves out the "noreturn" when it declares all functions.
[[noreturn]] void sleepFor(uint32_t minutes);

int64_t secondsNow() { return static_cast<int64_t>(time(nullptr)); }
bool clockGood() { return kept.clockSetAt > 0 && secondsNow() - kept.clockSetAt < CLOCK_GOOD_FOR_S; }

// ---------- Battery ----------

uint16_t readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  const uint32_t mv = sum / 8;  // the two equal resistors halve it
  // The chip could not run from less, so there is no pack and the power comes from USB.
  return mv < BATTERY_NONE_MV ? 0 : static_cast<uint16_t>(mv);
}

// ---------- Sleep ----------

[[noreturn]] void sleepFor(uint32_t minutes) {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  // A button that is still held would wake the chip at once.
  for (int i = 0; i < 1000 && digitalRead(PIN_BUTTON) == LOW; i++) delay(10);
  gpio_set_direction(static_cast<gpio_num_t>(PIN_BUTTON), GPIO_MODE_INPUT);
  gpio_pullup_en(static_cast<gpio_num_t>(PIN_BUTTON));
  gpio_pulldown_dis(static_cast<gpio_num_t>(PIN_BUTTON));
  // With a button that is stuck, only the timer ends the sleep.
  if (digitalRead(PIN_BUTTON) == HIGH) {
#if ESP_IDF_VERSION_MAJOR >= 6  // the ESP32 package from version 4 on
    esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PIN_BUTTON, ESP_GPIO_WAKEUP_GPIO_LOW);
#else
    esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_BUTTON, ESP_GPIO_WAKEUP_GPIO_LOW);
#endif
  }
  if (minutes) esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(minutes) * 60000000ULL);
  // Keeps the screen's controller asleep too: a floating reset pin could wake it.
  for (const int pin : {PIN_SCREEN_RESET, PIN_SCREEN_CS}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
    gpio_hold_en(static_cast<gpio_num_t>(pin));
  }
  gpio_deep_sleep_hold_en();
  esp_deep_sleep_start();
  while (true) {}
}

// ---------- Screen ----------

template <typename Draw>
void show(Draw draw) {
  picture.begin();
  draw();
  ScreenWires wires;
  EPaper<ScreenWires> screen(wires);
  // Once more if it failed. After that the old picture stays, and it says until when it was valid.
  for (int attempt = 0; attempt < 2 && !screen.show(paper.getBuffer()); attempt++) {}
}

// ---------- Asking the receiver ----------

bool joinWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  // First straight to the access point that worked the last time, and then with a search.
  for (int attempt = kept.wifiChannel ? 0 : 1; attempt < 2; attempt++) {
    if (attempt == 0) WiFi.begin(settings.wifi.c_str(), settings.password.c_str(), kept.wifiChannel, kept.wifiPlace);
    else WiFi.begin(settings.wifi.c_str(), settings.password.c_str());
    const uint32_t start = millis(), wait = attempt == 0 ? WIFI_WAIT_MS / 3 : WIFI_WAIT_MS;
    while (WiFi.status() != WL_CONNECTED && millis() - start < wait) delay(20);
    if (WiFi.status() == WL_CONNECTED) {
      memcpy(kept.wifiPlace, WiFi.BSSID(), sizeof(kept.wifiPlace));
      kept.wifiChannel = WiFi.channel();
      return true;
    }
    kept.wifiChannel = 0;
    WiFi.disconnect();
    delay(100);
  }
  return false;
}

// Ages are differences on the display's own clock. When that is set, the times that are kept move too.
volatile bool clockWasSet = false;
void setClock() {
  if (kept.clockSetAt && secondsNow() - kept.clockSetAt < CLOCK_REFRESH_S) return;
  // Without the internet, waiting each time would only cost battery.
  if (kept.clockMisses++ % 8 != 0) return;
  const int64_t before = secondsNow();
  const uint32_t beforeMs = millis();
  sntp_set_time_sync_notification_cb([](struct timeval*) { clockWasSet = true; });
  configTzTime(settings.zone.c_str(), "pool.ntp.org", "time.google.com");
  while (!clockWasSet && millis() - beforeMs < CLOCK_WAIT_MS) delay(10);
  esp_sntp_stop();  // the clock must not jump while ages are worked out
  if (!clockWasSet) return;
  kept.clockMisses = 0;
  const int64_t shift = secondsNow() - (before + (millis() - beforeMs) / 1000);
  for (size_t i = 0; i < home.count; i++) home.rows[i].heardAt += shift;
  if (home.askedAt) home.askedAt += shift;
  kept.home.pack(home);
  kept.clockSetAt = secondsNow();
}

Trouble askReceiver() {
  if (!joinWifi()) return Trouble::kNoWifi;
  setClock();
  Trouble trouble = Trouble::kNoAnswer;
  static Home fresh;  // too large for the stack
  for (int attempt = 0; attempt < 2 && trouble != Trouble::kNone; attempt++) {
    if (attempt) delay(1500);
    WiFiClient client;
    HTTPClient http;
    http.useHTTP10(true);  // otherwise the answer comes in chunks, with their sizes in between
    http.setConnectTimeout(ANSWER_WAIT_MS);
    http.setTimeout(ANSWER_WAIT_MS);
    if (!http.begin(client, "http://" + settings.address + "/api/sensors")) continue;
    const int code = http.GET();
    if (code == 200) {
      trouble = readAnswer(http.getStream(), secondsNow(), fresh) ? Trouble::kNone : Trouble::kStrangeAnswer;
    } else {
      trouble = code > 0 ? Trouble::kStrangeAnswer : Trouble::kNoAnswer;
    }
    http.end();
  }
  if (trouble == Trouble::kNone) {
    home = fresh;
    kept.home.pack(home);
  }
  return trouble;
}

// ---------- Set-up ----------

void setUp() {
  static SetupPage page;
  if (!page.begin(settings)) {
    show([] { picture.message("Wi-Fi fault", "The set-up page could not start.", "Press the button to try again."); });
    sleepFor(0);
  }
  show([] { picture.setup(SetupPage::kWifiName, page.password().c_str(), page.address().c_str()); });
  const uint32_t start = millis();
  while (millis() - start < SETUP_MS) {
    esp_task_wdt_reset();
    if (page.work()) {
      delay(500);  // let the answer leave first
      kept.mark = 0;  // the readings may be another receiver's
      ESP.restart();
    }
    delay(2);
  }
  if (settings.ready()) ESP.restart();
  show([] { picture.message("Not set up yet", "Press the button to start."); });
  sleepFor(0);
}

// ---------- One round ----------

void setup() {
  // If anything hangs, the chip starts again.
  const esp_task_wdt_config_t watchdog = {.timeout_ms = MOST_AWAKE_MS, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&watchdog) != ESP_OK) esp_task_wdt_init(&watchdog);
  esp_task_wdt_add(nullptr);

  gpio_deep_sleep_hold_dis();
  for (const int pin : {PIN_SCREEN_RESET, PIN_SCREEN_CS}) gpio_hold_dis(static_cast<gpio_num_t>(pin));

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  if (kept.mark != KEPT_MARK) {
    memset(&kept, 0, sizeof(kept));
    kept.mark = KEPT_MARK;
  }
  kept.home.unpack(home);
  // After a fault, rest first. A fault that comes back each time would empty the battery in a day.
  // The old picture stays meanwhile, and it says until when it was valid.
  const esp_reset_reason_t reason = esp_reset_reason();
  if (reason == ESP_RST_PANIC || reason == ESP_RST_TASK_WDT || reason == ESP_RST_INT_WDT || reason == ESP_RST_WDT || reason == ESP_RST_BROWNOUT) sleepFor(FIRST_MINUTES);

  loadSettings(settings);
  setenv("TZ", settings.zone.c_str(), 1);
  tzset();

  const bool byButton = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
  const uint16_t batteryMv = readBatteryMv();  // before Wi-Fi, which pulls the voltage down
  if (batteryMv && batteryMv < BATTERY_EMPTY_MV) {
    if (!kept.showsEmpty || byButton) {
      char since[40] = "";
      const time_t now = time(nullptr);
      struct tm t;
      localtime_r(&now, &t);
      if (clockGood()) strftime(since, sizeof(since), "Stopped on %d %b at %H:%M.", &t);
      show([&] { picture.batteryEmpty(since); });
      kept.showsEmpty = true;
    }
    sleepFor(60);  // looks again in an hour, in case the pack is charged in its place
  }
  kept.showsEmpty = false;

  const uint32_t pressedAt = millis();
  while (digitalRead(PIN_BUTTON) == LOW && millis() - pressedAt < HOLD_FOR_SETUP_MS) delay(10);
  if (!settings.ready() || digitalRead(PIN_BUTTON) == LOW) setUp();

  kept.page = byButton ? (kept.page + 1) % pagesFor(home.count) : 0;
  const Trouble trouble = askReceiver();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);  // the screen takes seconds, and needs no Wi-Fi
  if (trouble == Trouble::kNone) kept.failuresInARow = 0;
  else kept.failuresInARow++;

  View v;
  v.home = &home;
  v.page = kept.page;
  v.now = secondsNow();
  v.clockGood = clockGood();
  v.trouble = trouble;
  v.batteryMv = batteryMv;
  v.batteryLow = batteryMv && batteryMv < BATTERY_LOW_MV;
  v.nextInMinutes = pauseMinutes(settings.minutes, v.batteryLow, kept.failuresInARow);
  v.wifi = settings.wifi.c_str();
  v.address = settings.address.c_str();
  show([&] { picture.sensors(v); });
  sleepFor(v.nextInMinutes);
}

void loop() {}
