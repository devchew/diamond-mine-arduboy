#pragma once
#include <stdint.h>
#include "../../config.h"

// Story messages: the whole screen, one at a time, closed with BTN_TURN (A). The game waits while one
// is open. A message is one string in the FX data: its title, '\n', then at most 7 lines of 21
// characters, with their own line breaks.
void dialogPush(uint24_t message);
bool dialogActive();
void dialogClear(); // drops every message, e.g. on a new game
void updateDialog(); // reads buttons while dialogActive()
void drawDialog();

// A hint of one or two lines over the map for a moment, e.g. why something cannot be built.
void dialogToast(uint24_t text);
// Counts down too: call once a drawn frame. `bottom`: at the bottom of the screen, away from the cursor.
void drawToast(bool bottom);
