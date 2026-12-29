#pragma once
#include <stdint.h>

// The sound effects and jingles, over the music (ATMlib, audio/song.h). They play one at a time: one of
// lower priority than the one playing is dropped, any other cuts it off (Sounds.cpp).
enum class Sfx : uint8_t {
    Cursor,
    Pick, // the next machine, a menu option, a message closed
    Place,
    Rotate,
    Remove,
    Deny,
    Open, // the shop or the menu
    Close,
    Buy,
    Message,
    Land,
    Blast,
    Contract, // jingle: a contract done
    Win,      // jingle: the first diamond sold
    COUNT
};

void initSounds(); // before anything plays; sound and music are on until a save says otherwise
void sfx(Sfx s);
void updateSounds(); // once a frame: the effect playing moves on

void blinkLed(uint8_t blinks); // the RGB LED, green, up to 15 times
void updateLed();              // once a frame

bool soundOn();
void setSoundOn(bool on); // all of it, the music too

// The tune in the background, on its own switch.
bool musicOn();
void setMusicOn(bool on); // on: from the start
