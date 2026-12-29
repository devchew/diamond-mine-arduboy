#include "Ui.h"
#include "Dialog.h"
#include "Menu.h"
#include "Shop.h"
#include "Text.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

uint8_t cursorX = 6;
uint8_t cursorY = 3;
uint8_t selectedHotbarPosition = 0;

// The machines of the hotbar, in order; a slot can be picked once its machine is unlocked.
static const uint8_t HOTBAR[] PROGMEM = {ENTITY_CONVEYOR, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_SPLITTER, ENTITY_CRUSHER};
#define HOTBAR_SLOTS sizeof(HOTBAR)
#define HOTBAR_POSITION_DYNAMITE 5 // a slot of its own once the shop sells dynamite
#define HOTBAR_POSITION_DEMOLISH 6
#define HOTBAR_POSITIONS 7
// Frames of fxd::iconSprite: the machines in HOTBAR order, then these.
#define ICON_DYNAMITE 5
#define ICON_DEMOLISH 6

static uint8_t hotbarEntity(uint8_t pos) {
    return pos < HOTBAR_SLOTS ? pgm_read_byte(&HOTBAR[pos]) : ENTITY_NONE;
}

#define BLAST_FRAMES FRAMES(24)
static uint8_t blastX, blastY, blastFrames = 0; // the explosion being drawn, frames left

// Hold BTN_DO and move: a line of belts, or (on the Remove slot) a line of removals. Starts with it pressed.
static bool dragging = false;

// BTN_TURN (A) is a button and a modifier: let go on its own it turns the machine; held, left and
// right pick the machine, BTN_DO opens the shop, and held long by itself it opens the menu.
#define MENU_HOLD_FRAMES FRAMES(60) // 1 s
static bool turnHeld = false;  // pressed here, in the game: its release is ours
static bool turnCombo = false; // used as a modifier since: its release does nothing
static uint8_t turnFrames = 0;

// Holding a direction moves on by itself, faster the longer it is held.
#define REPEAT_DELAY FRAMES(16) // frames held before the first repeat
static uint8_t heldFrames[4];
static const uint8_t DIR_BUTTONS[4] PROGMEM = {UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, LEFT_BUTTON};

static bool directionFires(uint8_t dir) {
    if (!arduboy.pressed(pgm_read_byte(&DIR_BUTTONS[dir]))) {
        heldFrames[dir] = 0;
        return false;
    }
    uint8_t h = heldFrames[dir] < UINT8_MAX ? ++heldFrames[dir] : UINT8_MAX;
    if (h == 1) {
        return true; // the press itself
    }
    if (h < REPEAT_DELAY) {
        return false;
    }
    uint8_t rate = h < FRAMES(48) ? FRAMES(6) : h < FRAMES(96) ? FRAMES(4) : FRAMES(2); // 10, then 15, then 30 cells a second
    return (h - REPEAT_DELAY) % rate == 0;
}

// Moves the cursor one cell for a pressed (or held) direction; returns the direction (0 up .. 3 left)
// or 0xFF. It stops at the edges of the land owned. While dragging it moves one cell a frame, so the
// line stays in one piece.
static uint8_t updateCursor() {
    uint8_t moved = 0xFF;
    for (uint8_t dir = 0; dir < 4; dir++) {
        if (!directionFires(dir) || (dragging && moved != 0xFF)) {
            continue;
        }
        int8_t x = cursorX + dirDX(dir), y = cursorY + dirDY(dir);
        if (x < 0 || x >= MAP_TILES_WIDTH || y < 0 || y >= currentMapHeight) {
            continue;
        }
        cursorX = x;
        cursorY = y;
        moved = dir;
    }
    if (moved != 0xFF) {
        sfx(Sfx::Cursor);
    }
    scrollToRow(cursorY); // the view follows the cursor
    return moved;
}

// One step of a drag: the cursor has just moved `dir` from (fromX, fromY) while BTN_DO is held.
static void dragStep(uint8_t fromX, uint8_t fromY, uint8_t dir) {
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gameDemolish(cursorX, cursorY);
        return;
    }
    if (hotbarEntity(selectedHotbarPosition) != ENTITY_CONVEYOR) {
        return; // only belts are laid in lines (and dynamite goes one stick at a time)
    }
    // A belt on the new cell, pointing on; a belt already there is turned, any other machine is left alone.
    uint8_t here = entityAt(cursorX, cursorY);
    if (here != NO_CELL) {
        if (entType(here) == ENTITY_CONVEYOR && entDir(here) != dir) {
            setEntityDirection(here, dir);
            gameDirty = true;
        }
    } else if (gameBuild(cursorX, cursorY, ENTITY_CONVEYOR)) {
        here = entityAt(cursorX, cursorY);
        setEntityDirection(here, dir);
    }
    // The belt we came from points at the new cell, if what is there takes items from that side:
    // a belt, the back of a smelter, a ramp. Not at a drill, nor at a cell the belt could not go on.
    uint8_t side = (dir + 2) & 3; // the new cell's side facing the old one
    uint8_t prev = entityAt(fromX, fromY);
    if (here != NO_CELL && (entityIO(here) & IO_IN(side)) && prev != NO_CELL && entType(prev) == ENTITY_CONVEYOR && entDir(prev) != dir) {
        setEntityDirection(prev, dir);
        gameDirty = true;
    }
}

