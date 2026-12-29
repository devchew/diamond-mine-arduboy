#pragma once

// The shop and the menu, one screen: BTN_TURN (B) held in the game opens it, BTN_TURN closes it, BTN_DO (A)
// buys or picks. Belts, splitters, drills, smelters, crushers, dynamite, faster belts, land (once the
// first money is in, each when it is unlocked); then save the game, alt mode, swap A/B, sound, music and
// a new game (BTN_DO twice). The mine keeps working behind it.
bool shopOpen();
void openShop();
void updateShop(); // reads buttons while shopOpen()
void drawShop();
