// What the display knows and what it says about it: which sensors need attention, how old each
// reading is, and in which order they come. No Arduino code, so it is tested on a computer.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "sensor_link.h"

constexpr size_t MOST_SENSORS = 32;  // as many as the receiver keeps
constexpr size_t ROWS = 5;           // on one page

// One sensor, as small as it can be: 32 of them have to stay in memory while the chip sleeps.
struct SensorRow {
  uint16_t id;
  uint16_t product;
  char name[33];
  char value[14];    // "72 %", or "" if the sensor could not measure it
  char second[32];   // "Humidity 61 %"
  char alarm[36];    // "Leak", or ""
  char limit[12];    // the limit that was passed
  bool heard;        // since the receiver started
  bool silent;       // the receiver has missed several reports in a row
  bool low, high, batteryLow;
  int64_t heardAt;   // on the display's own clock
};

struct Home {
  uint32_t count;
  int64_t askedAt;   // when the receiver last answered, 0 for never
  SensorRow rows[MOST_SENSORS];
};

enum class Trouble : uint8_t { kNone, kNoWifi, kNoAnswer, kStrangeAnswer };

// Smaller numbers come first on the screen.
enum Rank : uint8_t { kAlarm, kSilent, kOutOfLimits, kNoReading, kSensorBattery, kFine };

inline Rank rankOf(const SensorRow& r, bool cutOff) {
  if (r.alarm[0]) return kAlarm;
  if (!r.heard || r.silent || cutOff) return kSilent;
  if (r.low || r.high) return kOutOfLimits;
  if (!r.value[0]) return kNoReading;
  return r.batteryLow ? kSensorBattery : kFine;
}

// Fills order[] with the places of the sensors, the ones that need attention first. Equals stay in
// the receiver's order, so that people find a sensor where it was the last time.
inline void putInOrder(const Home& home, bool cutOff, uint8_t order[MOST_SENSORS]) {
  size_t n = 0;
  for (uint8_t rank = kAlarm; rank <= kFine; rank++) {
    for (size_t i = 0; i < home.count; i++) if (rankOf(home.rows[i], cutOff) == rank) order[n++] = i;
  }
}

inline size_t needAttention(const Home& home, bool cutOff) {
  size_t n = 0;
  for (size_t i = 0; i < home.count; i++) n += rankOf(home.rows[i], cutOff) != kFine;
  return n;
}

inline size_t pagesFor(size_t sensors) { return sensors ? (sensors + ROWS - 1) / ROWS : 1; }

// ---------- Words ----------

// "4 min", "5 h", "3 days". Rounded down, except that less than a minute is "1 min".
inline void ageText(int64_t seconds, char* out, size_t size) {
  if (seconds < 0) seconds = 0;
  const long long minutes = seconds / 60;
  if (minutes < 1) snprintf(out, size, "1 min");
  else if (minutes < 120) snprintf(out, size, "%lld min", minutes);
  else if (minutes < 48 * 60) snprintf(out, size, "%lld h", minutes / 60);
  else snprintf(out, size, "%lld days", minutes / 1440);
}

// "14:31" today, "Fri 14:31" within a week, "25 Dec" before that. It uses the time zone that was set.
inline void clockText(int64_t when, int64_t now, char* out, size_t size) {
  const time_t w = static_cast<time_t>(when), n = static_cast<time_t>(now);
  struct tm a, b;
  localtime_r(&w, &a);
  localtime_r(&n, &b);
  const bool sameDay = a.tm_year == b.tm_year && a.tm_yday == b.tm_yday;
  strftime(out, size, sameDay ? "%H:%M" : now - when < 6 * 86400 ? "%a %H:%M" : "%d %b", &a);
}

