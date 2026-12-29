#pragma once
#include <stdint.h>
#include "../../config.h"
#include "../game/Items.h"

#define MAP_EMPTY 0
#define MAP_STONE 1      // rock: nothing can be built on it until dynamite blows it up
#define MAP_IRON 2       // iron ore
#define MAP_BAY 3        // loading bay: nothing can be built on it
#define MAP_BAY_DOCK 4   // loading bay dock: initEntities puts a ramp (ENTITY_RAMP) on each
#define MAP_COAL 5
#define MAP_COPPER 6
#define MAP_DIAMOND 7
#define MAP_SILVER 8     // silver ore: crusher, then smelter
#define MAP_TILE_COUNT 9 // keep = last MAP_* + 1

// The loading bay: one picture (fxd::bay, 96 x 24) over map rows 0 and 1; its bottom row has docks in
// columns LOADING_BAY_DOCK_FIRST.., where the ramps stand.
#define LOADING_BAY_ROWS 2 // map rows it takes, from the top: no machine stands there
#define LOADING_BAY_DOCK_FIRST 5
#define LOADING_BAY_DOCK_COUNT 3

// No tile map in RAM: a tile comes from the plot (PROGMEM) and the rocks blown up (a bit a cell).
extern uint8_t currentMapHeight; // rows of the plot bought so far: the cursor stays in them
#define MAP_START_HEIGHT 6       // rows owned at the start
#define MAP_LAND_STEP 2          // rows added by one land purchase
extern int16_t mapScrollY;       // the view's top edge in map pixels: eases towards mapScrollTarget in updateMap

// Map row y -> screen y in pixels, after scrolling. May be negative or below the map area.
inline int16_t mapScreenY(int8_t y) {
    return y * GRID_SIZE - mapScrollY;
}
// Whether any part of map row y is on screen.
inline bool isRowVisible(int8_t y) {
    return y * GRID_SIZE + GRID_SIZE > mapScrollY && y * GRID_SIZE < mapScrollY + MAP_PX_H;
}
// Whether row y has been bought (land beyond it is for sale and hides its ore).
inline bool isRowOwned(int8_t y) {
    return y >= 0 && y < currentMapHeight;
}
// Where the view goes for the cursor on row y: as little scrolling as keeps a row of margin around it,
// never past the top, nor more than one row (the land for sale) past the plot.
int16_t mapScrollTarget(uint8_t y);

void initMap();
void updateMap(uint8_t cursorRow); // once a frame: eases the view towards the cursor, which never leaves the screen
// The loading bay, the tiles (not under the machines: they are drawn over black) and the land for sale.
void drawMap();

// Tile at (x, y); MAP_EMPTY outside the map.
uint8_t getTileAt(int8_t x, int8_t y);
uint24_t mapTileName(uint8_t tileType); // in the FX data
// Item a drill mines from a tile of this type; ITEM_NONE if there is nothing to mine.
uint8_t mapTileOre(uint8_t tileType);

// Blows up the rock at (x, y): it becomes earth. false if there is no rock.
bool mapBlast(int8_t x, int8_t y);
// The rocks blown up so far, a bit a cell (y * MAP_TILES_WIDTH + x), for the save.
#define MAP_BLAST_BYTES ((MAP_TILES_WIDTH * MAP_MAX_HEIGHT + 7) / 8)
void mapGetBlasted(uint8_t bits[MAP_BLAST_BYTES]);
// After initMap: blows those rocks up again.
void mapSetBlasted(const uint8_t bits[MAP_BLAST_BYTES]);
