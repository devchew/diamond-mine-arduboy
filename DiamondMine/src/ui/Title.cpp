#include "Title.h"
#include "Text.h"
#include "../../config.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
#include "../game/SaveGame.h"
#include "../game/Sounds.h"
#include "../map/Map.h"

#define TITLE_SCROLL 1       // the map's first row on screen: the loading bay's docks, its roof is cut off
#define TITLE_OWNED_ROWS 7   // below: land not bought yet, with a fence
#define WARM_UP_FRAMES FRAMES(1200) // the mine has run this long when it shows, so its belts are full

static bool open = false;
static bool canContinue = false;

struct TitleCell {
    uint8_t x, y;
    uint8_t what; // ENTITY_*
    uint8_t direction;
};

// Silver, split in two: the upper half goes as it is, the lower one is crushed, then smelted. They meet on
// the way up to the ramp. The ground under them is the title's plot (setTitleMap).
static const TitleCell MACHINES[] PROGMEM = {
    {1, 5, ENTITY_DRILL, 1},
    {2, 5, ENTITY_CONVEYOR, 1},
    {3, 5, ENTITY_SPLITTER, 1},
    // the upper line
    {3, 4, ENTITY_CONVEYOR, 1},
    {4, 4, ENTITY_CONVEYOR, 1},
    {5, 4, ENTITY_CONVEYOR, 1},
    {6, 4, ENTITY_CONVEYOR, 1},
    // the lower line
    {3, 6, ENTITY_CONVEYOR, 1},
    {4, 6, ENTITY_CRUSHER, 1},
    {5, 6, ENTITY_CONVEYOR, 1},
    {6, 6, ENTITY_SMELTER, 1},
    // up to the ramp
    {7, 6, ENTITY_CONVEYOR, 0},
    {7, 5, ENTITY_CONVEYOR, 0},
    {7, 4, ENTITY_CONVEYOR, 0},
    {7, 3, ENTITY_CONVEYOR, 0},
    {7, 2, ENTITY_CONVEYOR, 0},
};

void openTitle(bool hasSave) {
    open = true;
    canContinue = hasSave;
    altMode = false; // no progress bars here; startGame loads the setting again

    initMap();
    setTitleMap();
    mapOffset = TITLE_SCROLL;
    mapScrollY = TITLE_SCROLL * GRID_SIZE;
    currentMapHeight = TITLE_OWNED_ROWS;
    initEntities(); // the ramps too
    for (const TitleCell &m : MACHINES) {
        placeEntity(pgm_read_byte(&m.x), pgm_read_byte(&m.y), pgm_read_byte(&m.what), pgm_read_byte(&m.direction));
    }
    for (uint16_t i = 0; i < WARM_UP_FRAMES; i++) {
        updateEntities();
    }
}

bool titleOpen() {
    return open;
}

void updateTitle() {
    if (arduboy.justPressed(A_BUTTON | B_BUTTON)) {
        open = false;
        startGame();
        sfx(Sfx::Open);
    }
}

void drawTitle() {
    drawMap();
    drawEntities();
    drawBay(); // the land below TITLE_OWNED_ROWS is for sale: drawMap fences it off

    // The right half: the diamond, the name, what a button does.
    arduboy.drawFastVLine(MAP_PX_W, 0, SCREEN_H, WHITE);
    FX::drawBitmap(MAP_PX_W + (SCREEN_W - MAP_PX_W - fxd::gemWidth) / 2, 4, fxd::gem, 0, dbmMasked);
    drawText(MAP_PX_W + 11, 20, fxd::tTitle);
    drawTextRam(PANEL_X + 1, SCREEN_H - FONT_H - 4, "");
    drawMoreChar(BTN_DO_CHAR);
    drawMore(canContinue ? fxd::tContinue : fxd::tStart);
}
