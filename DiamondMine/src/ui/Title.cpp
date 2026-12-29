#include "Title.h"
#include "Text.h"
#include "../../config.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"

static bool open = false;
static bool canContinue = false;

void openTitle(bool hasSave) {
    open = true;
    canContinue = hasSave;
}

bool titleOpen() {
    return open;
}

void updateTitle() {
    if (arduboy.justPressed(BTN_DO)) {
        open = false;
        startGame();
        sfx(Sfx::Open);
    }
}

void drawTitle() {
    FX::drawBitmap(0, 0, fxd::title, 0, dbmNormal);
    if (arduboy.frameCount & FRAMES(32)) { // "A: START" / "A: CONTINUE", blinking
        drawTextRam(canContinue ? 44 : 52, 56, "");
        drawMoreChar(BTN_DO_CHAR);
        drawMore(canContinue ? fxd::tContinue : fxd::tStart);
    }
}
