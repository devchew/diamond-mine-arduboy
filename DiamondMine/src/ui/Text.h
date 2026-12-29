#pragma once
#include <stdint.h>
#include "../../config.h"

// Text in the 3x5 font, capitals only, from the FX data (fxd::font). Strings live in the FX data too (fxdata.txt);
// numbers and the like are made in a small buffer in RAM. '\n' starts a line under the first one.

void initText(); // after FX::begin
// White on black (`reverse`: black on white, for bars and the selected row).
void textReverse(bool reverse);
void drawText(int16_t x, int16_t y, uint24_t text);
void drawTextRam(int16_t x, int16_t y, const char *text);
// Goes on where the last text ended.
void drawMore(uint24_t text);
void drawMoreRam(const char *text);
void drawMoreChar(char c);
void drawMoreNumber(uint16_t n);
void drawMoreNumber32(uint32_t n);

// A filled box, written into the screen buffer a byte (8 rows) at a time: Arduboy2's fillRect draws it
// pixel by pixel, far too slow for the bars and boxes drawn every frame. Clipped to the screen.
void fillBox(int16_t x, int16_t y, int16_t w, int16_t h, bool white);

// Into `buf`, returning the end (the terminating 0): "$1,234", "-$5" ...
char *fmtCash(char *buf, int32_t value);
char *fmtInt(char *buf, uint32_t value);
// Width in pixels of a string in RAM.
inline int16_t textWidth(const char *s) {
    return strlen(s) * FONT_W;
}
