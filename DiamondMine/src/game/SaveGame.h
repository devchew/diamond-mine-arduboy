#pragma once
#include <stdint.h>

// Saving the game in the FX flash (FX::saveGameState, the 4 KB save block of fxdata.txt): the progress
// (GameState) and every machine the player built, with the way it faces. Items on belts and in machines
// are not kept: they start empty after a load. The record is made in the screen buffer, between two
// frames, so it costs no RAM of its own.

// The settings of a saved game (sound, buttons), for the title screen. false if there is no save.
bool loadSettings();

// After initMap, initEntities and initUi: puts the saved game back, with its settings. false if there is none.
bool loadGame();

// From the title screen: clears its scene away, then the saved game, or a new one with the intro.
void startGame();

// Once a frame, before the drawing (the screen buffer is free then): saves when a save was
// asked for, or every so often while the game changes (gameDirty).
void updateSave();

// Save at the next updateSave, e.g. when the shop closes.
void requestSave();
// Save at the next updateSave, changed or not (the menu's Save game).
void saveGameNow();

// Forgets the game: the plot, the machines and the progress start over, with the intro, and the save follows.
void newGame();
