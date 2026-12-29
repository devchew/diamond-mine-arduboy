#include "Menu.h"
#include "Dialog.h"
#include "Text.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"

#define MENU_SAVE 0
#define MENU_ALT 1
#define MENU_SWAP 2
#define MENU_SOUND 3
#define MENU_MUSIC 4
#define MENU_NEW_GAME 5
#define MENU_ROWS 6 // their names: fxd::menuNames

static bool open = false;
static uint8_t row = 0;
static bool confirmNewGame = false; // B pressed once on "New game": the next B starts over

bool menuOpen() {
    return open;
}

void openMenu() {
    open = true;
    sfx(Sfx::Open);
    row = 0;
    confirmNewGame = false;
}

void updateMenu() {
    if (arduboy.justPressed(BTN_TURN)) {
        open = false;
        sfx(Sfx::Close);
        return;
    }
    if (arduboy.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        confirmNewGame = false;
        sfx(Sfx::Cursor);
    }
    if (arduboy.justPressed(UP_BUTTON) && row > 0) {
        row--;
    }
    if (arduboy.justPressed(DOWN_BUTTON) && row < MENU_ROWS - 1) {
        row++;
    }
    if (!arduboy.justPressed(BTN_DO)) {
        return;
    }
    if (row == MENU_SAVE) {
        saveGameNow();
        open = false;
        dialogToast(fxd::tSaved);
    } else if (row == MENU_ALT || row == MENU_SWAP) {
        bool &on = row == MENU_ALT ? altMode : swapAB;
        on = !on;
        gameDirty = true; // kept with the game
    } else if (row == MENU_SOUND) {
        setSoundOn(!soundOn());
        gameDirty = true;
    } else if (row == MENU_MUSIC) {
        setMusicOn(!musicOn());
        gameDirty = true;
    } else if (confirmNewGame) {
        open = false;
        newGame();
    } else {
        confirmNewGame = true;
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

void drawMenu() {
    fillBox(0, 0, SCREEN_W, FONT_H, true);
    textReverse(true);
    drawText(1, 0, fxd::uMenu);
    textReverse(false);

    for (uint8_t r = 0; r < MENU_ROWS; r++) {
        int16_t y = FONT_H + r * FONT_H;
        bool selected = r == row;
        if (selected) {
            fillBox(0, y, SCREEN_W, FONT_H, true);
        }
        textReverse(selected);
        if (r == MENU_NEW_GAME && selected && confirmNewGame) {
            drawText(FONT_W, y, fxd::uSure); // "Sure? B again"
            drawMoreChar(BTN_DO_CHAR);
            drawMore(fxd::uAgain);
        } else {
            drawText(FONT_W, y, FX::readIndexedUInt24(fxd::menuNames, r));
        }
        if (r >= MENU_ALT && r <= MENU_MUSIC) {
            bool on = r == MENU_ALT ? altMode : r == MENU_SWAP ? swapAB : r == MENU_SOUND ? soundOn() : musicOn();
            drawText(SCREEN_W - 4 * FONT_W, y, on ? fxd::uOn : fxd::uOff);
        }
        textReverse(false);
    }

    drawTextRam(1, SCREEN_H - FONT_H, "");
    drawMoreChar(BTN_DO_CHAR);
    drawMore(fxd::uOk);
    drawMoreChar(BTN_TURN_CHAR);
    drawMore(fxd::sClose);
}
