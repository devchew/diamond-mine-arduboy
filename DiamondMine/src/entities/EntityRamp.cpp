#include "Behaviors.h"
#include "../game/Game.h"

// A ramp stands on a dock of the loading bay (MAP_BAY_DOCK, see canPlaceEntity) and takes items
// from below, e.g. from a belt pointing up. Whatever it takes is sold at once (gameDeliver), with
// no limit, so a ramp never blocks. The item then rides up the ramp and through the warehouse door:
// its slots hold the ones on the way, progress = how far up (0 = the bottom edge).

// Progress per frame: beltSpeed(), as a belt: an item leaves the belt and goes on at its pace.
// The door (fxd::bay) covers the top 3 px of the ramp's cell: an item is wholly through it at 7 px up.
#define RAMP_GONE 224

bool rampAccept(uint8_t cell, uint8_t itemType, uint8_t /* fromSide */, bool apply) {
    if (itemType >= ITEM_TYPE_COUNT) {
        return false;
    }
    if (!apply) {
        return true; // it takes everything
    }
    gameDeliver(itemType);
    // Show it riding in, if a slot is free; if not, it is sold all the same.
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        if (slotItem(cell, i) == ITEM_NONE) {
            setSlot(cell, i, itemType, 0, 0);
            break;
        }
    }
    return true;
}

void rampUpdate(uint8_t cell) {
    const uint8_t speed = beltSpeed();
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        if (slotItem(cell, i) == ITEM_NONE) {
            continue;
        }
        uint8_t p = beltProgress(cell, i);
        if (p >= RAMP_GONE - speed) {
            clearSlot(cell, i); // through the door
        } else {
            setBeltProgress(cell, i, p + speed);
        }
    }
}

void rampDraw(uint8_t cell) {
    FX::drawBitmap(cellScreenX(cell), cellScreenY(cell), fxd::rampSprite, animFrame(beltAnimTicks, 2), dbmNormal);
}

// The items riding up. drawBay, after them, puts the door over the top of the ramp, so they seem to go
// into the warehouse. Their lower half starts on the belt below (where the belt drew it last).
void rampDrawItems(uint8_t cell) {
    int16_t x = cellScreenX(cell) + GRID_SIZE / 2, y = cellScreenY(cell) + GRID_SIZE;
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        if (slotItem(cell, i) != ITEM_NONE) {
            drawItem(slotItem(cell, i), x, y - beltProgress(cell, i) * GRID_SIZE / 256); // centre: from the bottom edge up
        }
    }
}
