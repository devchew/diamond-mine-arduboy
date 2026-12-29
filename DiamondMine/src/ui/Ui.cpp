#include "Ui.h"
#include "Dialog.h"
#include "Shop.h"
#include "Text.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

uint8_t cursorX = 6;
uint8_t cursorY = 3;
uint8_t selectedTool = 0;

// The tools, in the order BTN_TURN + left / right goes through them (only the unlocked ones), and the
// frames of fxd::iconSprite. The machines first, by the entity each one builds.
#define TOOL_DYNAMITE 5
#define TOOL_REMOVE 6
#define TOOL_COUNT 7
static const uint8_t TOOL_ENTITIES[TOOL_DYNAMITE] PROGMEM = {ENTITY_CONVEYOR, ENTITY_SPLITTER, ENTITY_DRILL, ENTITY_SMELTER, ENTITY_CRUSHER};

static uint8_t toolEntity(uint8_t tool) {
    return tool < TOOL_DYNAMITE ? pgm_read_byte(&TOOL_ENTITIES[tool]) : ENTITY_NONE;
}

#define BLAST_FRAMES FRAMES(24)
static uint8_t blastX, blastY, blastFrames = 0; // the explosion being drawn, frames left

// Hold BTN_DO and move: a line of belts, or (with Remove) a line of removals. Starts with it pressed.
static bool dragging = false;

// BTN_TURN is a button and a modifier: tapped, it turns the machine under the cursor (on empty ground:
// the next tool); held, left and right pick the tool; held alone for a moment, it opens the shop.
#define SHOP_HOLD_FRAMES FRAMES(30)
#define TURN_USED 0xFF
static uint8_t turnFrames = TURN_USED; // held so long; TURN_USED once it has done something

// ---- the D-pad: a press, then repeats while held ----
#define DPAD_DELAY FRAMES(15)
static uint8_t heldFrames = 0, repeats = 0;

uint8_t uiDpad(bool speedUp) {
    static const uint8_t PADS[4] PROGMEM = {UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, LEFT_BUTTON};
    if (!arduboy.pressed(UP_BUTTON) && !arduboy.pressed(RIGHT_BUTTON) && !arduboy.pressed(DOWN_BUTTON) && !arduboy.pressed(LEFT_BUTTON)) {
        heldFrames = repeats = 0;
        return NO_DIR;
    }
    if (heldFrames < UINT8_MAX) {
        heldFrames++;
    }
    // Up and down speed up, from 4 frames a row to 1; left and right stay even.
    uint8_t every = FRAMES(8);
    if (speedUp && !arduboy.pressed(LEFT_BUTTON) && !arduboy.pressed(RIGHT_BUTTON)) {
        every -= repeats < FRAMES(6) ? repeats : FRAMES(6);
    }
    bool repeat = false;
    if (heldFrames >= DPAD_DELAY + every) {
        heldFrames = DPAD_DELAY;
        if (repeats < FRAMES(6)) {
            repeats++;
        }
        repeat = true;
    }
    for (uint8_t d = 0; d < 4; d++) {
        uint8_t b = pgm_read_byte(&PADS[d]);
        if (arduboy.justPressed(b)) {
            heldFrames = 1;
            repeats = 0;
            return d;
        }
        if (repeat && arduboy.pressed(b)) {
            return d;
        }
    }
    return NO_DIR;
}

