// Draws the pictures, 400 x 300 dots in black and white. It needs only a "Canvas" that can draw
// lines and boxes, so the same code draws on the screen and, in the tests, into a file.
#pragma once
#include <U8g2_for_Adafruit_GFX.h>

#include "config.h"
#include "home_view.h"

constexpr int W = 400, H = 300, HEAD = 30, ROW = 49, FOOT_Y = HEAD + static_cast<int>(ROWS) * ROW;

struct View {
  const Home* home = nullptr;
  size_t page = 0;
  int64_t now = 0;
  bool clockGood = false;
  Trouble trouble = Trouble::kNone;
  uint32_t nextInMinutes = 0;
  uint16_t batteryMv = 0;
  bool batteryLow = false;
  const char* wifi = "";
  const char* address = "";
};

template <typename Canvas>
class Picture {
 public:
  Picture(Canvas& canvas, uint16_t black, uint16_t white) : c_(canvas), black_(black), white_(white) {}

  void begin() {
    text_.begin(c_);
  }

  void sensors(const View& v) {
    blank();
    const bool cutOff = v.trouble != Trouble::kNone;
    header(v);
    const Home& home = *v.home;
    if (home.count == 0) {
      if (cutOff) problem(v);
      else middle("No sensors yet", "The receiver has not heard any sensor.", "They appear here by themselves.");
      return;
    }
    uint8_t order[MOST_SENSORS];
    putInOrder(home, cutOff, order);
    const size_t pages = pagesFor(home.count), page = v.page % pages;
    for (size_t i = 0; i < ROWS && page * ROWS + i < home.count; i++) row(home.rows[order[page * ROWS + i]], HEAD + i * ROW, cutOff, v);
    footer(v, page, pages);
  }

  // The first start, and while the set-up page is open
  void setup(const char* wifi, const char* password, const char* address) {
    blank();
    band(0, HEAD);
    line(10, 21, "Set up the wall display", u8g2_font_helvB14_tf, white_);
    line(16, 66, "1. With your phone, join this Wi-Fi:", u8g2_font_helvR12_tf);
    line(36, 96, wifi, u8g2_font_helvB18_tf);
    line(36, 124, "Password:", u8g2_font_helvR12_tf);
    line(116, 124, password, u8g2_font_helvB18_tf);
    line(16, 166, "2. Open this address in its browser:", u8g2_font_helvR12_tf);
    line(36, 196, address, u8g2_font_helvB18_tf);
    line(16, 238, "Stay on this Wi-Fi if the phone says that it has", u8g2_font_helvR12_tf);
    line(16, 256, "no internet. This closes after ten minutes.", u8g2_font_helvR12_tf);
  }

  void message(const char* title, const char* one, const char* two = "") {
    blank();
    middle(title, one, two);
  }

  // The last picture before the battery is empty. It stays for months without power, so it must
  // not show any reading.
  void batteryEmpty(const char* since) {
    blank();
    c_.drawRect(150, 60, 90, 44, black_);
    c_.drawRect(151, 61, 88, 42, black_);
    c_.fillRect(240, 74, 8, 16, black_);
    middle("Battery empty", "Snap the pack out and charge it by USB.", since);
  }

 private:
  void blank() { c_.fillRect(0, 0, W, H, white_); }
  void band(int y, int h) { c_.fillRect(0, y, W, h, black_); }

  int width(const char* s, const uint8_t* font) {
    text_.setFont(font);
    return text_.getUTF8Width(s);
  }
  void line(int x, int y, const char* s, const uint8_t* font, uint16_t color) {
    text_.setFont(font);
    text_.setFontMode(1);  // leaves the paper between the letters alone. setFont() undoes it
    text_.setForegroundColor(color);
    text_.drawUTF8(x, y, s);
  }
  void line(int x, int y, const char* s, const uint8_t* font) { line(x, y, s, font, black_); }
  void right(int x, int y, const char* s, const uint8_t* font, uint16_t color) { line(x - width(s, font), y, s, font, color); }

  // Shortens the text with dots until it fits.
  void fitting(int x, int y, const char* s, const uint8_t* font, uint16_t color, int room) {
    char out[96];
    snprintf(out, sizeof(out) - 3, "%s", s);
    if (width(out, font) > room) {
      size_t n = strlen(out);
      do {
        while (n > 0 && (out[n - 1] & 0xC0) == 0x80) n--;
        if (n > 0) n--;
        strcpy(out + n, "...");
      } while (n > 0 && width(out, font) > room);
    }
    line(x, y, out, font, color);
  }

  void middle(const char* title, const char* one, const char* two) {
    line((W - width(title, u8g2_font_helvB24_tf)) / 2, 150, title, u8g2_font_helvB24_tf);
    line((W - width(one, u8g2_font_helvR14_tf)) / 2, 184, one, u8g2_font_helvR14_tf);
    line((W - width(two, u8g2_font_helvR14_tf)) / 2, 208, two, u8g2_font_helvR14_tf);
  }

  void battery(int x, int y, uint16_t mv) {
    c_.drawRect(x, y, 26, 13, white_);
    c_.fillRect(x + 26, y + 4, 2, 5, white_);
    for (int i = 0; i < batteryBars(mv); i++) c_.fillRect(x + 2 + i * 6, y + 2, 4, 9, white_);
  }

