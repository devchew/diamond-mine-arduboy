#pragma once
#include <stdint.h>
#include "../../config.h"

// Items: what drills mine, belts carry, smelters make and the loading bay sells.
#define ITEM_NONE 0
#define ITEM_COAL 1
#define ITEM_IRON_ORE 2
#define ITEM_COPPER_ORE 3
#define ITEM_IRON_BAR 4
#define ITEM_COPPER_BAR 5
#define ITEM_DIAMOND 6
#define ITEM_SILVER_ORE 7
#define ITEM_CRUSHED_SILVER 8 // silver ore through a crusher, ready for the smelter
#define ITEM_SILVER_BAR 9
#define ITEM_TYPE_COUNT 10 // keep = last ITEM_* + 1

// Size of every item sprite (fxd::itemSprite, a frame by ITEM_*).
#define ITEM_W 4
#define ITEM_H 4

// The name in the FX data (fxd::itemNames).
uint24_t itemName(uint8_t itemType);
// What the loading bay pays for one.
uint16_t itemPrice(uint8_t itemType);
// What a smelter makes of it; ITEM_NONE if it cannot be smelted.
uint8_t smeltResult(uint8_t itemType);
// What a crusher makes of it; ITEM_NONE if it cannot be crushed.
uint8_t crushResult(uint8_t itemType);
