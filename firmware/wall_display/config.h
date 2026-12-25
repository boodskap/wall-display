// What is built into the program. Wi-Fi, the receiver's address and the time between updates are
// not here: they are filled in from a phone and kept on the display (see setup_page.h).
#pragma once
#include <stdint.h>

// Pins on the XIAO ESP32C3, by their GPIO numbers
constexpr int PIN_SCREEN_CS = 20;     // D7
constexpr int PIN_SCREEN_DC = 7;      // D5
constexpr int PIN_SCREEN_RESET = 6;   // D4
constexpr int PIN_SCREEN_BUSY = 5;    // D3
constexpr int PIN_SCREEN_CLOCK = 8;   // D8
constexpr int PIN_SCREEN_DATA = 10;   // D10
constexpr int PIN_BUTTON = 3;         // D1, to GND. GPIO 0 to 5 can end the deep sleep
constexpr int PIN_BATTERY = 4;        // D2, between two 220k resistors from battery + to GND

// First values of the settings
constexpr uint16_t FIRST_MINUTES = 30;                 // between two updates
constexpr const char* FIRST_ZONE = "IST-5:30";         // India. A "POSIX TZ" text: note its sign
constexpr const char* FIRST_ADDRESS = "";              // of the receiver, such as 192.168.1.50
constexpr uint16_t LEAST_MINUTES = 5, MOST_MINUTES = 240;

// Limits for a 3.7 V lithium cell, measured while Wi-Fi is off
constexpr uint16_t BATTERY_LOW_MV = 3600;    // ask for charging, and update half as often
constexpr uint16_t BATTERY_EMPTY_MV = 3400;  // take the readings off the screen and stop

constexpr uint16_t BATTERY_NONE_MV = 2500;   // less than this: no pack, only USB

constexpr uint32_t WIFI_WAIT_MS = 12000;     // to join the Wi-Fi
constexpr uint32_t ANSWER_WAIT_MS = 6000;    // for each piece of the receiver's answer
constexpr uint32_t CLOCK_WAIT_MS = 2500;     // for the time from the internet, when it is needed
constexpr uint32_t MOST_AWAKE_MS = 90000;    // if anything hangs, start again after this
constexpr uint32_t SETUP_MS = 600000;        // the set-up page closes by itself after ten minutes
constexpr uint32_t HOLD_FOR_SETUP_MS = 5000; // how long to hold the button
constexpr int32_t CLOCK_GOOD_FOR_S = 86400;  // the chip's own clock drifts: a day without the internet is too long
constexpr int32_t CLOCK_REFRESH_S = 21600;   // wait for the internet's time if the last one is older
constexpr uint16_t VALID_SPARE_MIN = 5;      // the picture says that it is valid until a little after the next update
