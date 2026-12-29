#include "Game.h"
#include "Sounds.h"
#include "../map/Map.h"
#include "../ui/Dialog.h"

int32_t money = 0;
uint8_t stock[ENTITY_TYPE_COUNT];
bool shopUnlocked = false;
bool gameDirty = false;
bool altMode = false;
bool swapAB = false;
uint8_t dynamite = 0;
uint8_t beltLevel = 0;

#define START_CONVEYORS 12
#define START_DRILLS 1
#define SHOP_OPEN_MONEY 25  // the shop opens when this much is in the bank
#define CONTRACT_OFFER_AT 5 // coal sold before the first contract is offered
#define DYNAMITE_AFTER 3    // contracts done before the shop sells dynamite (the late game: silver, diamonds)
#define DYNAMITE_PRICE 150
#define BELT_UPGRADE_AFTER 2 // contracts done before the shop sells faster belts

// 64, ~43, 32 frames at 60 a cell. Even, as belt progress must be (Entity.h).
static const uint8_t BELT_SPEEDS[BELT_LEVELS] PROGMEM = {PER_FRAME(4), PER_FRAME(6), PER_FRAME(8)};
static const uint16_t BELT_UPGRADE_PRICES[BELT_LEVELS - 1] PROGMEM = {800, 2500}; // to level 1, to level 2

// ---- Contracts: one after another; finishing one pays its bonus and offers the next. ----
// Their texts are in the FX data: fxd::mOffer<n> and fxd::mDone<n>.

struct Contract {
    uint8_t item;
    uint16_t amount;
    uint16_t bonus;
};

static const Contract CONTRACTS[] PROGMEM = {
    {ITEM_COAL, 100, 150},
    {ITEM_IRON_BAR, 20, 300},
    {ITEM_COPPER_BAR, 20, 500},
    {ITEM_SILVER_BAR, 10, 800},
};
#define CONTRACT_COUNT (sizeof(CONTRACTS) / sizeof(CONTRACTS[0]))
#define CONTRACT_NONE 0xFF

static uint24_t contractOffer(uint8_t index) {
    return index == 0 ? fxd::mOffer0 : index == 1 ? fxd::mOffer1 : index == 2 ? fxd::mOffer2 : fxd::mOffer3;
}

static uint24_t contractDone(uint8_t index) {
    return index == 0 ? fxd::mDone0 : index == 1 ? fxd::mDone1 : index == 2 ? fxd::mDone2 : fxd::mDone3;
}

static uint8_t contract = CONTRACT_NONE; // index into CONTRACTS, CONTRACT_NONE before the first and after the last
static uint8_t contractsDone = 0;
static uint16_t contractProgress = 0;

// ---- Story: the steps that wait for something to happen. ----

enum StoryStep : uint8_t {
    STEP_FIRST_SALE,     // waiting for the first item sold
    STEP_CONTRACT_OFFER, // waiting for a little coal before offering the first contract
    STEP_FREE_PLAY,      // contracts and land from here on
};
static StoryStep step = STEP_FIRST_SALE;
static uint16_t delivered[ITEM_TYPE_COUNT]; // items sold, all time
static uint16_t oreSeen = 0;                // bit per ITEM_*: ore of that kind on land the player owns
static bool won = false;                    // a diamond has been sold: the goal of the game
static uint16_t oreDrilled = 0;             // bit per ITEM_*: a drill was built on that ore
static uint16_t oreHinted = 0;              // bit per ITEM_*: the hint on that ore has been shown

#define ORE_BIT(item) ((uint16_t)(1u << (item)))

// Something the player asked for cannot be done: says why.
static void refuse(uint24_t why) {
    dialogToast(why);
    sfx(Sfx::Deny);
}

// ---- Hints: what to do with an ore, told when the first drill goes on it (and its machine is in the shop). ----

static void updateHints() {
    if (!entityUnlocked(ENTITY_SMELTER)) {
        return; // every hint needs a smelter: they wait for it
    }
    for (uint8_t i = 0; i < 3; i++) {
        uint16_t bit = ORE_BIT(i == 0 ? ITEM_IRON_ORE : i == 1 ? ITEM_COPPER_ORE : ITEM_SILVER_ORE);
        if ((oreDrilled & bit) && !(oreHinted & bit)) {
            oreHinted |= bit;
            gameDirty = true;
            dialogPush(i == 0 ? fxd::mHintIron : i == 1 ? fxd::mHintCopper : fxd::mHintSilver);
        }
    }
}