  // When the picture was made, and until when to believe it: e-paper goes on showing its last
  // picture without any power.
  void header(const View& v) {
    band(0, HEAD);
    char text[48];
    if (v.batteryMv) battery(364, 8, v.batteryMv);
    else line(361, 20, "USB", u8g2_font_helvR12_tf, white_);
    if (!v.clockGood) {
      line(10, 21, "Ages count from the last update", u8g2_font_helvB14_tf, white_);
      return;
    }
    const time_t now = static_cast<time_t>(v.now), until = now + (v.nextInMinutes + VALID_SPARE_MIN) * 60;
    struct tm t;
    localtime_r(&now, &t);
    strftime(text, sizeof(text), "%a %d %b, %H:%M", &t);
    line(10, 21, text, u8g2_font_helvB14_tf, white_);
    localtime_r(&until, &t);
    strftime(text, sizeof(text), "valid until %H:%M", &t);
    right(350, 21, text, u8g2_font_helvR14_tf, white_);
  }

  void row(const SensorRow& r, int y, bool cutOff, const View& v) {
    const Rank rank = rankOf(r, cutOff);
    // An alarm is white on black. A silent sensor has a grey pattern at its side.
    const bool dark = rank == kAlarm;
    const uint16_t ink = dark ? white_ : black_;
    if (dark) c_.fillRect(0, y + 1, W, ROW - 1, black_);
    c_.drawFastHLine(0, y + ROW, W, black_);
    if (rank == kSilent) {
      for (int py = y + 2; py < y + ROW; py++) for (int px = py % 2; px < 8; px += 2) c_.drawPixel(px, py, black_);
    } else if (rank != kFine && !dark) {
      c_.fillRect(0, y + 1, 8, ROW - 1, black_);
    }
    const char* big = bigText(r, cutOff);
    const uint8_t* bigFont = u8g2_font_helvB24_tf;
    if (width(big, bigFont) > 150) bigFont = u8g2_font_helvB18_tf;
    if (width(big, bigFont) > 200) bigFont = u8g2_font_helvR12_tf;
    const bool secondFits = rank != kSilent && !(dark && (r.silent || cutOff)) && r.second[0] && width(r.second, u8g2_font_helvR12_tf) <= 190;
    // Letters that reach below the line would touch the second value.
    if (secondFits && bigFont == u8g2_font_helvB24_tf && strpbrk(big, "gjpqy")) bigFont = u8g2_font_helvB18_tf;
    const int bigWidth = width(big, bigFont);
    right(W - 10, y + (!secondFits ? 36 : bigFont == u8g2_font_helvB24_tf ? 29 : 25), big, bigFont, ink);
    fitting(16, y + 21, r.name, u8g2_font_helvB14_tf, ink, W - 10 - bigWidth - 12 - 16);
    char text[96];
    explain(r, cutOff, v.now, v.clockGood, text, sizeof(text));
    const int used = secondFits ? width(r.second, u8g2_font_helvR12_tf) : bigWidth;
    if (secondFits) right(W - 10, y + 45, r.second, u8g2_font_helvR12_tf, ink);
    fitting(16, y + 41, text, u8g2_font_helvR12_tf, ink, W - 10 - used - 12 - 16);
  }

  void footer(const View& v, size_t page, size_t pages) {
    char text[80], part[32];
    if (v.trouble != Trouble::kNone) {
      snprintf(text, sizeof(text), "%s", troubleText(v.trouble));
    } else if (v.batteryLow) {
      snprintf(text, sizeof(text), "Charge the display's battery");
    } else {
      const size_t n = needAttention(*v.home, false);
      if (n == 0) snprintf(text, sizeof(text), "All %u heard, no warnings", static_cast<unsigned>(v.home->count));
      else snprintf(text, sizeof(text), "%u of %u need%s attention", static_cast<unsigned>(n), static_cast<unsigned>(v.home->count), n == 1 ? "s" : "");
    }
    line(10, H - 7, text, u8g2_font_helvB12_tf);
    if (pages < 2) return;
    snprintf(part, sizeof(part), "Page %u of %u", static_cast<unsigned>(page + 1), static_cast<unsigned>(pages));
    right(W - 10, H - 7, part, u8g2_font_helvR12_tf, black_);
  }

  static const char* troubleText(Trouble t) {
    switch (t) {
      case Trouble::kNoWifi: return "No Wi-Fi: these readings are old";
      case Trouble::kNoAnswer: return "No receiver: these readings are old";
      case Trouble::kStrangeAnswer: return "Bad answer: these readings are old";
      default: return "";
    }
  }

  void problem(const View& v) {
    char one[80];
    if (v.trouble == Trouble::kNoWifi) {
      snprintf(one, sizeof(one), "Could not join \"%s\".", v.wifi);
      middle("No Wi-Fi", one, "To change it, hold the button for 5 s.");
    } else {
      snprintf(one, sizeof(one), v.trouble == Trouble::kNoAnswer ? "%s does not answer." : "%s gave a strange answer.", v.address);
      middle("No receiver", one, "To change it, hold the button for 5 s.");
    }
  }

  Canvas& c_;
  const uint16_t black_, white_;
  U8G2_FOR_ADAFRUIT_GFX text_;
};
