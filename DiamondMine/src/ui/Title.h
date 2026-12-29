#pragma once

// The title screen: the game's name next to a small mine that works by itself, on the game's own map
// and machines. A or B leaves it for the game (startGame).

// `hasSave`: there is a game to go on with. Overwrites the map and the machines.
void openTitle(bool hasSave);
bool titleOpen();
void updateTitle(); // once a frame, instead of updateUi
void drawTitle();   // the whole screen, the mine too
