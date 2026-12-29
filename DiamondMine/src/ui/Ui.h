#pragma once
#include <stdint.h>
#include "../../config.h"

// Cursor position in cells and the tool BTN_DO uses (Ui.cpp: belt, splitter, drill, smelter, crusher,
// dynamite, remove).
extern uint8_t cursorX;
extern uint8_t cursorY;
extern uint8_t selectedTool;

void initUi();
void updateUi(); // reads buttons: cursor, building and removing, the tool; or the open message / shop
bool uiPaused(); // a message is open: the game waits
void drawUi();   // the whole game screen: map, machines, cursor, panel; or the shop; a message over them

// The D-pad: the direction pressed this frame (0 up .. 3 left), repeating while held; NO_DIR if none.
// `speedUp`: up and down repeat faster the longer they are held.
#define NO_DIR 0xFF
uint8_t uiDpad(bool speedUp);
