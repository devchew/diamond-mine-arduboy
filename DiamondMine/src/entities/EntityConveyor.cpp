#include "Behaviors.h"
#include "../game/Game.h"

// Items on a belt: slot 0 is the one in front, the next one follows it.
// progress is the position in the cell: 0 = entry edge, BELT_END = exit edge.
// Progress per frame: beltSpeed(), at first ~1 s a cell, more with upgrades.
#define CONVEYOR_GAP 128 // min. progress between two items: 256 / 128 = 2 items a cell

// The pattern moves 2 px a frame (half its period, so 2 frames make the loop): a quarter of a cell.
// At beltSpeed() an item moves a quarter of a cell in this many game frames, so both go together.
uint8_t beltAnimTicks = 0;
void updateBeltAnimTicks() {
    beltAnimTicks = 64 / beltSpeed();
}

void conveyorUpdate(uint8_t cell) {
    if (slotItem(cell, 0) == ITEM_NONE) {
        return; // slots are kept packed: no front item, no items
    }
    const uint8_t speed = beltSpeed();

    // Front item: ride to the exit edge, then wait there until the neighbour takes it.
    uint8_t p0 = beltProgress(cell, 0);
    p0 = p0 > BELT_END - speed ? BELT_END : p0 + speed;
    setBeltProgress(cell, 0, p0);
    if (p0 == BELT_END && entityPush(cell, entDir(cell), slotItem(cell, 0))) {
        shiftSlots(cell);
        return;
    }

    // The other one follows, at least CONVEYOR_GAP behind the one ahead, so a jam builds up by itself.
    if (slotItem(cell, 1) != ITEM_NONE) {
        uint8_t p1 = beltProgress(cell, 1);
        uint8_t limit = p0 >= CONVEYOR_GAP ? p0 - CONVEYOR_GAP : 0;
        uint8_t next = p1 > BELT_END - speed ? BELT_END : p1 + speed;
        if (next > limit) {
            next = limit;
        }
        if (next > p1) { // never backwards
            setBeltProgress(cell, 1, next);
        }
    }
}

// Room at the entry edge: a free slot and the last item far enough in.
bool conveyorAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply) {
    uint8_t i = 0;
    while (i < MAX_ITEM_SLOTS && slotItem(cell, i) != ITEM_NONE) {
        i++;
    }
    if (i == MAX_ITEM_SLOTS || (i > 0 && beltProgress(cell, i - 1) < CONVEYOR_GAP)) {
        return false;
    }
    if (apply) {
        setSlot(cell, i, itemType, (fromSide + 2) & 3, 0); // came in from the top = moving down
    }
    return true;
}

// True if the machine on side `side` of this one outputs into it: a conveyor pointing here, a drill or
// a smelter facing here, any machine with an output on that side, not only belts.
static bool feedsFrom(uint8_t cell, uint8_t side) {
    uint8_t n = neighbourCell(cell, side);
    return n != NO_CELL && (entityIO(n) & IO_OUT((side + 2) & 3));
}

// Direction items come in: straight unless the only feeder is on one side.
static uint8_t conveyorInput(uint8_t cell) {
    uint8_t out = entDir(cell);
    uint8_t back = (out + 2) & 3, left = (out + 3) & 3, right = (out + 1) & 3;
    if (feedsFrom(cell, back)) {
        return out;
    }
    bool fromLeft = feedsFrom(cell, left), fromRight = feedsFrom(cell, right);
    if (fromLeft != fromRight) {
        return fromLeft ? right : left; // fed from the left, items move right
    }
    return out;
}

// The picture by the direction items come in and go out (fxd::beltSprite): 0-3 straight,
// 4 + in * 2 a right turn, + 1 a left turn; two frames each.
static uint8_t beltCombo(uint8_t in, uint8_t out) {
    if (in == out) {
        return out;
    }
    return 4 + in * 2 + (out == ((in + 1) & 3) ? 0 : 1);
}

// Picks a straight or corner picture from the neighbours, so it follows any change to them.
void conveyorDraw(uint8_t cell) {
    uint8_t frame = beltCombo(conveyorInput(cell), entDir(cell)) * 2 + animFrame(beltAnimTicks, 2);
    FX::drawBitmap(cellScreenX(cell), cellScreenY(cell), fxd::beltSprite, frame, dbmNormal);
}

// Items move in two halves: from the edge they came in by to the centre, then from the centre
// to the exit edge. In from the back: a line; in from a side: an L, like a corner.
void conveyorDrawItems(uint8_t cell) {
    const uint8_t out = entDir(cell);
    const int8_t half = GRID_SIZE / 2;
    int16_t cx = cellScreenX(cell) + half, cy = cellScreenY(cell) + half;
    for (uint8_t i = 0; i < MAX_ITEM_SLOTS; i++) {
        uint8_t item = slotItem(cell, i);
        if (item == ITEM_NONE) {
            break;
        }
        int8_t t = beltProgress(cell, i) * GRID_SIZE / 256; // 0..GRID_SIZE-1 px into the cell
        uint8_t in = slotDir(cell, i);
        int16_t px, py;
        if (t < half) {
            px = cx - dirDX(in) * (half - t);
            py = cy - dirDY(in) * (half - t);
        } else {
            px = cx + dirDX(out) * (t - half);
            py = cy + dirDY(out) * (t - half);
        }
        drawItem(item, px, py);
    }
}
