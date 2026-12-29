#include "Behaviors.h"

// Machines that turn one item into another: an item in at the back, the result out at the front.
// Smelter: ore (or crushed ore) -> bars (smeltResult). Crusher: ore that must be crushed before
// smelting, e.g. silver (crushResult). The same code, told apart by the type.
// Slot 0: the item being processed, its progress counts frames; slot 1: the result waiting to go out.

#define SMELTER_TIME FRAMES(150) // 2.5 s
#define CRUSHER_TIME FRAMES(120) // 2 s
#define SMELTER_ANIM_TICKS FRAMES(8) // the glow flickers
#define CRUSHER_ANIM_TICKS FRAMES(5) // the rollers turn
// Each picture: 2 idle frames (at the belts' pace), then 2 working ones.
#define PROCESSOR_FRAMES 4

static bool isCrusher(uint8_t cell) {
    return entType(cell) == ENTITY_CRUSHER;
}

static uint8_t recipe(uint8_t cell, uint8_t itemType) {
    return isCrusher(cell) ? crushResult(itemType) : smeltResult(itemType);
}

static uint8_t processTime(uint8_t cell) {
    return isCrusher(cell) ? CRUSHER_TIME : SMELTER_TIME;
}

void processorUpdate(uint8_t cell) {
    if (slotItem(cell, 1) == ITEM_NONE) {
        if (slotItem(cell, 0) == ITEM_NONE) {
            return;
        }
        if (++slotProgress(cell, 0) < processTime(cell)) {
            return;
        }
        setSlot(cell, 1, recipe(cell, slotItem(cell, 0)), 0, 0);
        clearSlot(cell, 0);
    }
    // The result goes out at once, or waits for room (and the next item waits for it).
    if (entityPush(cell, entDir(cell), slotItem(cell, 1))) {
        clearSlot(cell, 1);
    }
}

// Takes one item at a time, at its back (entityPush has checked the side), if its recipe has a use for it.
bool processorAccept(uint8_t cell, uint8_t itemType, uint8_t /* fromSide */, bool apply) {
    if (slotItem(cell, 0) != ITEM_NONE || recipe(cell, itemType) == ITEM_NONE) {
        return false;
    }
    if (apply) {
        setSlot(cell, 0, itemType, 0, 0);
    }
    return true;
}

void processorDraw(uint8_t cell) {
    bool working = slotItem(cell, 0) != ITEM_NONE;
    uint8_t frame = entDir(cell) * PROCESSOR_FRAMES;
    frame += working ? 2 + animFrame(isCrusher(cell) ? CRUSHER_ANIM_TICKS : SMELTER_ANIM_TICKS, 2) : animFrame(beltAnimTicks, 2);
    FX::drawBitmap(cellScreenX(cell), cellScreenY(cell), isCrusher(cell) ? fxd::crusherSprite : fxd::smelterSprite, frame, dbmMasked);
}

// Alt mode: the progress bar, and the dot while the finished item cannot go out.
void processorDrawOverlay(uint8_t cell) {
    if (slotItem(cell, 0) != ITEM_NONE) {
        entityDrawProgress(cell, slotProgress(cell, 0), processTime(cell));
    }
    if (slotItem(cell, 1) != ITEM_NONE) {
        entityDrawBlocked(cell);
    }
}
