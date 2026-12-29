#pragma once
#include <stdint.h>
#include "../../config.h"

// Story messages: a box over the screen, one at a time, closed with BTN_DO (A). The game waits while one
// is open. A message is one string in the FX data: its title, '\n', then at most 5 lines of 29
// characters, with their own line breaks.
void dialogPush(uint24_t message);
bool dialogActive();
void dialogClear(); // drops every message, e.g. on a new game
void updateDialog(); // reads buttons while dialogActive()
void drawDialog();

// A hint of one line (at most 23 characters) at the bottom of the map for a moment, e.g. why something
// cannot be built.
void dialogToast(uint24_t text);
void drawToast(); // counts down too: call once a drawn frame

