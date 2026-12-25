#!/bin/sh
# Needs g++ and Python 3, and the Arduino libraries ArduinoJson and U8g2_for_Adafruit_GFX.
# LIBRARIES is the folder that they are in.
set -e
cd "$(dirname "$0")"
LIBRARIES="${LIBRARIES:-$HOME/Arduino/libraries}"
FONTS="$LIBRARIES/U8g2_for_Adafruit_GFX/src"
mkdir -p build
[ -f build/fonts.o ] || g++ -x c -c -Ifake "$FONTS/u8g2_fonts.c" -o build/fonts.o
g++ -std=c++17 -Wall -Wextra -Ifake -isystem "$FONTS" -isystem "$LIBRARIES/ArduinoJson/src" test_display.cpp "$FONTS/U8g2_for_Adafruit_GFX.cpp" build/fonts.o -o build/test_display
./build/test_display
python3 -B test_bridge.py
