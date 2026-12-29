#include "Map.h"
#include "../entities/Entity.h"
#include "../game/Game.h"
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

uint8_t currentMapHeight = MAP_START_HEIGHT;
int16_t mapScrollY = 0;
static uint8_t blasted[MAP_BLAST_BYTES];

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
    mapScrollY = 0;
    memset(blasted, 0, sizeof(blasted));
}

uint8_t getTileAt(int8_t x, int8_t y) {
    if (x < 0 || x >= MAP_TILES_WIDTH || y < 0 || y >= MAP_MAX_HEIGHT) {
        return MAP_EMPTY;
    }
    if (y < LOADING_BAY_ROWS) {
        return y == LOADING_BAY_ROWS - 1 && x >= LOADING_BAY_DOCK_FIRST && x < LOADING_BAY_DOCK_FIRST + LOADING_BAY_DOCK_COUNT ? MAP_BAY_DOCK : MAP_BAY;
    }
    uint8_t tile = plotAt(x, y);
    if (tile == MAP_STONE && isBlasted(y * MAP_TILES_WIDTH + x)) {
        return MAP_EMPTY;
    }
    return tile;
}

int16_t mapScrollTarget(uint8_t y) {
    int16_t s = mapScrollY;
    int16_t top = (y - 1) * GRID_SIZE, bottom = (y + 2) * GRID_SIZE - MAP_PX_H; // a row of margin each way
    if (s < bottom) {
        s = bottom;
    }
    if (s > top) {
        s = top;
    }
    int16_t max = (currentMapHeight < MAP_MAX_HEIGHT ? currentMapHeight + 1 : MAP_MAX_HEIGHT) * GRID_SIZE - MAP_PX_H;
    if (s > max) {
        s = max;
    }
    return s < 0 ? 0 : s;
}

void updateMap(uint8_t cursorRow) {
    int16_t left = mapScrollTarget(cursorRow) - mapScrollY;
    // Half the way a frame, three quarters when far behind (a held D-pad), at least a pixel.
    int16_t step = left > GRID_SIZE || left < -GRID_SIZE ? left * 3 / 4 : left / 2;
    mapScrollY += step ? step : (left > 0) - (left < 0);
    int16_t top = cursorRow * GRID_SIZE, least = top + GRID_SIZE - MAP_PX_H; // the cursor itself never leaves the screen
    if (mapScrollY < least) {
        mapScrollY = least;
    }
    if (mapScrollY > top) {
        mapScrollY = top;
    }
}

// Frames of fxd::tiles by MAP_*: 0-3 are earth (one picked by the cell), 0xFF nothing (the bay draws itself).
static const uint8_t TILE_FRAMES[MAP_TILE_COUNT] PROGMEM = {0, 4, 5, 0xFF, 0xFF, 6, 7, 8, 9};

// Land not bought yet: dots, a dashed edge on top of every row, and the price on the first one.
static void drawLockedRow(int8_t row, int16_t y) {
    uint8_t odd = (row & 1) * 2;
    for (uint8_t x = 0; x < MAP_PX_W; x += 4) {
        arduboy.drawPixel(x + odd, y + 5, WHITE);
        arduboy.drawPixel(x + 2 - odd, y + 9, WHITE);
    }
    for (uint8_t x = 0; x < MAP_PX_W; x += 8) {
        arduboy.drawFastHLine(x, y, 5, WHITE);
    }
    if (row == currentMapHeight && y <= SCREEN_H - 5) {
        fillBox(26, y + 2, 45, 9, false);
        drawText(28, y + 4, fxd::tLand);
        drawMoreNumber(landPrice());
    }
}

void drawMap() {
    if (mapScrollY < LOADING_BAY_ROWS * GRID_SIZE) {
        FX::drawBitmap(0, -mapScrollY, fxd::bay, 0, dbmNormal);
    }
    int8_t firstRow = mapScrollY / GRID_SIZE;
    int8_t lastRow = (mapScrollY + MAP_PX_H - 1) / GRID_SIZE;
    if (lastRow >= MAP_MAX_HEIGHT) {
        lastRow = MAP_MAX_HEIGHT - 1;
    }
    for (int8_t j = firstRow < LOADING_BAY_ROWS ? LOADING_BAY_ROWS : firstRow; j <= lastRow; j++) {
        int16_t y = mapScreenY(j);
        if (!isRowOwned(j)) {
            drawLockedRow(j, y);
            continue;
        }
        for (uint8_t i = 0; i < MAP_TILES_WIDTH; i++) {
            if (entityAt(i, j) != NO_CELL) {
                continue; // the machine covers its cell
            }
            uint8_t tile = getTileAt(i, j);
            uint8_t frame = pgm_read_byte(&TILE_FRAMES[tile]);
            if (tile == MAP_EMPTY) {
                frame = (i * 7 + j * 5 + (i ^ j)) & 3; // a few specks of earth
            }
            if (frame != 0 && frame != 0xFF) {
                FX::drawBitmap(i * GRID_SIZE, y, fxd::tiles, frame, dbmNormal);
            }
        }
    }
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
