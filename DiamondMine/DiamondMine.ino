// Diamond Mine for the Arduboy FX: a demake of the CHGame original (devchew/diamond-mine).
#include "config.h"
#include "src/entities/Entity.h"
#include "src/game/Game.h"
#include "src/game/SaveGame.h"
#include "src/game/Sounds.h"
#include "src/map/Map.h"
#include "src/ui/Text.h"
#include "src/ui/Title.h"
#include "src/ui/Ui.h"

Arduboy2Base arduboy;

void setup() {
    arduboy.begin();
    FX::begin(FX_DATA_PAGE, FX_SAVE_PAGE); // the pictures, the texts and the save are in the FX flash
    // No FX data (the hex alone, e.g. in an emulator before fxdata.bin is loaded): a black screen and the
    // LED red, instead of garbage. The font's width is the first thing in the data.
    FX::seekData(fxd::font);
    if (FX::readPendingLastUInt16() != fxd::fontWidth) {
        arduboy.digitalWriteRGB(RGB_ON, RGB_OFF, RGB_OFF);
        FX::display(CLEAR_BUFFER); // away with the boot logo (FX::begin has let go of the screen: FX::display takes it)
        FX::display();
        for (;;) {
            arduboy.idle();
        }
    }
    initText();
    arduboy.setFrameRate(FPS);
    initSounds(); // before loadSettings, which may turn the sound off
    initMap();
    initEntities();
    initUi();
    openTitle(loadSettings()); // the save's settings now (sound, buttons); A or B loads the rest, or starts a new game
}

void loop() {
    if (!arduboy.nextFrame()) {
        return;
    }
    arduboy.pollButtons();
    updateSounds();

    if (titleOpen()) {
        updateEntities(); // the mine behind the title
        updateTitle();    // A or B: the game, from the next frame
    } else {
        updateUi();
        if (!uiPaused()) {
            updateEntities();
            updateGame(); // may open a dialog: the game waits from the next frame
        }
    }
    updateMap();
    updateLed();

    // Every frame is drawn (FPS, config.h).
    if (titleOpen()) {
        drawTitle(); // no updateSave: its mine must never land in the save
    } else {
        updateSave(); // in the screen buffer, cleared by the last display: before anything is drawn
        drawUi();
    }
    FX::display(CLEAR_BUFFER);
}
