#pragma once
#include <stdint.h>
#include "../../config.h"

// Cursor position in cells and the hotbar slot B uses.
extern uint8_t cursorX;
extern uint8_t cursorY;
extern uint8_t selectedHotbarPosition;

void initUi();
void updateUi(); // reads buttons: cursor, placing / removing machines, machine choice; or the open dialog / shop / menu
bool uiPaused(); // a dialog or the menu is open: the game waits
void drawUi();   // the whole game screen: map, machines, cursor, panel; or the shop, menu or a message
