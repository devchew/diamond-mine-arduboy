#include "Text.h"

void initText() {
    FX::setFont(fxd::font, dcmNormal);
}

void textReverse(bool reverse) {
    FX::setFontMode(reverse ? dcmReverse : dcmNormal);
}

static void at(int16_t x, int16_t y) {
    FX::setCursor(x, y);
    FX::setCursorRange(x, 0x7FFF); // '\n' comes back to x; no wrapping: the texts have their own line breaks
}

void drawText(int16_t x, int16_t y, uint24_t text) {
    at(x, y);
    FX::drawString(text);
}

void drawTextRam(int16_t x, int16_t y, const char *text) {
    at(x, y);
    FX::drawString(text);
}

void drawMore(uint24_t text) {
    FX::drawString(text);
}

void drawMoreRam(const char *text) {
    FX::drawString(text);
}

void drawMoreChar(char c) {
    FX::drawChar(c);
}

void drawMoreNumber(uint16_t n) {
    drawMoreNumber32(n);
}

void drawMoreNumber32(uint32_t n) {
    char buf[11];
    fmtInt(buf, n);
    FX::drawString(buf);
}

void fillBox(int16_t x, int16_t y, int16_t w, int16_t h, bool white) {
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > SCREEN_W) {
        w = SCREEN_W - x;
    }
    if (y + h > SCREEN_H) {
        h = SCREEN_H - y;
    }
    if (w <= 0 || h <= 0) {
        return;
    }
    uint8_t *buf = arduboy.getBuffer();
    for (int16_t page = y >> 3; page <= (y + h - 1) >> 3; page++) {
        int16_t top = page << 3;
        uint8_t from = y > top ? y - top : 0;
        uint8_t to = y + h < top + 8 ? y + h - top : 8; // rows from..to-1 of this page
        uint8_t mask = (uint8_t)(0xFF << from) & (uint8_t)(0xFF >> (8 - to));
        uint8_t *p = buf + page * SCREEN_W + x;
        for (int16_t i = 0; i < w; i++, p++) {
            *p = white ? *p | mask : *p & ~mask;
        }
    }
}

char *fmtInt(char *buf, uint32_t value) {
    char tmp[10];
    uint8_t n = 0;
    do {
        tmp[n++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (n) {
        *buf++ = tmp[--n];
    }
    *buf = 0;
    return buf;
}

char *fmtCash(char *buf, int32_t value) {
    if (value < 0) {
        *buf++ = '-';
        value = -value;
    }
    *buf++ = '$';
    char digits[11];
    uint8_t n = fmtInt(digits, value) - digits;
    for (uint8_t i = 0; i < n; i++) {
        if (i && (n - i) % 3 == 0) {
            *buf++ = ',';
        }
        *buf++ = digits[i];
    }
    *buf = 0;
    return buf;
}
