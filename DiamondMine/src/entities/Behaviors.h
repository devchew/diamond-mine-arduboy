#pragma once
#include "Entity.h"

// What each kind of machine does, by cell. Entity.cpp calls them by type (a switch: no table of
// function pointers to read from flash). accept(): takes `itemType` coming in from side `fromSide`
// into its own slots; with apply false it only says whether it would. entityPush has already
// checked the IO sides.

// Belts: EntityConveyor.cpp
void conveyorUpdate(uint8_t cell);
bool conveyorAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply);
void conveyorDraw(uint8_t cell);
void conveyorDrawItems(uint8_t cell);
// Game frames per frame of the belt animation, so the pattern moves with the items (see beltSpeed()).
// The idle animation of every machine runs at this pace too. Set by drawEntities: it follows the upgrades.
extern uint8_t beltAnimTicks;
void updateBeltAnimTicks();

// Drills: EntityDrill.cpp
void drillUpdate(uint8_t cell);
void drillDraw(uint8_t cell);
void drillDrawOverlay(uint8_t cell);

// Smelters and crushers: EntityProcessor.cpp
void processorUpdate(uint8_t cell);
bool processorAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply);
void processorDraw(uint8_t cell);
void processorDrawOverlay(uint8_t cell);

// Ramps of the loading bay: EntityRamp.cpp
void rampUpdate(uint8_t cell);
bool rampAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply);
void rampDraw(uint8_t cell);
void rampDrawItems(uint8_t cell);

// Splitters: EntitySplitter.cpp
void splitterUpdate(uint8_t cell);
bool splitterAccept(uint8_t cell, uint8_t itemType, uint8_t fromSide, bool apply);
void splitterDraw(uint8_t cell);
void splitterDrawItems(uint8_t cell);
