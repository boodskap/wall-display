// Reads the receiver's answer to GET /api/sensors. Only what the display needs is kept, piece by
// piece, because the whole of it can be larger than the free memory.
#pragma once
#include <ArduinoJson.h>

#include "home_view.h"

template <size_t N>
void copyText(char (&out)[N], const char* text) {
  snprintf(out, N, "%s", text ? text : "");
  // Never end in the middle of a letter that takes two or more bytes
  size_t end = strlen(out), start = end;
  if (end < N - 1) return;
  while (start > 0 && (out[start - 1] & 0xC0) == 0x80) start--;
  if (start == 0) return;
  const uint8_t first = out[start - 1];
  const size_t wanted = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : first >= 0xC0 ? 2 : 1;
  if (end - (start - 1) < wanted) out[start - 1] = 0;
}

inline void readRow(JsonObjectConst s, int64_t now, SensorRow& row) {
  memset(&row, 0, sizeof(row));
  row.id = s["id"] | 0;
  row.product = s["product"] | 0;
  // Without an age it is not known when the sensor was heard.
  row.heard = (s["heard"] | false) && s["ageS"].is<uint32_t>();
  // An answer that does not say whether the sensor is silent must not make it look fine.
  row.silent = s["stale"] | true;
  row.low = s["low"] | false;
  row.high = s["high"] | false;
  row.batteryLow = s["batteryLow"] | false;
  row.heardAt = now - static_cast<int64_t>(s["ageS"] | 0UL);
  copyText(row.name, s["name"]);
  if (!row.name[0] || !canDraw(row.name)) snprintf(row.name, sizeof(row.name), "%s %04X", sensorlink::productName(row.product), row.id);
  copyText(row.alarm, s["alarm"]);

  const uint8_t mainCode = s["mainCode"] | 0;
  bool haveMain = false;
  for (JsonObjectConst v : s["values"].as<JsonArrayConst>()) {
    if (v["value"].isNull()) continue;  // must not be shown as 0
    const uint8_t code = v["code"] | 0;
    // A yes or no comes as true or false, and everything else as a number
    const double value = v["value"].is<bool>() ? (v["value"].as<bool>() ? 1 : 0) : v["value"].as<double>();
    const char* unit = v["unit"] | "";
    if (!haveMain && code == mainCode) {
      valueText(code, value, unit, row.value, sizeof(row.value));
      haveMain = true;
      // "Yes" alone says nothing, so it brings its label.
      if (v["value"].is<bool>() && code != sensorlink::kOpen) copyText(row.second, v["label"]);
      const JsonVariantConst limit = s[row.low ? "warnBelow" : "warnAbove"];
      if (row.low || row.high) valueText(code, limit.as<double>(), "", row.limit, sizeof(row.limit));
    } else if (!row.second[0]) {
      char text[14];
      valueText(code, value, unit, text, sizeof(text));
      const char* label = v["label"] | "";
      // Without room for the whole of it, the label is left out and not the value
      if (snprintf(row.second, sizeof(row.second), "%s %s", label, text) >= static_cast<int>(sizeof(row.second))) copyText(row.second, text);
    }
  }
}

// Reads from anything that ArduinoJson can read from. home stays as it was if the answer is not
// whole or not the receiver's. Uses up to about 100 kB of memory while it works.
template <typename Input>
bool readAnswer(Input& input, int64_t now, Home& home) {
  JsonDocument filter;
  JsonObject f = filter["sensors"].add<JsonObject>();
  for (const char* key : {"id", "product", "mainCode", "heard", "stale", "low", "high", "ageS", "batteryLow", "name", "warnBelow", "warnAbove", "alarm"}) f[key] = true;
  JsonObject v = f["values"].add<JsonObject>();
  for (const char* key : {"code", "label", "unit", "value"}) v[key] = true;

  JsonDocument answer;
  if (deserializeJson(answer, input, DeserializationOption::Filter(filter))) return false;
  if (!answer["sensors"].is<JsonArrayConst>()) return false;
  size_t n = 0;
  for (JsonObjectConst s : answer["sensors"].as<JsonArrayConst>()) {
    if (n == MOST_SENSORS) break;
    readRow(s, now, home.rows[n++]);
  }
  home.count = n;
  home.askedAt = now;
  return true;
}
