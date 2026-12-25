// Just enough of Arduino to build the font library on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define PROGMEM
#define pgm_read_byte(p) (*reinterpret_cast<const uint8_t*>(p))
class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t*, size_t n) { return n; }
};