static bool hotbarPositionUsable(uint8_t pos) {
    if (pos < HOTBAR_SLOTS) {
        return entityUnlocked(hotbarEntity(pos));
    }
    if (pos == HOTBAR_POSITION_DYNAMITE) {
        return dynamiteUnlocked();
    }
    return pos == HOTBAR_POSITION_DEMOLISH;
}

// The next (or, `back`, the last) unlocked machine, then the demolish slot, then round again.
static void pickEntity(bool back) {
    do {
        selectedHotbarPosition = (selectedHotbarPosition + (back ? HOTBAR_POSITIONS - 1 : 1)) % HOTBAR_POSITIONS;
    } while (!hotbarPositionUsable(selectedHotbarPosition));
    sfx(Sfx::Pick);
}

// BTN_TURN as a button and a modifier. True while it is held for one: the rest of the controls wait.
static bool updateTurn() {
    if (arduboy.justPressed(BTN_TURN)) {
        turnHeld = true;
        turnCombo = false;
        turnFrames = 0;
    }
    if (!turnHeld) {
        return false;
    }
    if (!arduboy.pressed(BTN_TURN)) {
        turnHeld = false;
        if (!turnCombo) { // let go on its own: turn the machine under the cursor
            uint8_t cell = entityAt(cursorX, cursorY);
            if (cell != NO_CELL && entityCanRotate(cell)) {
                sfx(Sfx::Rotate);
                actionEntity(cell);
                gameDirty = true; // turned
            }
        }
        return false;
    }
    if (turnFrames < UINT8_MAX) {
        turnFrames++;
    }
    if (arduboy.justPressed(LEFT_BUTTON | RIGHT_BUTTON)) {
        turnCombo = true;
        pickEntity(arduboy.justPressed(LEFT_BUTTON));
    } else if (arduboy.justPressed(UP_BUTTON | DOWN_BUTTON)) {
        turnCombo = true;
    }
    if (arduboy.pressed(BTN_DO) && !turnCombo) { // A + B, in either order
        turnCombo = true;
        dragging = false;
        if (shopUnlocked) {
            openShop();
        }
    }
    if (!turnCombo && turnFrames >= MENU_HOLD_FRAMES) {
        turnCombo = true;
        openMenu();
    }
    return true;
}

static void updateSelectedEntity() {
    if (!arduboy.justPressed(BTN_DO)) {
        return;
    }
    dragging = true; // until it is let go
    if (selectedHotbarPosition == HOTBAR_POSITION_DEMOLISH) {
        gameDemolish(cursorX, cursorY);
    } else if (selectedHotbarPosition == HOTBAR_POSITION_DYNAMITE) {
        if (gameBlast(cursorX, cursorY)) {
            blastX = cursorX;
            blastY = cursorY;
            blastFrames = BLAST_FRAMES;
        }
    } else {
        gameBuild(cursorX, cursorY, hotbarEntity(selectedHotbarPosition));
    }
}

void initUi() {
    selectedHotbarPosition = 0; // Start with conveyor selected
    cursorX = 6;                // over the first coal, below a ramp
    cursorY = 3;
    dragging = false;
    turnHeld = false;
}

void updateUi() {
    if (dialogActive() || menuOpen() || shopOpen()) {
        dragging = false;
        turnHeld = false; // a press there is not ours when it is let go
        if (dialogActive()) {
            updateDialog();
        } else if (menuOpen()) {
            updateMenu();
        } else {
            updateShop();
        }
        return;
    }
    if (updateTurn() || menuOpen() || shopOpen()) {
        return;
    }
    if (dragging && !arduboy.pressed(BTN_DO)) {
        dragging = false;
    }
    uint8_t fromX = cursorX, fromY = cursorY;
    uint8_t moved = updateCursor();
    if (dragging && moved != 0xFF) {
        dragStep(fromX, fromY, moved);
        return;
    }
    updateSelectedEntity();
}

// The mine keeps working while the shop is open; a message or the menu stops it.
bool uiPaused() {
    return dialogActive() || menuOpen();
}

