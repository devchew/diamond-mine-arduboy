#include "Entity.h"
#include "Behaviors.h"
#include "../game/Game.h"

uint8_t cellEnt[CELLS - FIRST_CELL];
uint8_t cellItems[CELLS - FIRST_CELL];
uint8_t cellProgress[CELLS - FIRST_CELL][2];

uint8_t slotDir(uint8_t cell, uint8_t slot) {
    return (slotProgress(cell, slot) & 1) | (entByte(cell) >> (ENT_SLOT_DIR_SHIFT + slot) & 1) << 1;
}

void setSlot(uint8_t cell, uint8_t slot, uint8_t itemType, uint8_t dir, uint8_t progress) {
    uint8_t &items = cellItems[cell - FIRST_CELL];
    items = slot ? (items & 0x0F) | itemType << 4 : (items & 0xF0) | itemType;
    slotProgress(cell, slot) = (progress & 0xFE) | (dir & 1);
    uint8_t high = 1 << (ENT_SLOT_DIR_SHIFT + slot);
    entByte(cell) = dir & 2 ? entByte(cell) | high : entByte(cell) & ~high;
}

void clearSlot(uint8_t cell, uint8_t slot) {
    setSlot(cell, slot, ITEM_NONE, 0, 0);
}

void shiftSlots(uint8_t cell) {
    setSlot(cell, 0, slotItem(cell, 1), slotDir(cell, 1), slotProgress(cell, 1));
    clearSlot(cell, 1);
}

static void clearCell(uint8_t cell, uint8_t ent) {
    entByte(cell) = ent;
    cellItems[cell - FIRST_CELL] = 0;
    cellProgress[cell - FIRST_CELL][0] = cellProgress[cell - FIRST_CELL][1] = 0;
}

// The last machine placed, and the way it faced (or faces, if it has been turned since): the next one faces so too.
static uint8_t lastPlaced = NO_CELL;
static uint8_t lastDir = 1;

uint8_t neighbourCell(uint8_t cell, uint8_t dir) {
    int8_t x = cellX(cell) + dirDX(dir & 3), y = cellY(cell) + dirDY(dir & 3);
    if (x < 0 || x >= MAP_TILES_WIDTH || y < 1 || y >= MAP_MAX_HEIGHT) {
        return NO_CELL;
    }
    return y * MAP_TILES_WIDTH + x;
}

uint8_t entityIO(uint8_t cell) {
    uint8_t d = entDir(cell);
    switch (entType(cell)) {
    case ENTITY_CONVEYOR:
        return IO_OUT(d) | (0xF0 & ~IO_IN(d)); // out where it points, in from the other three sides
    case ENTITY_DRILL:
        return IO_OUT(d); // takes nothing
    case ENTITY_SMELTER:
    case ENTITY_CRUSHER:
        return IO_OUT(d) | IO_IN((d + 2) & 3); // in at the back, out at the front
    case ENTITY_RAMP:
        return IO_IN(2); // from below, into the bay
    case ENTITY_SPLITTER:
        return IO_IN((d + 2) & 3) | IO_OUT((d + 3) & 3) | IO_OUT((d + 1) & 3); // in at the back, out at the left and right
    default:
        return 0;
    }
}

void initEntities() {
    memset(cellEnt, 0, sizeof(cellEnt)); // also on a new game: no machine of the last one stays
    memset(cellItems, 0, sizeof(cellItems));
    memset(cellProgress, 0, sizeof(cellProgress));
    // Every dock of the loading bay gets its ramp; the player never places them.
    for (uint8_t i = 0; i < LOADING_BAY_DOCK_COUNT; i++) {
        placeEntity(LOADING_BAY_DOCK_FIRST + i, LOADING_BAY_ROWS - 1, ENTITY_RAMP);
    }
    lastPlaced = NO_CELL; // the player's first machine does not face like a ramp
    lastDir = 1;
}

bool canPlaceEntity(uint8_t tileType, uint8_t entityType) {
    if (entityType == ENTITY_NONE || entityType >= ENTITY_TYPE_COUNT) {
        return false;
    }
    if (entityType == ENTITY_RAMP) {
        return tileType == MAP_BAY_DOCK; // ramps go only on the bay's docks (placed by initEntities)
    }
    if (tileType == MAP_BAY || tileType == MAP_BAY_DOCK || tileType == MAP_STONE) {
        return false; // nothing else on the loading bay; nothing on rock until it is blown up
    }
    if (entityType == ENTITY_DRILL) {
        return mapTileOre(tileType) != ITEM_NONE; // a drill needs ore under it
    }
    return true;
}

uint24_t entityName(uint8_t entityType) {
    return FX::readIndexedUInt24(fxd::entityNames, entityType < ENTITY_TYPE_COUNT ? entityType : 0);
}

uint8_t entityAt(int8_t x, int8_t y) {
    if (x < 0 || x >= MAP_TILES_WIDTH || y < 1 || y >= MAP_MAX_HEIGHT) {
        return NO_CELL;
    }
    uint8_t cell = y * MAP_TILES_WIDTH + x;
    return entType(cell) != ENTITY_NONE ? cell : NO_CELL;
}

bool placeEntity(int8_t x, int8_t y, uint8_t entityType, uint8_t direction) {
    if (x < 0 || x >= MAP_TILES_WIDTH || y < 1 || y >= MAP_MAX_HEIGHT || !canPlaceEntity(getTileAt(x, y), entityType)) {
        return false;
    }
    uint8_t cell = y * MAP_TILES_WIDTH + x;
    if (direction == DIRECTION_FROM_LAST) {
        direction = lastDir; // the way the last placed machine faces, or right
    }
    if (entityType == ENTITY_RAMP) {
        direction = 0; // always faces up, into the bay; the next belt placed points up too
    }
    // Replaces what is there: its items go with it.
    clearCell(cell, entityType | (direction & 3) << ENT_DIR_SHIFT);
    lastPlaced = cell;
    lastDir = direction & 3;
    return true;
}

