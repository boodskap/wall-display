// The pins that lead to the screen, for the driver in epaper.h.
#pragma once
#include <Arduino.h>
#include <SPI.h>

#include "config.h"

class ScreenWires {
 public:
  void begin() {
    for (const int pin : {PIN_SCREEN_CS, PIN_SCREEN_RESET, PIN_SCREEN_DC}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, HIGH);
    }
    pinMode(PIN_SCREEN_BUSY, INPUT_PULLDOWN);  // reads "not busy" without a screen
    SPI.begin(PIN_SCREEN_CLOCK, -1, PIN_SCREEN_DATA, -1);
  }
  void reset(bool low) { digitalWrite(PIN_SCREEN_RESET, low ? LOW : HIGH); }
  void command(uint8_t c) { write(LOW, &c, 1); }
  void data(const uint8_t* d, size_t n) { write(HIGH, d, n); }
  bool busy() { return digitalRead(PIN_SCREEN_BUSY) == HIGH; }
  void wait(uint32_t ms) { delay(ms); }

 private:
  void write(int kind, const uint8_t* d, size_t n) {
    SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(PIN_SCREEN_DC, kind);
    digitalWrite(PIN_SCREEN_CS, LOW);
    SPI.writeBytes(d, n);
    digitalWrite(PIN_SCREEN_CS, HIGH);
    SPI.endTransaction();
  }
};