// A flash and rings growing out of the cell blown up.
static void drawBlast() {
    if (blastFrames == 0) {
        return;
    }
    blastFrames--;
    uint8_t t = (BLAST_FRAMES - blastFrames) * (60 / FPS); // 2 .. 24, as the original's frames at 60
    int16_t cx = blastX * GRID_SIZE + GRID_SIZE / 2, cy = mapScreenY(blastY) + GRID_SIZE / 2;
    if (t < 6) {
        arduboy.fillCircle(cx, cy, 1 + t, WHITE);
    }
    arduboy.drawCircle(cx, cy, 2 + t / 2, WHITE);
    if (t > 4) {
        arduboy.drawCircle(cx, cy, t / 4, BLACK);
    }
    fillBox(MAP_PX_W, 0, SCREEN_W - MAP_PX_W, SCREEN_H, false); // not over the panel
}

// A frame around the cell, white outside and black inside so it shows on anything; it blinks.
static void drawCursor() {
    if ((arduboy.frameCount / FRAMES(8)) % 4 == 3 && !dragging) { // hidden a quarter of the time
        return;
    }
    int16_t x = cursorX * GRID_SIZE, y = mapScreenY(cursorY);
    arduboy.drawRect(x, y, GRID_SIZE, GRID_SIZE, WHITE);
    arduboy.drawRect(x + 1, y + 1, GRID_SIZE - 2, GRID_SIZE - 2, BLACK);
}

// What is under the cursor: the machine and the ground it stands on, two lines at the panel's foot.
static void drawInfo() {
    uint8_t tile = getTileAt(cursorX, cursorY);
    uint8_t cell = entityAt(cursorX, cursorY);
    const int16_t y = SCREEN_H - 2 * FONT_H;
    if (cell != NO_CELL && entType(cell) == ENTITY_RAMP) {
        drawText(PANEL_X, y, fxd::tRampInfo);
    } else if (cell != NO_CELL) {
        drawText(PANEL_X, y, entityName(entType(cell)));
        if (tile != MAP_EMPTY) {
            drawText(PANEL_X, y + FONT_H, mapTileName(tile));
        }
    } else if (tile != MAP_EMPTY) {
        drawText(PANEL_X, y, mapTileName(tile)); // plain earth: nothing worth saying
    }
}

// The panel on the right: money, the machine B builds and how many are left, the contract, the cell.
static void drawPanel() {
    // The buffer is cleared after every frame, and nothing of the map reaches past this line.
    arduboy.drawFastVLine(MAP_PX_W, 0, SCREEN_H, WHITE);

    char buf[16];
    fmtCash(buf, money);
    drawTextRam(PANEL_X, 0, buf);

    // The pick: its icon, the stock, its name; "<>" says A + left / right picks another.
    const int16_t y = FONT_H + 2;
    uint8_t pos = selectedHotbarPosition;
    uint8_t icon = pos < HOTBAR_SLOTS ? pos : pos == HOTBAR_POSITION_DYNAMITE ? ICON_DYNAMITE : ICON_DEMOLISH;
    FX::drawBitmap(PANEL_X, y, fxd::iconSprite, icon, dbmNormal);
    if (pos != HOTBAR_POSITION_DEMOLISH) {
        drawTextRam(PANEL_X + GRID_SIZE + 3, y, "x");
        drawMoreNumber(pos == HOTBAR_POSITION_DYNAMITE ? dynamite : stock[hotbarEntity(pos)]);
    }
    drawTextRam(SCREEN_W - 2 * FONT_W, y, "<>");
    uint24_t name = pos < HOTBAR_SLOTS ? entityName(hotbarEntity(pos)) : pos == HOTBAR_POSITION_DYNAMITE ? fxd::tDynamite : fxd::tRemove;
    drawText(PANEL_X, y + FONT_H + 1, name);

    if (contractActive()) {
        const int16_t cy = 3 * FONT_H + 5;
        arduboy.drawFastHLine(MAP_PX_W, cy - 2, SCREEN_W - MAP_PX_W, WHITE);
        drawText(PANEL_X, cy, itemName(contractItem()));
        drawTextRam(PANEL_X, cy + FONT_H, "");
        drawMoreNumber(contractDelivered());
        drawMoreChar('/');
        drawMoreNumber(contractAmount());
    }
    drawInfo();
}

void drawUi() {
    if (dialogActive()) {
        drawDialog(); // the whole screen
        return;
    }
    if (shopOpen()) {
        drawShop();
        return;
    }
    if (menuOpen()) {
        drawMenu();
        return;
    }
    drawMap();
    drawEntities();
    drawBay();
    drawBlast();
    drawCursor();
    drawPanel();
    drawToast(mapScreenY(cursorY) < SCREEN_H / 2); // away from the cursor
}
