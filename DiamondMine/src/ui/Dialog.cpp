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
    if (arduboy.justPressed(BTN_DO)) {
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
    // A rounded box over the screen: the title on a white bar, the lines under it, and once it may be
    // closed a blinking "A:NEXT" (more to come) or "A:OK".
    fillBox(1, 5, 126, 54, false);
    arduboy.drawRoundRect(2, 6, 124, 52, 3, WHITE);
    fillBox(3, 7, 122, 9, true);
    textReverse(true);
    drawTextRam(7, 9, "");
    uint24_t p = queue[queueHead];
    for (uint8_t c; (c = fxChar(p)) != 0; p++) {
        if (c == '\n') {
            break;
        }
        drawMoreChar(c);
    }
    textReverse(false);
    if (fxChar(p)) {
        drawText(9, 19, p + 1); // its own line breaks, 7 px apart
    }
    if (openedAt >= FRAMES(20) && (arduboy.frameCount & FRAMES(32))) {
        drawTextRam(queueCount > 1 ? 95 : 103, 50, "");
        drawMoreChar(BTN_DO_CHAR);
        drawMore(queueCount > 1 ? fxd::tNext : fxd::tOk);
    }
}

void dialogToast(uint24_t text) {
    toastText = text;
    toastFrames = TOAST_FRAMES;
}

void drawToast() {
    if (toastFrames == 0) {
        return;
    }
    toastFrames--;
    fillBox(0, 56, MAP_PX_W, 8, true); // a strip at the bottom of the map
    textReverse(true);
    drawText(2, 58, toastText);
    textReverse(false);
}
