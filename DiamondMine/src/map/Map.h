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
#define TILE_LOCKED 9    // the frame of fxd::tiles for land not bought yet

// The loading bay: one picture (fxd::bay) over map rows 0 and 1; its bottom row has docks in
// columns LOADING_BAY_DOCK_FIRST.., where the ramps stand.
#define LOADING_BAY_ROWS 2 // map rows it takes, from the top: no machine stands there
#define LOADING_BAY_DOCK_FIRST 5
#define LOADING_BAY_DOCK_COUNT 3

// No tile map in RAM: a tile comes from the plot (PROGMEM) and the rocks blown up (a bit a cell).
extern uint8_t currentMapHeight; // rows of the plot bought so far: the cursor stays in them
#define MAP_START_HEIGHT 6       // rows owned at the start
#define MAP_LAND_STEP 2          // rows added by one land purchase
extern uint8_t mapOffset;        // first visible map row once scrolling ends
extern int16_t mapScrollY;       // scroll in pixels now: slides towards mapOffset * GRID_SIZE in updateMap

// Map row y -> screen y in pixels, after scrolling. May be negative or below the map area.
inline int16_t mapScreenY(int8_t y) {
    return y * GRID_SIZE - mapScrollY;
}
// Whether any part of map row y is on screen (while scrolling, that can be one row more than fits).
inline bool isRowVisible(int8_t y) {
    return y * GRID_SIZE + GRID_SIZE > mapScrollY && y * GRID_SIZE < mapScrollY + MAP_PX_H;
}
// Whether row y has been bought (land beyond it is for sale and hides its ore).
inline bool isRowOwned(int8_t y) {
    return y >= 0 && y < currentMapHeight;
}
// Rows kept visible between the cursor and the edge of the screen when scrolling.
#define SCROLL_MARGIN 1
// Scrolls as little as possible so row y is on screen, with SCROLL_MARGIN rows around it.
void scrollToRow(uint8_t y);

void initMap();
// The title's own little plot instead of the real one (Title.cpp), until initMap.
void setTitleMap();
void updateMap();    // once a frame: moves the view a step towards mapOffset
void drawMap();      // the tiles, before the machines
void drawBay();      // the loading bay, after the machines: its doors hide the items going in
// Land not bought yet from screen row y down, h pixels; `fence`: on its top edge.
void drawLockedLand(int16_t y, int16_t h, bool fence);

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
