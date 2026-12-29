#include "Items.h"
#include "../../config.h"

struct ItemInfo {
    uint16_t price;
    uint8_t smeltsTo;
    uint8_t crushesTo;
};

// Raw ore sells cheap; every step of processing makes it worth more.
static const ItemInfo ITEMS[ITEM_TYPE_COUNT] PROGMEM = {
    // price, smelts to, crushes to
    {0, ITEM_NONE, ITEM_NONE},              // ITEM_NONE
    {2, ITEM_NONE, ITEM_NONE},              // ITEM_COAL
    {3, ITEM_IRON_BAR, ITEM_NONE},          // ITEM_IRON_ORE
    {4, ITEM_COPPER_BAR, ITEM_NONE},        // ITEM_COPPER_ORE
    {12, ITEM_NONE, ITEM_NONE},             // ITEM_IRON_BAR
    {16, ITEM_NONE, ITEM_NONE},             // ITEM_COPPER_BAR
    {1000, ITEM_NONE, ITEM_NONE},           // ITEM_DIAMOND
    {5, ITEM_NONE, ITEM_CRUSHED_SILVER},    // ITEM_SILVER_ORE: crushed first
    {9, ITEM_SILVER_BAR, ITEM_NONE},        // ITEM_CRUSHED_SILVER
    {35, ITEM_NONE, ITEM_NONE},             // ITEM_SILVER_BAR
};

uint24_t itemName(uint8_t itemType) {
    return FX::readIndexedUInt24(fxd::itemNames, itemType < ITEM_TYPE_COUNT ? itemType : 0);
}

uint16_t itemPrice(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? pgm_read_word(&ITEMS[itemType].price) : 0;
}

uint8_t smeltResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? pgm_read_byte(&ITEMS[itemType].smeltsTo) : ITEM_NONE;
}

uint8_t crushResult(uint8_t itemType) {
    return itemType < ITEM_TYPE_COUNT ? pgm_read_byte(&ITEMS[itemType].crushesTo) : ITEM_NONE;
}