static void startContract(uint8_t index) {
    contract = index;
    contractProgress = 0;
    dialogPush(contractOffer(index));
}

// The kinds of ore on the land owned so far; a new one gets a message.
static void discoverOre(bool announce) {
    for (uint8_t y = 0; y < currentMapHeight; y++) {
        for (uint8_t x = 0; x < MAP_TILES_WIDTH; x++) {
            uint8_t ore = mapTileOre(getTileAt(x, y));
            if (ore == ITEM_NONE || (oreSeen & ORE_BIT(ore))) {
                continue;
            }
            oreSeen |= ORE_BIT(ore);
            if (!announce) {
                continue;
            }
            // What to do with it is told once a drill is on it (updateHints). Coal and iron are on the
            // land owned from the start: never news.
            if (ore == ITEM_COPPER_ORE) {
                dialogPush(fxd::mNewCopper);
            } else if (ore == ITEM_SILVER_ORE) {
                dialogPush(fxd::mNewSilver);
            } else if (ore == ITEM_DIAMOND) {
                dialogPush(fxd::mNewDiamond);
            }
        }
    }
}

void initGame() {
    money = 0;
    memset(stock, 0, sizeof(stock));
    stock[ENTITY_CONVEYOR] = START_CONVEYORS;
    stock[ENTITY_DRILL] = START_DRILLS;
    shopUnlocked = false;
    dynamite = 0;
    beltLevel = 0;
    oreDrilled = 0;
    oreHinted = 0;
    contract = CONTRACT_NONE;
    contractsDone = 0;
    contractProgress = 0;
    step = STEP_FIRST_SALE;
    memset(delivered, 0, sizeof(delivered));
    oreSeen = 0;
    won = false;
    discoverOre(false);

    dialogPush(fxd::mIntro1);
    dialogPush(fxd::mIntro2);
    dialogPush(fxd::mFirstSteps);
    dialogPush(swapAB ? fxd::mControlsB : fxd::mControlsA); // by the button that builds
}

static uint8_t settingsFlags() {
    return (altMode ? GAME_FLAG_ALT : 0) | (swapAB ? GAME_FLAG_SWAP : 0) | (soundOn() ? 0 : GAME_FLAG_MUTE) | (musicOn() ? 0 : GAME_FLAG_NO_MUSIC);
}

void gameGetState(GameState &s) {
    s.money = money;
    memcpy(s.delivered, delivered, sizeof(delivered));
    s.contractProgress = contractProgress;
    memcpy(s.stock, stock, sizeof(stock));
    s.contract = contract;
    s.contractsDone = contractsDone;
    s.step = step;
    s.mapHeight = currentMapHeight;
    s.flags = (shopUnlocked ? GAME_FLAG_SHOP : 0) | (won ? GAME_FLAG_WON : 0) | settingsFlags();
    s.dynamite = dynamite;
    s.beltLevel = beltLevel;
    s.oreDrilled = oreDrilled;
    s.oreHinted = oreHinted;
}

void gameSetSettings(uint8_t flags) {
    altMode = flags & GAME_FLAG_ALT;
    swapAB = flags & GAME_FLAG_SWAP;
    setSoundOn(!(flags & GAME_FLAG_MUTE));
    setMusicOn(!(flags & GAME_FLAG_NO_MUSIC));
}

void gameSetState(const GameState &s) {
    money = s.money;
    memcpy(delivered, s.delivered, sizeof(delivered));
    oreSeen = 0;
    contractProgress = s.contractProgress;
    memcpy(stock, s.stock, sizeof(stock));
    contract = s.contract < CONTRACT_COUNT ? s.contract : CONTRACT_NONE;
    contractsDone = s.contractsDone;
    step = s.step <= STEP_FREE_PLAY ? (StoryStep)s.step : STEP_FREE_PLAY;
    currentMapHeight = s.mapHeight >= MAP_START_HEIGHT && s.mapHeight <= MAP_MAX_HEIGHT ? s.mapHeight : MAP_START_HEIGHT;
    shopUnlocked = s.flags & GAME_FLAG_SHOP;
    won = s.flags & GAME_FLAG_WON;
    gameSetSettings(s.flags);
    dynamite = s.dynamite;
    beltLevel = s.beltLevel < BELT_LEVELS ? s.beltLevel : BELT_LEVELS - 1;
    oreDrilled = s.oreDrilled;
    oreHinted = s.oreHinted;
    discoverOre(false); // ore on the land already bought is no news
    gameDirty = false;
}

