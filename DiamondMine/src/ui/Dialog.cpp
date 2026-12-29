#include "Dialog.h"
#include "Text.h"
#include "../game/Sounds.h"

#define DIALOG_QUEUE 8
#define TOAST_FRAMES FRAMES(120) // 2 s

// The FX data is under 64 KB: a message's address fits 16 bits.
static_assert(FX_DATA_BYTES <= 0x10000, "FX addresses of the messages are kept in 16 bits");
static uint16_t queue[DIALOG_QUEUE];
static uint8_t queueHead = 0, queueCount = 0;
static uint8_t openedAt = 0; // frames since the message showed: A only closes it after a moment

static uint16_t toastText = 0;
static uint8_t toastFrames = 0;

void dialogPush(uint24_t message) {
    if (queueCount == DIALOG_QUEUE) {
        return; // full: drop it rather than lose an older one
    }
    queue[(queueHead + queueCount) % DIALOG_QUEUE] = message;
    if (queueCount == 0) {
        openedAt = 0;
        sfx(Sfx::Message);
    }
    queueCount++;
}

void dialogClear() {
    queueHead = queueCount = 0;
    toastFrames = 0;
}

bool dialogActive() {
    return queueCount > 0;
}

void updateDialog() {
    if (queueCount == 0) {
        return;
    }
    if (openedAt < FRAMES(20)) {
        openedAt++; // a press meant for the game does not close it at once
        return;
    }
    if (arduboy.justPressed(BTN_TURN)) {
        queueHead = (queueHead + 1) % DIALOG_QUEUE;
        queueCount--;
        sfx(Sfx::Pick);
        openedAt = 0;
    }
}

// Characters of a string in the FX data, one at a time (drawing a character reads the FX data too).
static uint8_t fxChar(uint24_t address) {
    FX::seekData(address);
    return FX::readEnd();
}

void drawDialog() {
    if (queueCount == 0) {
        return;
    }
    // The title on a white bar with "A:Next" / "A:OK" at its right end, the text under it.
    fillBox(0, 0, SCREEN_W, FONT_H, true);
    textReverse(true);
    drawTextRam(SCREEN_W - (queueCount > 1 ? 6 : 4) * FONT_W, 0, "");
    drawMoreChar(BTN_TURN_CHAR);
    drawMore(queueCount > 1 ? fxd::tNext : fxd::tOk);
    drawTextRam(1, 0, "");
    uint24_t p = queue[queueHead];
    for (uint8_t c; (c = fxChar(p)) != 0; p++) {
        if (c == '\n') {
            break;
        }
        drawMoreChar(c);
    }
    textReverse(false);
    if (fxChar(p)) {
        drawText(0, FONT_H, p + 1);
    }
}

void dialogToast(uint24_t text) {
    toastText = text;
    toastFrames = TOAST_FRAMES;
}

void drawToast(bool bottom) {
    if (toastFrames == 0) {
        return;
    }
    toastFrames--;
    uint8_t lines = 1;
    for (uint24_t p = toastText; uint8_t c = fxChar(p); p++) {
        lines += c == '\n';
    }
    int16_t h = lines * FONT_H + 2;
    int16_t y = bottom ? SCREEN_H - h : 0;
    fillBox(0, y, SCREEN_W, h, true);
    textReverse(true);
    drawText(2, y + 1, toastText);
    textReverse(false);
}
