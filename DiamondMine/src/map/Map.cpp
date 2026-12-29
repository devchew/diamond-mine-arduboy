#include "Map.h"
#include "../ui/Text.h"

// The plot, top to bottom, one row of MAP_TILES_WIDTH a line. The loading bay's rows are left
// empty here: getTileAt puts it in. Poorer ore near the top, the diamonds at the far end.
//   . earth   s stone   c coal   i iron ore   p copper ore   v silver ore   d diamonds
static const char PLOT[MAP_MAX_HEIGHT][MAP_TILES_WIDTH] PROGMEM = {
    {'.', '.', '.', '.', '.', '.', '.', '.'}, //  0 loading bay
    {'.', '.', '.', '.', '.', '.', '.', '.'}, //  1 loading bay (docks)
    {'.', '.', '.', '.', '.', '.', '.', '.'}, //  2
    {'.', 'c', '.', '.', '.', '.', 'c', '.'}, //  3
    {'.', '.', '.', '.', '.', '.', 's', '.'}, //  4
    {'.', '.', 'c', '.', '.', 'i', '.', '.'}, //  5   end of the starting plot (MAP_START_HEIGHT)
    {'.', 's', '.', '.', '.', '.', 'c', '.'}, //  6
    {'.', 'i', '.', '.', '.', '.', '.', 'p'}, //  7   first copper
    {'.', '.', '.', '.', 'i', '.', '.', '.'}, //  8
    {'.', 'p', '.', '.', '.', '.', 's', '.'}, //  9
    {'.', '.', 's', '.', 'p', '.', '.', '.'}, // 10
    {'.', 'i', '.', '.', '.', '.', 'i', '.'}, // 11
    {'.', '.', '.', '.', 's', '.', '.', '.'}, // 12
    {'.', 'p', '.', '.', 'i', '.', '.', 's'}, // 13
    {'.', '.', 'c', '.', '.', '.', 'p', '.'}, // 14
    {'s', '.', '.', '.', '.', 'i', '.', '.'}, // 15
    {'.', 'p', '.', 's', '.', '.', '.', '.'}, // 16
    {'.', '.', '.', 'i', '.', '.', 'v', '.'}, // 17   first silver
    {'.', 's', '.', '.', '.', '.', 's', '.'}, // 18
    {'.', '.', 'v', '.', 'i', '.', '.', '.'}, // 19
    {'.', 'v', '.', '.', '.', '.', 's', '.'}, // 20
    {'.', '.', '.', 's', '.', '.', 'v', '.'}, // 21
    {'.', 'd', '.', '.', '.', '.', 's', '.'}, // 22
    {'.', '.', '.', 'd', '.', '.', 'd', '.'}, // 23
};

// The title's plot: the same loading bay, earth and a few deposits under its little mine (Title.cpp).
struct TitleTile {
    uint8_t x, y, tile;
};
static const TitleTile TITLE_TILES[] PROGMEM = {
    {0, 3, MAP_SILVER}, {2, 4, MAP_COPPER}, {1, 5, MAP_SILVER}, {4, 5, MAP_IRON}, {6, 3, MAP_DIAMOND},
};

uint8_t currentMapHeight = MAP_START_HEIGHT;
uint8_t mapOffset = 0;
int16_t mapScrollY = 0;
static uint8_t blasted[MAP_BLAST_BYTES];
static bool titleMap = false;

// Each frame the view covers 1/SCROLL_EASE of the way left (at least 1 px): fast at first, then easing in.
#define SCROLL_EASE (FPS == 60 ? 4 : 2)

static uint8_t plotTile(char c) {
    return c == 's' ? MAP_STONE : c == 'c' ? MAP_COAL : c == 'i' ? MAP_IRON : c == 'p' ? MAP_COPPER : c == 'd' ? MAP_DIAMOND : c == 'v' ? MAP_SILVER : MAP_EMPTY;
}

static uint8_t plotAt(uint8_t x, uint8_t y) {
    return plotTile(pgm_read_byte(&PLOT[y][x]));
}

static bool isBlasted(uint8_t i) {
    return blasted[i >> 3] & (1 << (i & 7));
}

void initMap() {
    currentMapHeight = MAP_START_HEIGHT;
    mapOffset = 0;
    mapScrollY = 0;
    titleMap = false;
    memset(blasted, 0, sizeof(blasted));
}

void setTitleMap() {
    titleMap = true;
}

uint8_t getTileAt(int8_t x, int8_t y) {
    if (x < 0 || x >= MAP_TILES_WIDTH || y < 0 || y >= MAP_MAX_HEIGHT) {
        return MAP_EMPTY;
    }
    if (y < LOADING_BAY_ROWS) {
        return y == LOADING_BAY_ROWS - 1 && x >= LOADING_BAY_DOCK_FIRST && x < LOADING_BAY_DOCK_FIRST + LOADING_BAY_DOCK_COUNT ? MAP_BAY_DOCK : MAP_BAY;
    }
    if (titleMap) {
        for (const TitleTile &t : TITLE_TILES) {
            if (pgm_read_byte(&t.x) == x && pgm_read_byte(&t.y) == y) {
                return pgm_read_byte(&t.tile);
            }
        }
        return MAP_EMPTY;
    }
    uint8_t tile = plotAt(x, y);
    if (tile == MAP_STONE && isBlasted(y * MAP_TILES_WIDTH + x)) {
        return MAP_EMPTY;
    }
    return tile;
}

