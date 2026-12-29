#pragma once
#include <stdint.h>
#include "../../config.h"
#include "../game/Items.h"
#include "../map/Map.h"

#define ENTITY_NONE 0
#define ENTITY_CONVEYOR 1
#define ENTITY_DRILL 2
#define ENTITY_SMELTER 3    // ore -> bars
#define ENTITY_RAMP 4       // delivers items into the loading bay
#define ENTITY_CRUSHER 5    // crushes ore that must be crushed before smelting (silver)
#define ENTITY_SPLITTER 6   // one belt in at the back, out in turn to the left and the right
#define ENTITY_TYPE_COUNT 7 // keep = last ENTITY_* + 1

#define MAX_ITEM_SLOTS 2 // item slots of a machine

// The machines live in the cells of the map, not in a list: a cell is `y * MAP_TILES_WIDTH + x`,
// and everything about its machine fits in 4 bytes: what the original kept per machine (sprite, frames,
// IO) follows from the type and the direction when it is needed. Row 0 is the bay's roof, where nothing
// stands: the arrays start at row 1 (FIRST_CELL), and a cell there is off the map for the machines.
#define CELLS (MAP_TILES_WIDTH * MAP_MAX_HEIGHT)
#define FIRST_CELL MAP_TILES_WIDTH
#define NO_CELL 0xFF
static_assert(CELLS < NO_CELL, "a cell's index is one byte");

// cellEnt: ENTITY_* in bits 0-2, the direction (0 up, 1 right, 2 down, 3 left) in bits 3-4,
// ENT_TURN: a splitter's next side (0 left, 1 right); bits 6 and 7: the high bits of the slots' directions.
#define ENT_TYPE_MASK 0x07
#define ENT_DIR_SHIFT 3
#define ENT_TURN 0x20
#define ENT_SLOT_DIR_SHIFT 6
extern uint8_t cellEnt[CELLS - FIRST_CELL];

// Two item slots a machine. A slot: its ITEM_*; its progress 0-255 (by machine: how far along a belt,
// frames of processing, ...); and for the machines that carry items like belts (conveyors, splitters,
// ramps) the direction it was moving when it came in, 0 up .. 3 left, which belts draw its path from
// (a splitter: the side it turned to). Their progress is always even (beltSpeed() is), so the low bit
// of the progress byte holds the direction's low bit; its high bit is in cellEnt.
extern uint8_t cellItems[CELLS - FIRST_CELL];       // slot 0 in bits 0-3, slot 1 in bits 4-7
extern uint8_t cellProgress[CELLS - FIRST_CELL][2]; // by slot
#define MAX_ITEM_SLOTS 2
#define BELT_END 254 // the last even progress: the exit edge of a belt

inline uint8_t &entByte(uint8_t cell) {
    return cellEnt[cell - FIRST_CELL];
}
inline uint8_t entType(uint8_t cell) {
    return entByte(cell) & ENT_TYPE_MASK;
}
inline uint8_t entDir(uint8_t cell) {
    return entByte(cell) >> ENT_DIR_SHIFT & 3;
}
inline uint8_t cellX(uint8_t cell) {
    return cell % MAP_TILES_WIDTH;
}
inline uint8_t cellY(uint8_t cell) {
    return cell / MAP_TILES_WIDTH;
}

inline uint8_t slotItem(uint8_t cell, uint8_t slot) {
    uint8_t items = cellItems[cell - FIRST_CELL];
    return slot ? items >> 4 : items & 0x0F;
}
// The whole progress byte: for processors and drills, which count frames one by one.
inline uint8_t &slotProgress(uint8_t cell, uint8_t slot) {
    return cellProgress[cell - FIRST_CELL][slot];
}
// For the belt-like machines: the progress without the direction bit, and setting it keeping that bit.
inline uint8_t beltProgress(uint8_t cell, uint8_t slot) {
    return slotProgress(cell, slot) & 0xFE;
}
inline void setBeltProgress(uint8_t cell, uint8_t slot, uint8_t progress) {
    slotProgress(cell, slot) = (progress & 0xFE) | (slotProgress(cell, slot) & 1);
}
uint8_t slotDir(uint8_t cell, uint8_t slot);
// Fills the slot: an item, the way it moves (belts) and its progress (even, for belts).
void setSlot(uint8_t cell, uint8_t slot, uint8_t itemType, uint8_t dir, uint8_t progress);
void clearSlot(uint8_t cell, uint8_t slot);
// The second slot moves up into the first, which has just gone; the second is empty after.
void shiftSlots(uint8_t cell);

