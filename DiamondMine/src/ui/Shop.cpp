#include "Shop.h"
#include "Text.h"
#include "../../config.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

// The rows of the shop, top to bottom.
static const uint8_t SHOP_ENTITIES[] PROGMEM = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
#define SHOP_ENTITY_COUNT ((uint8_t)sizeof(SHOP_ENTITIES)) // their icons: the same frames of fxd::iconSprite
#define SHOP_ROW_BELTS SHOP_ENTITY_COUNT
#define SHOP_ROW_DYNAMITE (SHOP_ENTITY_COUNT + 1)
#define SHOP_ROW_LAND (SHOP_ENTITY_COUNT + 2)
#define SHOP_ROWS (SHOP_ENTITY_COUNT + 3) // + faster belts, + dynamite, + land
#define ICON_BELTS 0
#define ICON_DYNAMITE 5
#define ICON_LAND 7
#define SHOP_ROW_H 16 // two lines: the name and the price, then what it is
#define SHOP_TOP FONT_H
#define SHOP_VISIBLE 3 // rows on screen at once: the list scrolls with the selection
#define SHOP_TEXT_X 11
#define SHOP_W 123     // the rows; the scroll arrows are right of them

static bool open = false;
static uint8_t row = 0;
static uint8_t firstRow = 0; // the top row on screen
static uint8_t flash = 0;    // frames left of the "bought" / "can't" flash on the row
static bool flashOk = false;

static uint8_t shopEntity(uint8_t r) {
    return pgm_read_byte(&SHOP_ENTITIES[r]);
}

bool shopOpen() {
    return open;
}

void openShop() {
    open = true;
    sfx(Sfx::Open);
    flash = 0;
}

static bool rowAvailable(uint8_t r) {
    if (r == SHOP_ROW_DYNAMITE) {
        return dynamiteUnlocked();
    }
    if (r == SHOP_ROW_BELTS) {
        return beltUpgradeUnlocked(); // at the top speed it stays, with no price
    }
    return r == SHOP_ROW_LAND ? landForSale() : entityUnlocked(shopEntity(r));
}

void updateShop() {
    if (flash) {
        flash--;
    }
    if (arduboy.justPressed(BTN_TURN)) {
        open = false;
        sfx(Sfx::Close);
        requestSave(); // a good moment: what was bought is kept
        return;
    }
    if (arduboy.justPressed(UP_BUTTON)) {
        row = row > 0 ? row - 1 : SHOP_ROWS - 1;
    }
    if (arduboy.justPressed(DOWN_BUTTON)) {
        row = row < SHOP_ROWS - 1 ? row + 1 : 0;
    }
    if (arduboy.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        sfx(Sfx::Cursor);
    }
    if (row < firstRow) {
        firstRow = row;
    } else if (row >= firstRow + SHOP_VISIBLE) {
        firstRow = row - SHOP_VISIBLE + 1;
    }
    if (arduboy.justPressed(BTN_DO)) {
        bool ok;
        if (row == SHOP_ROW_LAND) {
            ok = gameBuyLand();
            if (ok) {
                scrollToRow(currentMapHeight - 1); // show the new land when the shop closes
            }
        } else if (row == SHOP_ROW_DYNAMITE) {
            ok = gameBuyDynamite();
        } else if (row == SHOP_ROW_BELTS) {
            ok = gameBuyBeltUpgrade();
        } else {
            ok = gameBuyEntity(shopEntity(row));
        }
        flash = FRAMES(24);
        flashOk = ok;
        sfx(!ok ? Sfx::Deny : row == SHOP_ROW_LAND ? Sfx::Land : Sfx::Buy);
    }
}

