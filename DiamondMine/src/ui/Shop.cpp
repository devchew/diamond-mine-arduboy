#include "Shop.h"
#include "Dialog.h"
#include "Text.h"
#include "Ui.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

// The rows, top to bottom: what is for sale, then the menu.
enum ShopRow : uint8_t {
    ROW_BELT,
    ROW_SPLITTER,
    ROW_DRILL,
    ROW_SMELTER,
    ROW_CRUSHER,
    ROW_DYNAMITE,
    ROW_SPEED,
    ROW_LAND,
    ROW_SAVE, // the menu: fxd::menuNames from here
    ROW_ALT,
    ROW_SWAP,
    ROW_SOUND,
    ROW_MUSIC,
    ROW_NEW_GAME,
    SHOP_ROWS
};
static const uint8_t ROW_ENTITIES[ROW_DYNAMITE] PROGMEM = {ENTITY_CONVEYOR, ENTITY_SPLITTER, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_CRUSHER};
#define SHOP_VISIBLE 7
#define LIST_TOP 11 // the first row's text; a row is 8 px
#define LIST_H 53   // the scroll bar's track

static bool open = false;
static uint8_t row = 0;
static uint8_t firstRow = 0; // the top row on screen
static uint8_t flash = 0;    // frames left of "BOUGHT!" / "TOO DEAR" on the row
static bool flashOk = false;
static bool confirmNewGame = false; // BTN_DO pressed once on "NEW GAME": the next one starts over

static uint8_t rowEntity(uint8_t r) {
    return pgm_read_byte(&ROW_ENTITIES[r]);
}

bool shopOpen() {
    return open;
}

void openShop() {
    open = true;
    sfx(Sfx::Open);
    flash = 0;
    confirmNewGame = false;
}

static void closeShop() {
    open = false;
    sfx(Sfx::Close);
}

// Whether the row sells anything now (the shop opens with the first money; the menu rows always work).
static bool rowOpen(uint8_t r) {
    if (r >= ROW_SAVE) {
        return true;
    }
    if (!shopUnlocked) {
        return false;
    }
    switch (r) {
    case ROW_DYNAMITE:
        return dynamiteUnlocked();
    case ROW_SPEED:
        return beltUpgradeUnlocked() && beltUpgradeForSale();
    case ROW_LAND:
        return landForSale();
    default:
        return entityUnlocked(rowEntity(r));
    }
}

static uint16_t rowPrice(uint8_t r) {
    return r == ROW_LAND ? landPrice() : r == ROW_SPEED ? beltUpgradePrice() : r == ROW_DYNAMITE ? dynamitePrice() : entityPrice(rowEntity(r));
}

static void pickMenuRow() {
    if (row == ROW_NEW_GAME) {
        if (confirmNewGame) {
            open = false;
            newGame();
        }
        confirmNewGame = !confirmNewGame;
        sfx(Sfx::Pick);
        return;
    }
    if (row == ROW_SAVE) {
        saveGameNow();
        open = false;
        dialogToast(fxd::tSaved);
    } else if (row == ROW_ALT || row == ROW_SWAP) {
        bool &on = row == ROW_ALT ? altMode : swapAB;
        on = !on;
        gameDirty = true; // kept with the game
    } else if (row == ROW_SOUND) {
        setSoundOn(!soundOn());
        gameDirty = true;
    } else {
        setMusicOn(!musicOn());
        gameDirty = true;
    }
    sfx(Sfx::Pick); // last: heard when the sound has just come on
}

void updateShop() {
    if (flash) {
        flash--;
    }
    if (arduboy.justPressed(BTN_TURN)) {
        closeShop();
        requestSave(); // a good moment: what was bought is kept
        return;
    }
    uint8_t dir = uiDpad(false);
    if (dir == 0 || dir == 2) {
        if (dir == 2 && row < SHOP_ROWS - 1) {
            row++;
        } else if (dir == 0 && row > 0) {
            row--;
        }
        if (row < firstRow) {
            firstRow = row;
        }
        if (row >= firstRow + SHOP_VISIBLE) {
            firstRow = row - SHOP_VISIBLE + 1;
        }
        confirmNewGame = false;
        flash = 0;
        sfx(Sfx::Cursor);
    }
    if (!arduboy.justPressed(BTN_DO)) {
        return;
    }
    if (row >= ROW_SAVE) {
        pickMenuRow();
        return;
    }
    bool ok = false;
    if (rowOpen(row)) {
        if (row == ROW_LAND) {
            ok = gameBuyLand();
        } else if (row == ROW_DYNAMITE) {
            ok = gameBuyDynamite();
        } else if (row == ROW_SPEED) {
            ok = gameBuyBeltUpgrade();
        } else {
            ok = gameBuyEntity(rowEntity(row));
        }
    }
    flash = FRAMES(20);
    flashOk = ok;
    sfx(!ok ? Sfx::Deny : row == ROW_LAND ? Sfx::Land : Sfx::Buy);
}