// each direction is a bit, so they combine: the high 4 bits are inputs, the low 4 outputs
#define IO_IN(dir) ((uint8_t)(0x10 << (dir)))
#define IO_OUT(dir) ((uint8_t)(0x01 << (dir)))

// Step to the neighbour on side `dir`.
inline int8_t dirDX(uint8_t dir) {
    return dir == 1 ? 1 : dir == 3 ? -1 : 0;
}
inline int8_t dirDY(uint8_t dir) {
    return dir == 2 ? 1 : dir == 0 ? -1 : 0;
}

// The cell next to `cell` on side `dir`, NO_CELL past the edge of the map (or on row 0).
uint8_t neighbourCell(uint8_t cell, uint8_t dir);
// The machine's sides: which ones take items in, which ones give them out.
uint8_t entityIO(uint8_t cell);

void initEntities();
// Whether an entity of `entityType` may be built on a map tile of `tileType` (MAP_*).
bool canPlaceEntity(uint8_t tileType, uint8_t entityType);
uint24_t entityName(uint8_t entityType); // in the FX data
// Places the entity at (x, y), replacing what is there; false (and nothing done) if canPlaceEntity says no.
// It faces `direction` (0 up .. 3 left), or by default the way the last placed entity faced.
#define DIRECTION_FROM_LAST 0xFF
bool placeEntity(int8_t x, int8_t y, uint8_t entityType, uint8_t direction = DIRECTION_FROM_LAST);
void removeEntity(int8_t x, int8_t y);
// Turns the entity to face `direction` (0 up .. 3 left); its items stay. The ramps keep facing up.
void setEntityDirection(uint8_t cell, uint8_t direction);
// The machine's action: it turns clockwise (all but the ramps).
void actionEntity(uint8_t cell);
inline bool entityCanRotate(uint8_t cell) {
    return entType(cell) != ENTITY_NONE && entType(cell) != ENTITY_RAMP;
}
// The cell of the machine at (x, y), NO_CELL if there is none (or it is off the map, or on row 0).
uint8_t entityAt(int8_t x, int8_t y);
void updateEntities();
void drawEntities();

// Hands `itemType` to the neighbour on side `dir`, if `from` outputs there, the neighbour
// takes input from that side and has room. The only way items move between machines.
bool entityPush(uint8_t from, uint8_t dir, uint8_t itemType);
// Whether entityPush would take the item now, with nothing moved.
bool entityCanPush(uint8_t from, uint8_t dir, uint8_t itemType);

// Shared drawing. The belts' pattern (6 frames) rides with the items: beltPhase moves on by beltSpeed()
// each frame the mine runs, and half a cell is the pattern's period. Belts, ramps and their items line up.
extern uint8_t beltPhase;
inline uint8_t beltFrame() {
    return beltPhase * 3 / 64;
}
// The machines' two-frame animation (a drill's bit, a smelter's fire, a crusher's rollers).
inline uint8_t machineFrame() {
    return arduboy.frameCount >> 2 & 1;
}
// The centre of a belt in its cell, in pixels from the cell's top left corner (the pictures are 11 px wide).
#define CELL_MID 5
// Alt mode (altMode, Game.h) only: a progress bar along the bottom of the cell, `done` of `total`;
// and a dot in its top right corner for an output that is stuck.
void entityDrawProgress(uint8_t cell, uint16_t done, uint16_t total);
void entityDrawBlocked(uint8_t cell);
// Screen position of the cell's top left corner.
inline int16_t cellScreenX(uint8_t cell) {
    return cellX(cell) * GRID_SIZE;
}
inline int16_t cellScreenY(uint8_t cell) {
    return mapScreenY(cellY(cell));
}
// An item's picture (5 x 5, in 8 x 8 with its mask) centred on (cx, cy).
void drawItem(uint8_t itemType, int16_t cx, int16_t cy);