static void drawRow(uint8_t r) {
    int16_t y = SHOP_TOP + (r - firstRow) * SHOP_ROW_H;
    bool selected = r == row;
    if (selected) {
        fillBox(0, y, SHOP_W, SHOP_ROW_H, true);
    }
    textReverse(selected);

    uint8_t icon = r == SHOP_ROW_LAND ? ICON_LAND : r == SHOP_ROW_DYNAMITE ? ICON_DYNAMITE : r == SHOP_ROW_BELTS ? ICON_BELTS : r;
    FX::drawBitmap(1, y + 4, fxd::iconSprite, icon, selected ? dbmReverse : dbmNormal);

    if (!rowAvailable(r)) {
        drawText(SHOP_TEXT_X, y, r == SHOP_ROW_LAND ? fxd::sSoldOut : fxd::sLocked);
        textReverse(false);
        return;
    }

    // The name and what it is.
    uint16_t price;
    if (r == SHOP_ROW_LAND) {
        drawText(SHOP_TEXT_X, y, fxd::sLand);
        price = landPrice();
        drawText(SHOP_TEXT_X, y + FONT_H, fxd::sMoreRows);
        drawMoreNumber(currentMapHeight + 1);
        drawMoreChar('-');
        drawMoreNumber(currentMapHeight + MAP_LAND_STEP);
    } else if (r == SHOP_ROW_BELTS) {
        drawText(SHOP_TEXT_X, y, fxd::sFastBelts);
        price = beltUpgradePrice();
        drawText(SHOP_TEXT_X, y + FONT_H, fxd::sSpeed);
        drawMoreNumber(beltLevel + 1);
        if (beltUpgradeForSale()) {
            drawMoreRam(" > ");
            drawMoreNumber(beltLevel + 2);
        } else {
            drawMore(fxd::sTop);
        }
    } else if (r == SHOP_ROW_DYNAMITE) {
        drawText(SHOP_TEXT_X, y, fxd::tDynamite);
        price = dynamitePrice();
        drawText(SHOP_TEXT_X, y + FONT_H, fxd::sHave);
        drawMoreNumber(dynamite);
        drawMore(fxd::sBlasts);
    } else {
        uint8_t type = shopEntity(r);
        drawText(SHOP_TEXT_X, y, entityName(type));
        price = entityPrice(type);
        drawText(SHOP_TEXT_X, y + FONT_H, fxd::sHave);
        drawMoreNumber(stock[type]);
    }

    // The price at the right end, or how the last buy went.
    if (selected && flash) {
        uint24_t said = flashOk ? fxd::sBought : fxd::sNo;
        drawText(SHOP_W - 5 * FONT_W, y, said);
    } else if (r != SHOP_ROW_BELTS || beltUpgradeForSale()) {
        char pb[12];
        fmtCash(pb, price);
        drawTextRam(SHOP_W - textWidth(pb), y, pb);
    }
    textReverse(false);
}

// A small arrow on the right edge: more rows above / below.
static void drawArrow(int16_t y, bool up) {
    for (uint8_t i = 0; i < 3; i++) {
        arduboy.drawFastHLine(SCREEN_W - 3 - i, up ? y + i : y - i, 1 + 2 * i, WHITE);
    }
}

void drawShop() {
    // The header: its name and the money.
    fillBox(0, 0, SCREEN_W, FONT_H, true);
    textReverse(true);
    drawText(1, 0, fxd::sShop);
    char buf[16];
    fmtCash(buf, money);
    drawTextRam(SCREEN_W - 1 - textWidth(buf), 0, buf);
    textReverse(false);

    for (uint8_t r = firstRow; r < SHOP_ROWS && r < firstRow + SHOP_VISIBLE; r++) {
        drawRow(r);
    }
    if (firstRow > 0) {
        drawArrow(SHOP_TOP + 1, true);
    }
    if (firstRow + SHOP_VISIBLE < SHOP_ROWS) {
        drawArrow(SHOP_TOP + SHOP_VISIBLE * SHOP_ROW_H - 2, false);
    }

    // The buttons.
    drawTextRam(1, SCREEN_H - FONT_H, "");
    drawMoreChar(BTN_DO_CHAR);
    drawMore(fxd::sBuy);
    drawMoreChar(BTN_TURN_CHAR);
    drawMore(fxd::sClose);
}
