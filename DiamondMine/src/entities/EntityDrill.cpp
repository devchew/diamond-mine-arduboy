#include "Behaviors.h"

// Slot 0 is the output buffer: one item. While it is empty, its progress counts frames to the next item.
// It outputs where it points and takes nothing in.
#define DRILL_TIME FRAMES(120)      // frames per item, 2 s
#define DRILL_ANIM_TICKS FRAMES(10) // the bit turns while it drills; it stands still while its output waits

void drillUpdate(uint8_t cell) {
    if (slotItem(cell, 0) == ITEM_NONE) {
        // Mines the ore under it (canPlaceEntity puts drills only on ore).
        if (++slotProgress(cell, 0) >= DRILL_TIME) {
            setSlot(cell, 0, mapTileOre(getTileAt(cellX(cell), cellY(cell))), 0, 0);
        } else {
            return;
        }
    }
    // Pushes the item into the machine in front of the drill, at once or as soon as there is room.
    if (entityPush(cell, entDir(cell), slotItem(cell, 0))) {
        clearSlot(cell, 0);
    }
}

void drillDraw(uint8_t cell) {
    bool working = slotItem(cell, 0) == ITEM_NONE;
    uint8_t frame = entDir(cell) * 2 + (working ? animFrame(DRILL_ANIM_TICKS, 2) : 0);
    FX::drawBitmap(cellScreenX(cell), cellScreenY(cell), fxd::drillSprite, frame, dbmMasked);
}

// Alt mode: how far the next item is, or that it waits for room in front.
void drillDrawOverlay(uint8_t cell) {
    if (slotItem(cell, 0) != ITEM_NONE) {
        entityDrawBlocked(cell);
    } else {
        entityDrawProgress(cell, slotProgress(cell, 0), DRILL_TIME);
    }
}
