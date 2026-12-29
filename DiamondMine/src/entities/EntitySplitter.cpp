#include "Behaviors.h"
#include "../game/Game.h"

// Items ride through it like on a belt, up to two, the first in slot 0: progress runs from the back
// edge (0) to the centre (SPLITTER_CENTRE), where the item turns left or right, then on to that side's
// edge (SPLITTER_EDGE), at the belts' speed; the slot's direction is the side it turned to. The second
// keeps SPLITTER_GAP behind the first, so it reaches the centre only once the first has gone.
// It turns to the side whose turn it is (ENT_TURN), or to the other one if that has no room; with no
// room on either side it waits at the centre.
// Progress stays even (Entity.h): the first step past the centre is SPLITTER_CENTRE + 2.
#define SPLITTER_CENTRE 128
#define SPLITTER_EDGE BELT_END
#define SPLITTER_GAP 128 // as on a belt

// The side `side` (0 left, 1 right) of a splitter facing `direction`.
static uint8_t splitterSide(uint8_t direction, uint8_t side) {
    return (direction + (side ? 1 : 3)) & 3;
}

static uint8_t step(uint8_t progress, uint8_t speed, uint8_t limit) {
    return progress + speed < limit ? progress + speed : limit;
}

void splitterUpdate(uint8_t cell) {
    if (slotItem(cell, 0) == ITEM_NONE) {
        return; // kept packed: no first item, no items
    }
    const uint8_t speed = beltSpeed();
    const uint8_t d = entDir(cell);
    const uint8_t item = slotItem(cell, 0);

    // The first item: to the centre, turn, to the edge, out.
    uint8_t p = beltProgress(cell, 0);
    if (p < SPLITTER_CENTRE) {
        p = step(p, speed, SPLITTER_CENTRE); // it turns in the frame it gets there
        setBeltProgress(cell, 0, p);
    }
    if (p == SPLITTER_CENTRE) {
        uint8_t turn = entByte(cell) & ENT_TURN ? 1 : 0;
        for (uint8_t i = 0; i < 2; i++) {
            uint8_t side = (turn + i) & 1, dir = splitterSide(d, side);
            if (entityCanPush(cell, dir, item)) {
                p = SPLITTER_CENTRE + 2; // past the centre: on its way out
                setSlot(cell, 0, item, dir, p);
                entByte(cell) = side ? entByte(cell) & ~ENT_TURN : entByte(cell) | ENT_TURN;
                break;
            }
        }
    }
    if (p > SPLITTER_CENTRE) {
        p = step(p, speed, SPLITTER_EDGE);
        setBeltProgress(cell, 0, p);
        if (p == SPLITTER_EDGE) {
            if (!(entityIO(cell) & IO_OUT(slotDir(cell, 0)))) {
                p = SPLITTER_CENTRE; // the splitter was turned round: that side is no exit now, pick again
                setBeltProgress(cell, 0, p);
            } else if (entityPush(cell, slotDir(cell, 0), item)) {
                shiftSlots(cell);
                return;
            }
        }
    }

    // The second follows, SPLITTER_GAP behind.
    if (slotItem(cell, 1) != ITEM_NONE) {
        uint8_t limit = p >= SPLITTER_GAP ? p - SPLITTER_GAP : 0;
        if (limit > SPLITTER_CENTRE) {
            limit = SPLITTER_CENTRE;
        }
        uint8_t p1 = beltProgress(cell, 1);
        if (p1 < limit) {
            setBeltProgress(cell, 1, step(p1, speed, limit));
        }
    }
}

// Room at the back edge: a free slot and the item ahead far enough in.
bool splitterAccept(uint8_t cell, uint8_t itemType, uint8_t /* fromSide */, bool apply) {
    uint8_t i = slotItem(cell, 0) == ITEM_NONE ? 0 : 1;
    if (slotItem(cell, i) != ITEM_NONE || (i == 1 && beltProgress(cell, 0) < SPLITTER_GAP)) {
        return false;
    }
    if (apply) {
        setSlot(cell, i, itemType, 0, 0);
    }
    return true;
}

void splitterDraw(uint8_t cell) {
    // Its belts always run, at the belts' pace.
    uint8_t frame = entDir(cell) * 2 + animFrame(beltAnimTicks, 2);
    FX::drawBitmap(cellScreenX(cell), cellScreenY(cell), fxd::splitterSprite, frame, dbmNormal);
}

// Each item: from the back edge to the centre, then on to the side it turned to; the box over them,
// so they go in at the back and come out at a side.
void splitterDrawItems(uint8_t cell) {
    if (slotItem(cell, 0) == ITEM_NONE) {
        return; // kept packed: nothing to cover
    }
    const int8_t half = GRID_SIZE / 2;
    const int16_t x = cellScreenX(cell), y = cellScreenY(cell);
    const uint8_t d = entDir(cell);
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS && slotItem(cell, i) != ITEM_NONE; i++) {
        int16_t px = x + half, py = y + half;
        uint8_t p = beltProgress(cell, i);
        if (p <= SPLITTER_CENTRE) {
            int8_t back = half - p * half / SPLITTER_CENTRE; // px behind the centre
            px -= dirDX(d) * back;
            py -= dirDY(d) * back;
        } else {
            int8_t on = (p - SPLITTER_CENTRE) * half / (SPLITTER_EDGE - SPLITTER_CENTRE); // px past the centre
            px += dirDX(slotDir(cell, i)) * on;
            py += dirDY(slotDir(cell, i)) * on;
        }
        drawItem(slotItem(cell, i), px, py);
    }
    FX::drawBitmap(x, y, fxd::splitterTop, d, dbmMasked);
    uint8_t p = beltProgress(cell, 0);
    if (p == SPLITTER_CENTRE || p == SPLITTER_EDGE) {
        entityDrawBlocked(cell); // neither side has room / its side has none
    }
}