// One step of a drag: the cursor has just moved `dir` from (fromX, fromY) while BTN_DO is held.
static void dragStep(uint8_t fromX, uint8_t fromY, uint8_t dir) {
    if (selectedTool == TOOL_REMOVE) {
        gameDemolish(cursorX, cursorY);
        return;
    }
    if (toolEntity(selectedTool) != ENTITY_CONVEYOR) {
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

static bool toolUsable(uint8_t tool) {
    if (tool < TOOL_DYNAMITE) {
        return entityUnlocked(toolEntity(tool));
    }
    return tool == TOOL_REMOVE || dynamiteUnlocked();
}

// The next (or, `back`, the last) unlocked tool, round and round.
static void pickTool(bool back) {
    do {
        selectedTool = (selectedTool + (back ? TOOL_COUNT - 1 : 1)) % TOOL_COUNT;
    } while (!toolUsable(selectedTool));
    sfx(Sfx::Pick);
}

static void useTool() {
    if (selectedTool == TOOL_REMOVE) {
        gameDemolish(cursorX, cursorY);
    } else if (selectedTool == TOOL_DYNAMITE) {
        if (gameBlast(cursorX, cursorY)) {
            blastX = cursorX;
            blastY = cursorY;
            blastFrames = BLAST_FRAMES;
        }
    } else {
        gameBuild(cursorX, cursorY, toolEntity(selectedTool));
    }
}

void initUi() {
    selectedTool = 0;
    cursorX = 6; // over the first coal, below a ramp
    cursorY = 3;
    dragging = false;
    turnFrames = TURN_USED;
    blastFrames = 0;
}

static void updateMine() {
    uint8_t dir = uiDpad(!dragging);

    // BTN_TURN: held, it picks the tool or opens the shop; tapped, it turns.
    if (arduboy.justPressed(BTN_TURN)) {
        turnFrames = 0;
    }
    if (arduboy.pressed(BTN_TURN)) {
        dragging = false;
        if (dir == 1 || dir == 3) {
            pickTool(dir == 3);
            turnFrames = TURN_USED;
        }
        if (turnFrames != TURN_USED && ++turnFrames == SHOP_HOLD_FRAMES) {
            turnFrames = TURN_USED;
            openShop();
        }
        return;
    }
    if (arduboy.justReleased(BTN_TURN) && turnFrames != TURN_USED) {
        turnFrames = TURN_USED;
        uint8_t cell = entityAt(cursorX, cursorY);
        if (cell != NO_CELL && entityCanRotate(cell)) {
            sfx(Sfx::Rotate);
            actionEntity(cell);
            gameDirty = true; // turned
        } else {
            pickTool(false);
        }
        return;
    }

    if (!arduboy.pressed(BTN_DO)) {
        dragging = false;
    }
    if (dir != NO_DIR) {
        uint8_t fromX = cursorX, fromY = cursorY;
        int8_t x = cursorX + dirDX(dir), y = cursorY + dirDY(dir);
        if (y < 0 || y >= currentMapHeight) {
            return; // the plot ends; only left and right go round, when pressed anew
        }
        if ((dragging || heldFrames > 1) && (x < 0 || x >= MAP_TILES_WIDTH)) {
            return;
        }
        cursorX = (x + MAP_TILES_WIDTH) % MAP_TILES_WIDTH;
        cursorY = y;
        sfx(Sfx::Cursor);
        if (dragging) {
            dragStep(fromX, fromY, dir);
            return;
        }
    }
    if (arduboy.justPressed(BTN_DO)) {
        dragging = true; // until it is let go
        useTool();
    }
}

void updateUi() {
    if (dialogActive()) {
        dragging = false;
        turnFrames = TURN_USED; // a press there is not ours when it is let go
        updateDialog();
        return;
    }
    if (shopOpen()) {
        dragging = false;
        turnFrames = TURN_USED;
        updateShop();
        return;
    }
    updateMine();
}

// The mine keeps working while the shop is open; a message stops it.
bool uiPaused() {
    return dialogActive();
}

// A flash and rings growing out of the cell blown up.
static void drawBlast() {
    if (blastFrames == 0) {
        return;
    }
    blastFrames--;
    uint8_t t = (BLAST_FRAMES - blastFrames) * (60 / FPS); // 2 .. 24, as the original's frames at 60
    int16_t cx = blastX * GRID_SIZE + CELL_MID, cy = mapScreenY(blastY) + CELL_MID;
    if (t < 7) {
        arduboy.fillCircle(cx, cy, 2 + t, WHITE);
    }
    arduboy.drawCircle(cx, cy, 3 + t / 2, WHITE);
    arduboy.drawCircle(cx, cy, 2 + t / 4, WHITE);
}

// Marching ants round the cell, seen on black and on white.
static void drawCursor() {
    int16_t cx = cursorX * GRID_SIZE - 1, cy = mapScreenY(cursorY) - 1;
    uint8_t phase = arduboy.frameCount >> 2;
    for (uint8_t i = 0; i <= GRID_SIZE; i++) {
        uint8_t c = (i + phase) & 2 ? WHITE : BLACK, r = (i - phase) & 2 ? WHITE : BLACK;
        arduboy.drawPixel(cx + i, cy, c);
        arduboy.drawPixel(cx + GRID_SIZE, cy + i, c);
        arduboy.drawPixel(cx + i, cy + GRID_SIZE, r);
        arduboy.drawPixel(cx, cy + i, r);
    }
}

// The panel on the right: money, the tool and its stock, the contract, what is under the cursor.
static void drawPanel() {
    fillBox(MAP_PX_W, 0, SCREEN_W - MAP_PX_W, SCREEN_H, false); // items and blasts reach past the map
    fillBox(MAP_PX_W, 0, SCREEN_W - MAP_PX_W, 8, true);
    textReverse(true);
    drawTextRam(PANEL_X + 1, 2, "$");
    drawMoreNumber32(money < 0 ? 0 : money);
    textReverse(false);

    // The tool in a frame, its stock; "< >" while BTN_TURN is held: left and right pick another.
    arduboy.drawRect(PANEL_X, 10, 15, 15, WHITE);
    FX::drawBitmap(PANEL_X + 2, 12, fxd::iconSprite, selectedTool, dbmNormal);
    if (selectedTool != TOOL_REMOVE) {
        uint8_t n = selectedTool == TOOL_DYNAMITE ? dynamite : stock[toolEntity(selectedTool)];
        drawTextRam(n < 100 ? PANEL_X + 17 : PANEL_X + 18, 15, n < 100 ? "*" : "");
        drawMoreNumber(n);
    }
    if (arduboy.pressed(BTN_TURN)) {
        drawTextRam(PANEL_X + 18, 21, "< >");
    }
    uint24_t name = selectedTool < TOOL_DYNAMITE ? entityName(toolEntity(selectedTool)) : selectedTool == TOOL_DYNAMITE ? fxd::tDynamite : fxd::tRemove;
    drawText(PANEL_X, 27, name);

    if (contractActive()) {
        uint16_t done = contractDelivered(), total = contractAmount();
        for (uint8_t x = PANEL_X; x < SCREEN_W; x += 2) {
            arduboy.drawPixel(x, 34, WHITE);
        }
        drawText(PANEL_X, 37, itemName(contractItem()));
        drawTextRam(PANEL_X, 44, "");
        drawMoreNumber(done);
        drawMoreChar('/');
        drawMoreNumber(total);
        arduboy.drawRect(PANEL_X, 51, 31, 4, WHITE);
        fillBox(PANEL_X + 1, 52, (uint32_t)(done < total ? done : total) * 29 / total, 2, true);
    }

    // What is under the cursor: a machine to turn, or the ground.
    uint8_t cell = entityAt(cursorX, cursorY);
    if (cell != NO_CELL && entityCanRotate(cell)) {
        drawTextRam(PANEL_X, 58, "");
        drawMoreChar(BTN_TURN_CHAR);
        drawMore(fxd::tTurn);
    } else {
        drawText(PANEL_X, 58, mapTileName(getTileAt(cursorX, cursorY)));
    }
}

void drawUi() {
    if (shopOpen()) {
        drawShop(); // the whole screen
    } else {
        drawMap();
        drawEntities();
        drawBlast();
        drawCursor();
        drawPanel();
        drawToast();
    }
    drawDialog(); // over it, if one is open
}