void updateMap() {
    int16_t diff = mapOffset * GRID_SIZE - mapScrollY;
    if (diff == 0) {
        return;
    }
    int16_t step = diff / SCROLL_EASE;
    if (step == 0) {
        step = diff > 0 ? 1 : -1;
    }
    mapScrollY += step;
}

void drawLockedLand(int16_t y, int16_t h, bool fence) {
    for (int16_t ty = y; ty < y + h; ty += GRID_SIZE) {
        for (uint8_t x = 0; x < MAP_PX_W; x += GRID_SIZE) {
            FX::drawBitmap(x, ty, fxd::tiles, TILE_LOCKED, dbmNormal);
        }
    }
    if (fence) {
        for (uint8_t x = 0; x < MAP_PX_W; x += 4) {
            arduboy.drawFastHLine(x, y, 3, WHITE);
        }
    }
}

void drawMap() {
    int8_t firstRow = mapScrollY / GRID_SIZE;
    int8_t lastRow = (mapScrollY + MAP_PX_H - 1) / GRID_SIZE;
    if (lastRow >= MAP_MAX_HEIGHT) {
        lastRow = MAP_MAX_HEIGHT - 1;
    }
    for (int8_t j = firstRow < LOADING_BAY_ROWS ? LOADING_BAY_ROWS : firstRow; j <= lastRow; j++) {
        int16_t y = mapScreenY(j);
        if (!isRowOwned(j)) {
            // Land not bought yet: its ore stays hidden. A fence on its top edge, and a sign.
            drawLockedLand(y, GRID_SIZE, j == currentMapHeight);
            continue;
        }
        for (uint8_t i = 0; i < MAP_TILES_WIDTH; i++) {
            FX::drawBitmap(i * GRID_SIZE, y, fxd::tiles, getTileAt(i, j), dbmNormal);
        }
    }
    if (currentMapHeight < MAP_MAX_HEIGHT && isRowVisible(currentMapHeight) && !titleMap) {
        int16_t y = mapScreenY(currentMapHeight) + 2;
        fillBox(6, y - 1, 52, 10, false);
        FX::setCursor(8, y);
        FX::drawString(fxd::tForSale);
    }
}

void drawBay() {
    FX::drawBitmap(0, -mapScrollY, fxd::bay, 0, dbmMasked);
}

void scrollToRow(uint8_t y) {
    int8_t offset = mapOffset;
    if ((int8_t)y < offset + SCROLL_MARGIN) {
        offset = y - SCROLL_MARGIN;
    } else if (y >= offset + MAP_ROWS_ON_SCREEN - SCROLL_MARGIN) {
        offset = y - MAP_ROWS_ON_SCREEN + SCROLL_MARGIN + 1;
    }
    // Never past the top, nor more than one row (the land for sale) past the plot: at its edges the margin disappears.
    int8_t bottom = currentMapHeight < MAP_MAX_HEIGHT ? currentMapHeight + 1 : MAP_MAX_HEIGHT;
    int8_t maxOffset = bottom - MAP_ROWS_ON_SCREEN;
    if (offset > maxOffset) {
        offset = maxOffset;
    }
    if (offset < 0) {
        offset = 0;
    }
    mapOffset = offset;
}

uint24_t mapTileName(uint8_t tileType) {
    return FX::readIndexedUInt24(fxd::tileNames, tileType < MAP_TILE_COUNT ? tileType : 0);
}

bool mapBlast(int8_t x, int8_t y) {
    if (getTileAt(x, y) != MAP_STONE) {
        return false;
    }
    uint8_t i = y * MAP_TILES_WIDTH + x;
    blasted[i >> 3] |= 1 << (i & 7);
    return true;
}

void mapGetBlasted(uint8_t bits[MAP_BLAST_BYTES]) {
    memcpy(bits, blasted, MAP_BLAST_BYTES);
}

void mapSetBlasted(const uint8_t bits[MAP_BLAST_BYTES]) {
    // Only rocks of the plot: a bit anywhere else means nothing.
    for (uint8_t i = 0; i < MAP_TILES_WIDTH * MAP_MAX_HEIGHT; i++) {
        if ((bits[i >> 3] & (1 << (i & 7))) && plotAt(i % MAP_TILES_WIDTH, i / MAP_TILES_WIDTH) == MAP_STONE) {
            blasted[i >> 3] |= 1 << (i & 7);
        }
    }
}

// By MAP_*: what a drill mines there.
static const uint8_t TILE_ORES[MAP_TILE_COUNT] PROGMEM = {
    ITEM_NONE, ITEM_NONE, ITEM_IRON_ORE, ITEM_NONE, ITEM_NONE, ITEM_COAL, ITEM_COPPER_ORE, ITEM_DIAMOND, ITEM_SILVER_ORE,
};

uint8_t mapTileOre(uint8_t tileType) {
    return tileType < MAP_TILE_COUNT ? pgm_read_byte(&TILE_ORES[tileType]) : ITEM_NONE;
}