// "$n" with its right end at `right`; returns its left edge.
static int16_t drawPrice(int16_t right, int16_t y, uint32_t n) {
    char buf[12];
    buf[0] = '$';
    fmtInt(buf + 1, n);
    int16_t x = right - textWidth(buf);
    drawTextRam(x, y, buf);
    return x;
}

static void drawOnOff(int16_t y, bool on) {
    drawText(on ? 113 : 109, y, on ? fxd::uOn : fxd::uOff);
}

static void drawRow(uint8_t r, int16_t y) {
    if (r >= ROW_SAVE) {
        if (r == ROW_NEW_GAME && r == row && confirmNewGame) {
            drawText(4, y, fxd::uSure); // "SURE? A AGAIN: LOSE THIS MINE"
            drawMoreChar(BTN_DO_CHAR);
            drawMore(fxd::uAgain);
            return;
        }
        drawText(4, y, FX::readIndexedUInt24(fxd::menuNames, r - ROW_SAVE));
        if (r == ROW_ALT) {
            drawOnOff(y, altMode);
        } else if (r == ROW_SWAP) {
            drawOnOff(y, swapAB);
        } else if (r == ROW_SOUND) {
            drawOnOff(y, soundOn());
        } else if (r == ROW_MUSIC) {
            drawOnOff(y, musicOn());
        }
        return;
    }
    if (!rowOpen(r)) {
        uint24_t why = !shopUnlocked ? fxd::sOpensAt : r == ROW_LAND ? fxd::sAllYours : r == ROW_SPEED && beltLevel ? fxd::sBeltsTop : fxd::sLocked;
        drawText(4, y, why);
        return;
    }
    if (r == ROW_LAND) {
        drawText(4, y, fxd::sLand);
        drawTextRam(60, y, "");
        drawMoreNumber(currentMapHeight);
        drawMoreChar('/');
        drawMoreNumber(MAP_MAX_HEIGHT);
    } else if (r == ROW_SPEED) {
        drawText(4, y, fxd::sFastBelts);
    } else {
        drawText(4, y, r == ROW_DYNAMITE ? fxd::tDynamite : entityName(rowEntity(r)));
        drawTextRam(60, y, "*");
        drawMoreNumber(r == ROW_DYNAMITE ? dynamite : stock[rowEntity(r)]);
    }
    if (r == row && flash) {
        drawText(90, y, flashOk ? fxd::sBought : fxd::sNo);
        return;
    }
    uint16_t price = rowPrice(r);
    int16_t x = drawPrice(123, y, price);
    if (money < price) {
        drawTextRam(x - 6, y, "-"); // too dear for now
    }
}

void drawShop() {
    // The header: its name, the buttons, the money.
    fillBox(0, 0, SCREEN_W, 9, true);
    textReverse(true);
    drawText(3, 2, fxd::sShop);
    drawTextRam(45, 2, "");
    drawMoreChar(BTN_DO_CHAR);
    drawMore(fxd::sBuy);
    drawMoreChar(BTN_TURN_CHAR);
    drawMore(fxd::sClose);
    drawPrice(125, 2, money < 0 ? 0 : money);
    textReverse(false);

    // Where the list is: a bar on the right.
    const uint8_t barH = LIST_H * SHOP_VISIBLE / SHOP_ROWS;
    fillBox(127, LIST_TOP, 1, LIST_H, true);
    fillBox(126, LIST_TOP + firstRow * (LIST_H - barH) / (SHOP_ROWS - SHOP_VISIBLE), 2, barH, true);

    for (uint8_t i = 0; i < SHOP_VISIBLE; i++) {
        uint8_t r = firstRow + i;
        int16_t y = LIST_TOP + i * 8 - (i == SHOP_VISIBLE - 1); // the last one a pixel up, to fit
        bool selected = r == row;
        if (selected) {
            fillBox(0, y - 1, 125, 7, true);
        }
        textReverse(selected);
        drawRow(r, y);
        textReverse(false);
    }
}
