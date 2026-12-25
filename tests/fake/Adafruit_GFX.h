// A sheet of paper in memory, with the few drawing calls that the display uses.
#pragma once
#include <Arduino.h>
#include <stdio.h>
#include <string>

class Adafruit_GFX {
 public:
  static constexpr int W = 400, H = 300;
  uint8_t dots[H][W] = {};
  int outside = 0;  // dots that did not fit on the paper
  void drawPixel(int x, int y, uint16_t color) {
    if (x < 0 || y < 0 || x >= W || y >= H) { outside++; return; }
    dots[y][x] = color ? 1 : 0;
  }
  void drawFastHLine(int x, int y, int w, uint16_t c) { for (int i = 0; i < w; i++) drawPixel(x + i, y, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { for (int i = 0; i < h; i++) drawPixel(x, y + i, c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { for (int i = 0; i < h; i++) drawFastHLine(x, y + i, w, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) {
    drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c);
    drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c);
  }
  void save(const std::string& name) const {
    FILE* f = fopen(name.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P5 %d %d 1\n", W, H);
    fwrite(dots, 1, sizeof(dots), f);
    fclose(f);
  }
};