void updateGame() {
    if (step == STEP_FIRST_SALE) {
        for (uint8_t i = 1; i < ITEM_TYPE_COUNT; i++) {
            if (delivered[i]) {
                dialogPush(fxd::mSold);
                step = STEP_CONTRACT_OFFER;
                break;
            }
        }
    } else if (step == STEP_CONTRACT_OFFER && delivered[ITEM_COAL] >= CONTRACT_OFFER_AT) {
        startContract(0);
        step = STEP_FREE_PLAY;
    }

    if (!shopUnlocked && money >= SHOP_OPEN_MONEY) {
        shopUnlocked = true;
        dialogPush(swapAB ? fxd::mShopOpenB : fxd::mShopOpenA);
    }

    updateHints();

    if (!won && delivered[ITEM_DIAMOND]) {
        won = true;
        sfx(Sfx::Win);
        blinkLed(15);
        dialogPush(fxd::mWin);
    }

    if (contract != CONTRACT_NONE && contractProgress >= contractAmount()) {
        money += pgm_read_word(&CONTRACTS[contract].bonus);
        sfx(Sfx::Contract);
        blinkLed(3);
        dialogPush(contractDone(contract));
        contractsDone++;
        if (contractsDone == DYNAMITE_AFTER) {
            dialogPush(swapAB ? fxd::mDynamiteB : fxd::mDynamiteA);
        }
        if (contract + 1u < CONTRACT_COUNT) {
            startContract(contract + 1);
        } else {
            contract = CONTRACT_NONE;
        }
    }
}

void gameDeliver(uint8_t itemType) {
    if (itemType == ITEM_NONE || itemType >= ITEM_TYPE_COUNT) {
        return;
    }
    money += itemPrice(itemType);
    gameDirty = true;
    if (delivered[itemType] < UINT16_MAX) {
        delivered[itemType]++;
    }
    if (contract != CONTRACT_NONE && contractItem() == itemType) {
        contractProgress++;
    }
}

bool gameBuild(int8_t x, int8_t y, uint8_t entityType) {
    if (!isRowOwned(y) || entityType == ENTITY_NONE) {
        return false;
    }
    uint8_t old = entityAt(x, y);
    uint8_t oldType = old != NO_CELL ? entType(old) : ENTITY_NONE;
    if (oldType == entityType) {
        return false; // already there
    }
    if (stock[entityType] == 0) {
        refuse(shopUnlocked ? fxd::tNoneLeftShop : fxd::tNoneLeft);
        return false;
    }
    uint8_t tile = getTileAt(x, y);
    if (!canPlaceEntity(tile, entityType)) {
        if (tile == MAP_STONE) {
            refuse(dynamiteUnlocked() ? fxd::tRockBlast : fxd::tRockNothing);
        } else if (entityType == ENTITY_DRILL && tile != MAP_BAY && tile != MAP_BAY_DOCK) {
            refuse(fxd::tDrillOre);
        }
        return false;
    }
    if (!placeEntity(x, y, entityType)) {
        return false;
    }
    stock[entityType]--;
    sfx(Sfx::Place);
    gameDirty = true;
    if (entityType == ENTITY_DRILL) {
        oreDrilled |= ORE_BIT(mapTileOre(tile));
    }
    if (oldType != ENTITY_NONE && stock[oldType] < UINT8_MAX) {
        stock[oldType]++;
    }
    return true;
}

void gameDemolish(int8_t x, int8_t y) {
    uint8_t cell = entityAt(x, y);
    if (cell == NO_CELL || entType(cell) == ENTITY_RAMP) {
        return;
    }
    if (stock[entType(cell)] < UINT8_MAX) {
        stock[entType(cell)]++;
    }
    removeEntity(x, y);
    sfx(Sfx::Remove);
    gameDirty = true;
}

bool entityUnlocked(uint8_t entityType) {
    switch (entityType) {
    case ENTITY_CONVEYOR:
    case ENTITY_DRILL:
        return true;
    case ENTITY_SMELTER:
    case ENTITY_SPLITTER:
        return contractsDone >= 1;
    case ENTITY_CRUSHER:
        return oreHinted & ORE_BIT(ITEM_SILVER_ORE); // with the hint on the first drill on silver
    default:
        return false;
    }
}

