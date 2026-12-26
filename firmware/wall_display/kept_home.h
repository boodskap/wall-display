// The readings in a small form, for the 8 kB of memory that stay on while the chip sleeps. Written
// out, 64 sensors would need more than that, so each text takes only the room of its letters.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "home_view.h"

class KeptHome {
 public:
  // Everything about 64 sensors fits, whatever their names are, except perhaps the second values.
  // The last sensors on the screen lose theirs first, because the ones that need attention come first.
  void pack(const Home& home) {
    askedAt_ = home.askedAt;
    count_ = 0;
    used_ = 0;
    uint8_t order[MOST_SENSORS];
    putInOrder(home, false, order);
    size_t needed = 0;
    for (size_t i = 0; i < home.count; i++) needed += sizeWithoutSecond(home.rows[i]);
    bool withSecond[MOST_SENSORS] = {};
    for (size_t i = 0; i < home.count; i++) {
      const size_t more = strlen(home.rows[order[i]].second);
      withSecond[order[i]] = needed + more <= sizeof(bytes_);
      if (withSecond[order[i]]) needed += more;
    }
    // In the receiver's order, which the screen keeps for equals
    for (size_t i = 0; i < home.count; i++) put(home.rows[i], home.askedAt, withSecond[i]);
    count_ = home.count;
  }

  void unpack(Home& home) const {
    memset(&home, 0, sizeof(home));
    home.askedAt = askedAt_;
    home.count = count_;
    size_t at = 0;
    for (size_t i = 0; i < count_; i++) {
      SensorRow& r = home.rows[i];
      Fixed f;
      memcpy(&f, bytes_ + at, sizeof(f));
      at += sizeof(f);
      r.id = f.id;
      r.product = f.product;
      r.heard = f.flags & 1;
      r.silent = f.flags & 2;
      r.low = f.flags & 4;
      r.high = f.flags & 8;
      r.batteryLow = f.flags & 16;
      r.heardAt = askedAt_ - f.ageS;
      take(r.name, at);
      take(r.value, at);
      take(r.second, at);
      take(r.alarm, at);
      take(r.limit, at);
    }
  }

  static constexpr size_t kRoom = 6976;

 private:
  struct __attribute__((packed)) Fixed {
    uint16_t id, product;
    uint8_t flags;
    uint32_t ageS;  // when the receiver answered
  };
  static_assert(MOST_SENSORS * (sizeof(Fixed) + sizeof(SensorRow::name) + sizeof(SensorRow::value) + 1 + sizeof(SensorRow::alarm) + sizeof(SensorRow::limit)) <= kRoom, "all but the second values must fit");

  static size_t sizeWithoutSecond(const SensorRow& r) {
    return sizeof(Fixed) + strlen(r.name) + strlen(r.value) + strlen(r.alarm) + strlen(r.limit) + 5;  // each text ends with a 0
  }
  void put(const SensorRow& r, int64_t askedAt, bool withSecond) {
    Fixed f;
    f.id = r.id;
    f.product = r.product;
    f.flags = r.heard | r.silent << 1 | r.low << 2 | r.high << 3 | r.batteryLow << 4;
    const int64_t age = askedAt - r.heardAt;
    f.ageS = age < 0 ? 0 : age > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(age);
    memcpy(bytes_ + used_, &f, sizeof(f));
    used_ += sizeof(f);
    for (const char* text : {r.name, r.value, withSecond ? r.second : "", r.alarm, r.limit}) {
      const size_t size = strlen(text) + 1;
      memcpy(bytes_ + used_, text, size);
      used_ += size;
    }
  }
  template <size_t N>
  void take(char (&out)[N], size_t& at) const {
    const char* text = reinterpret_cast<const char*>(bytes_ + at);
    const size_t size = strlen(text) + 1;
    memcpy(out, text, size);
    at += size;
  }

  int64_t askedAt_;  // when the receiver last answered, 0 for never
  uint16_t count_, used_;
  uint8_t bytes_[kRoom];
};