void removeEntity(int8_t x, int8_t y) {
    uint8_t cell = entityAt(x, y);
    if (cell == NO_CELL) {
        return;
    }
    clearCell(cell, ENTITY_NONE);
}

void setEntityDirection(uint8_t cell, uint8_t direction) {
    if (!entityCanRotate(cell)) {
        return;
    }
    entByte(cell) = (entByte(cell) & ~(3 << ENT_DIR_SHIFT)) | (direction & 3) << ENT_DIR_SHIFT;
    if (cell == lastPlaced) {
        lastDir = direction & 3;
    }
}

void actionEntity(uint8_t cell) {
    setEntityDirection(cell, entDir(cell) + 1); // rotate clockwise
}

static bool entityAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply) {
    switch (entType(cell)) {
    case ENTITY_CONVEYOR:
        return conveyorAccept(cell, itemType, fromSide, apply);
    case ENTITY_SMELTER:
    case ENTITY_CRUSHER:
        return processorAccept(cell, itemType, fromSide, apply);
    case ENTITY_RAMP:
        return rampAccept(cell, itemType, fromSide, apply);
    case ENTITY_SPLITTER:
        return splitterAccept(cell, itemType, fromSide, apply);
    default:
        return false; // a drill takes nothing
    }
}

static bool push(uint8_t from, uint8_t dir, uint8_t itemType, bool apply) {
    dir &= 3;
    if (itemType == ITEM_NONE || !(entityIO(from) & IO_OUT(dir))) {
        return false;
    }
    uint8_t to = neighbourCell(from, dir);
    uint8_t fromSide = (dir + 2) & 3; // the side of `to` facing `from`
    if (to == NO_CELL || entType(to) == ENTITY_NONE || !(entityIO(to) & IO_IN(fromSide))) {
        return false;
    }
    return entityAccept(to, itemType, fromSide, apply);
}

bool entityPush(uint8_t from, uint8_t dir, uint8_t itemType) {
    return push(from, dir, itemType, true);
}

bool entityCanPush(uint8_t from, uint8_t dir, uint8_t itemType) {
    return push(from, dir, itemType, false);
}

void updateEntities() {
    for (uint8_t cell = FIRST_CELL; cell < CELLS; cell++) { // row 0 is the bay's roof: nothing there
        switch (entType(cell)) {
        case ENTITY_CONVEYOR:
            conveyorUpdate(cell);
            break;
        case ENTITY_DRILL:
            drillUpdate(cell);
            break;
        case ENTITY_SMELTER:
        case ENTITY_CRUSHER:
            processorUpdate(cell);
            break;
        case ENTITY_RAMP:
            rampUpdate(cell);
            break;
        case ENTITY_SPLITTER:
            splitterUpdate(cell);
            break;
        }
    }
}

uint8_t animFrame(uint8_t ticks, uint8_t count) {
    return ticks && count > 1 ? (arduboy.frameCount / ticks) % count : 0;
}

void entityDrawProgress(uint8_t cell, uint16_t done, uint16_t total) {
    if (altMode && done) {
        arduboy.drawFastHLine(cellScreenX(cell) + 1, cellScreenY(cell) + GRID_SIZE - 2, done * (GRID_SIZE - 2) / total, WHITE);
    }
}

void entityDrawBlocked(uint8_t cell) {
    if (altMode) {
        int16_t x = cellScreenX(cell) + GRID_SIZE - 3, y = cellScreenY(cell);
        arduboy.fillRect(x, y, 3, 3, BLACK);
        arduboy.drawPixel(x + 1, y + 1, WHITE);
    }
}

void drawItem(uint8_t itemType, int16_t cx, int16_t cy) {
    FX::drawBitmap(cx - ITEM_W / 2, cy - ITEM_H / 2, fxd::itemSprite, itemType, dbmMasked);
}

void drawEntities() {
    updateBeltAnimTicks();
    // The rows on screen, and one more each way: items on a belt stick out into the next row.
    int8_t first = mapScrollY / GRID_SIZE - 1, last = (mapScrollY + MAP_PX_H - 1) / GRID_SIZE + 1;
    uint8_t from = first < 1 ? FIRST_CELL : first * MAP_TILES_WIDTH;
    uint8_t to = last >= MAP_MAX_HEIGHT ? CELLS : (last + 1) * MAP_TILES_WIDTH;
    for (uint8_t cell = from; cell < to; cell++) {
        switch (entType(cell)) {
        case ENTITY_CONVEYOR:
            conveyorDraw(cell);
            break;
        case ENTITY_DRILL:
            drillDraw(cell);
            break;
        case ENTITY_SMELTER:
        case ENTITY_CRUSHER:
            processorDraw(cell);
            break;
        case ENTITY_RAMP:
            rampDraw(cell);
            break;
        case ENTITY_SPLITTER:
            splitterDraw(cell);
            break;
        }
    }
    // Second pass, so an item crossing into the next cell is not painted over by its belt.
    for (uint8_t cell = from; cell < to; cell++) {
        switch (entType(cell)) {
        case ENTITY_CONVEYOR:
            conveyorDrawItems(cell);
            break;
        case ENTITY_DRILL:
            drillDrawOverlay(cell);
            break;
        case ENTITY_SMELTER:
        case ENTITY_CRUSHER:
            processorDrawOverlay(cell);
            break;
        case ENTITY_RAMP:
            rampDrawItems(cell);
            break;
        case ENTITY_SPLITTER:
            splitterDrawItems(cell);
            break;
        }
    }
}