// By ENTITY_*: none, conveyor, drill, smelter, ramp, crusher, splitter.
static const uint16_t ENTITY_PRICES[ENTITY_TYPE_COUNT] PROGMEM = {0, 3, 25, 60, 0, 80, 20};

uint16_t entityPrice(uint8_t entityType) {
    return entityType < ENTITY_TYPE_COUNT ? pgm_read_word(&ENTITY_PRICES[entityType]) : 0;
}

bool gameBuyEntity(uint8_t entityType) {
    uint16_t price = entityPrice(entityType);
    if (!entityUnlocked(entityType) || money < price || stock[entityType] == UINT8_MAX) {
        return false;
    }
    money -= price;
    stock[entityType]++;
    gameDirty = true;
    return true;
}

bool dynamiteUnlocked() {
    return contractsDone >= DYNAMITE_AFTER;
}

uint16_t dynamitePrice() {
    return DYNAMITE_PRICE;
}

bool gameBuyDynamite() {
    if (!dynamiteUnlocked() || money < DYNAMITE_PRICE || dynamite == UINT8_MAX) {
        return false;
    }
    money -= DYNAMITE_PRICE;
    dynamite++;
    gameDirty = true;
    return true;
}

uint8_t beltSpeed() {
    return pgm_read_byte(&BELT_SPEEDS[beltLevel < BELT_LEVELS ? beltLevel : BELT_LEVELS - 1]);
}

bool beltUpgradeUnlocked() {
    return contractsDone >= BELT_UPGRADE_AFTER;
}

bool beltUpgradeForSale() {
    return beltLevel + 1 < BELT_LEVELS;
}

uint16_t beltUpgradePrice() {
    return pgm_read_word(&BELT_UPGRADE_PRICES[beltUpgradeForSale() ? beltLevel : BELT_LEVELS - 2]);
}

bool gameBuyBeltUpgrade() {
    if (!beltUpgradeUnlocked() || !beltUpgradeForSale() || money < beltUpgradePrice()) {
        return false;
    }
    money -= beltUpgradePrice();
    beltLevel++;
    gameDirty = true;
    return true;
}

bool gameBlast(int8_t x, int8_t y) {
    if (!isRowOwned(y) || getTileAt(x, y) != MAP_STONE) {
        return false;
    }
    if (dynamite == 0) {
        refuse(fxd::tNoDynamite);
        return false;
    }
    dynamite--;
    mapBlast(x, y);
    sfx(Sfx::Blast);
    gameDirty = true;
    return true;
}

// Price of each land purchase, in order: $400, then each one half as dear again (x1.5), to the nearest $50.
// The first one takes a while, not the first few coal; the far end of the plot takes real work.
static const uint16_t LAND_PRICES[] PROGMEM = {400, 600, 900, 1350, 2050, 3050, 4550, 6850, 10250};
#define LAND_PRICE_COUNT (sizeof(LAND_PRICES) / sizeof(LAND_PRICES[0]))

bool landForSale() {
    return currentMapHeight < MAP_MAX_HEIGHT;
}

uint16_t landPrice() {
    uint8_t bought = (currentMapHeight - MAP_START_HEIGHT) / MAP_LAND_STEP;
    return pgm_read_word(&LAND_PRICES[bought < LAND_PRICE_COUNT ? bought : LAND_PRICE_COUNT - 1]);
}

bool gameBuyLand() {
    if (!landForSale() || money < landPrice()) {
        return false;
    }
    money -= landPrice();
    gameDirty = true;
    currentMapHeight = currentMapHeight + MAP_LAND_STEP > MAP_MAX_HEIGHT ? MAP_MAX_HEIGHT : currentMapHeight + MAP_LAND_STEP;
    discoverOre(true);
    return true;
}

bool contractActive() {
    return contract != CONTRACT_NONE;
}

uint8_t contractItem() {
    return contractActive() ? pgm_read_byte(&CONTRACTS[contract].item) : ITEM_NONE;
}

uint16_t contractDelivered() {
    return contractProgress;
}

uint16_t contractAmount() {
    return contractActive() ? pgm_read_word(&CONTRACTS[contract].amount) : 0;
}
