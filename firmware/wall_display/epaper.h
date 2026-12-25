// Driver for 4.2 inch black and white e-paper screens, 400 x 300, with an SSD1683 controller:
// Waveshare's 4.2 inch module version 2 and Good Display's GDEY042T81.
//
// Written for this project under its MIT license. The commands and their values are those of
// Waveshare's own example for this module, which may be used freely:
// https://github.com/waveshareteam/e-Paper (EPD_4in2_V2)
//
// Wires is whatever moves the pins, so the tests can put a make-believe controller in its place:
//   void begin(); void reset(bool low); void command(uint8_t); void data(const uint8_t*, size_t);
//   bool busy(); void wait(uint32_t ms);
#pragma once
#include <stddef.h>
#include <stdint.h>

template <typename Wires>
class EPaper {
 public:
  static constexpr uint16_t WIDTH = 400, HEIGHT = 300;
  static constexpr size_t BYTES = WIDTH / 8 * HEIGHT;

  explicit EPaper(Wires& wires) : w_(wires) {}

  // Shows one picture and puts the controller to sleep. A bit that is set is white, and the highest
  // bit of the first byte is the upper left corner. Returns false if the screen does not answer.
  // The full refresh flashes for some seconds and leaves no shadows of the last picture.
  bool show(const uint8_t* picture) {
    w_.begin();
    const bool good = start() && draw(picture);
    // Deep sleep. Only a reset ends it. Also tried after a fault, because an awake screen costs battery.
    send(0x10, {0x01});
    w_.wait(100);
    return good;
  }

 private:
  static constexpr uint32_t SHORT_MS = 1000, REFRESH_MS = 20000;

  bool start() {
    w_.reset(false);
    w_.wait(10);
    w_.reset(true);
    w_.wait(10);
    w_.reset(false);
    w_.wait(100);
    if (!ready(SHORT_MS)) return false;
    w_.command(0x12);  // back to its first settings
    w_.wait(10);
    if (!ready(SHORT_MS)) return false;
    send(0x01, {(HEIGHT - 1) & 0xFF, (HEIGHT - 1) >> 8, 0x00});  // number of lines
    send(0x21, {0x40, 0x00});  // black and white: leaves the memory for a second colour aside
    send(0x3C, {0x05});        // how the border around the picture is driven
    send(0x11, {0x03});        // fills its memory from left to right, and then down
    send(0x44, {0x00, WIDTH / 8 - 1});
    send(0x45, {0x00, 0x00, (HEIGHT - 1) & 0xFF, (HEIGHT - 1) >> 8});
    return ready(SHORT_MS);
  }

  bool draw(const uint8_t* picture) {
    for (const uint8_t memory : {0x24, 0x26}) {  // the new picture, and the "last" one
      send(0x4E, {0x00});
      send(0x4F, {0x00, 0x00});
      w_.command(memory);
      w_.data(picture, BYTES);
    }
    send(0x22, {0xF7});  // power on, measure the temperature, full refresh, power off
    w_.command(0x20);
    w_.wait(10);
    // A screen that is not connected never becomes busy, and has not drawn anything.
    return w_.busy() && ready(REFRESH_MS);
  }

  template <size_t N>
  void send(uint8_t command, const uint8_t (&values)[N]) {
    w_.command(command);
    w_.data(values, N);
  }

  bool ready(uint32_t most) {
    for (uint32_t waited = 0; w_.busy(); waited += 5) {
      if (waited >= most) return false;
      w_.wait(5);
    }
    return true;
  }

  Wires& w_;
};
