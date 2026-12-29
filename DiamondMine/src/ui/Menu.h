#pragma once
#include <stdint.h>

// The menu: BTN_TURN (A) held alone opens it, BTN_TURN closes it, BTN_DO (B) picks. Save the game,
// alt mode on / off, swap A/B, sound, music, a new game (BTN_DO twice). The game waits while it is open.
bool menuOpen();
void openMenu();
void updateMenu(); // reads buttons while menuOpen()
void drawMenu();
