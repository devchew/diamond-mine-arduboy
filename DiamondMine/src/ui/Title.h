#pragma once

// The title screen: one picture, and what BTN_DO does. It leaves for the game (startGame).

// `hasSave`: there is a game to go on with.
void openTitle(bool hasSave);
bool titleOpen();
void updateTitle(); // once a frame, instead of updateUi
void drawTitle();   // the whole screen