// The line under a sensor's name. It always says how old the reading is.
inline void explain(const SensorRow& r, bool cutOff, int64_t now, bool clockGood, char* out, size_t size) {
  if (!r.heard) {
    snprintf(out, size, "Not heard yet");
    return;
  }
  char age[24], at[24] = "", when[48];
  ageText(now - r.heardAt, age, sizeof(age));
  if (clockGood) clockText(r.heardAt, now, at, sizeof(at));
  snprintf(when, sizeof(when), clockGood ? "%s old (%s)" : "%s old", age, at);
  const bool old = r.silent || cutOff;
  if (r.alarm[0]) snprintf(out, size, r.silent ? "%s. Silent, %s" : "%s, %s", r.alarm, when);
  else if (old) snprintf(out, size, r.value[0] ? "Was %s, %s" : "%s%s", r.value, when);
  else if (r.low || r.high) snprintf(out, size, "%s %s, %s", r.low ? "Below" : "Above", r.limit, when);
  else if (!r.value[0]) snprintf(out, size, "No value, %s", when);
  else if (r.batteryLow) snprintf(out, size, "Battery low, %s", when);
  else snprintf(out, size, "%s", when);
}

// The large word at the right. An old value never stands there, so nobody takes it for a new one.
inline const char* bigText(const SensorRow& r, bool cutOff) {
  if (cutOff) return "OLD";
  if (!r.heard || r.silent) return "SILENT";
  if (r.alarm[0] && (!r.value[0] || !strcmp(r.value, "Yes"))) return "ALERT";
  return r.value[0] ? r.value : "--";
}

// ---------- Values ----------

// "72 %", "21.5 °C", "Yes". The unit comes from the receiver, which may be newer than the display.
inline void valueText(uint8_t code, double value, const char* unit, char* out, size_t size) {
  const sensorlink::ValueKind* k = sensorlink::valueKind(code);
  if (k && k->yesNo) {
    if (code == sensorlink::kOpen) snprintf(out, size, value != 0 ? "Open" : "Closed");
    else snprintf(out, size, value != 0 ? "Yes" : "No");
    return;
  }
  int decimals = k ? k->decimals : 0;
  if (!k && value != floor(value)) decimals = 2;
  // Nobody reads the tenth of a percent, or grams of a full cylinder, across a room.
  if (!strcmp(unit, "%") || fabs(value) >= 1000) decimals = 0;
  else if (decimals > 1 && fabs(value) >= 10 && decimals < 4) decimals = 1;
  int used = snprintf(out, size, "%.*f%s%s", decimals, value, unit[0] ? " " : "", unit);
  // A unit that does not fit is left out whole. Half a unit could be read as another one.
  if (used >= static_cast<int>(size)) used = snprintf(out, size, "%.*f", decimals, value);
  if (used >= static_cast<int>(size)) snprintf(out, size, "?");
}

// The fonts have the letters of western European languages only. A name in another script is
// replaced by the kind of sensor and its number, which the receiver's page shows too.
inline bool canDraw(const char* utf8) {
  for (const uint8_t* c = reinterpret_cast<const uint8_t*>(utf8); *c; c++) {
    if (*c < 0x20 || *c == 0x7F) return false;
    if (*c < 0x80) continue;
    if ((*c != 0xC2 && *c != 0xC3) || (c[1] & 0xC0) != 0x80 || (*c == 0xC2 && c[1] < 0xA0)) return false;
    c++;
  }
  return true;
}

// ---------- Battery and pauses ----------

inline int batteryBars(uint16_t mv) { return mv >= 3950 ? 4 : mv >= 3800 ? 3 : mv >= 3700 ? 2 : mv >= 3600 ? 1 : 0; }

// Minutes to the next update. Longer when the battery is low, or when nobody has answered for a while.
inline uint32_t pauseMinutes(uint16_t wanted, bool batteryLow, uint32_t failuresInARow) {
  uint32_t m = wanted;
  if (batteryLow) m *= 2;
  if (failuresInARow >= 6) m *= 2;
  return m > 480 ? 480 : m;
}
