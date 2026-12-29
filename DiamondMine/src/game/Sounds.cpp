#include <Arduino.h>
#include "Sounds.h"
#include "../../config.h"
#include "../audio/ATMconfig.h"
#include <ATMlib.h> // once in the sketch: it defines the player and its interrupt
#include "../audio/song.h"

// ATMlib plays the tune on four voices (Timer 4, the speaker). The effects take one voice for their
// length: they write its oscillator once a frame and mute the song there ("poke" effects, ATMlib's
// README), so they keep their own timing, not the song's ticks.

ATMsynth ATM;

// One step of an effect, made from the original's (Hz, the Hz it sweeps to or 0, ms).
struct Step {
    uint8_t frames;
    int8_t slide;  // added to the frequency 4 times a frame
    uint16_t freq; // ATMlib units: 31250 / 65536 Hz; 0 = a rest
};
constexpr uint16_t atmHz(uint32_t hz) {
    return hz * 2097 / 1000;
}
constexpr uint8_t stepFrames(uint16_t ms) {
    return (ms * FPS + 500u) / 1000 < 1 ? 1 : (ms * FPS + 500u) / 1000;
}
constexpr int8_t clampSlide(int32_t s) {
    return s > 127 ? 127 : s < -127 ? -127 : s;
}
#define STEP(hz, end, ms) {stepFrames(ms), (end) ? clampSlide(((int32_t)atmHz(end) - atmHz(hz)) / stepFrames(ms) / 4) : (int8_t)0, atmHz(hz)}
#define REST(ms) {stepFrames(ms), 0, 0}

static const Step CURSOR[] PROGMEM = {STEP(2100, 0, 16)};
static const Step PICK[] PROGMEM = {STEP(1700, 0, 16), STEP(2600, 0, 26)};
static const Step PLACE[] PROGMEM = {STEP(1500, 1000, 18), STEP(2400, 0, 10)};
static const Step ROTATE[] PROGMEM = {STEP(1800, 2400, 24)};
static const Step REMOVE[] PROGMEM = {STEP(2200, 1100, 44)};
static const Step DENY[] PROGMEM = {STEP(900, 640, 70)};
static const Step OPEN[] PROGMEM = {STEP(1560, 0, 24), STEP(2100, 0, 24), STEP(2640, 0, 36)};
static const Step CLOSE[] PROGMEM = {STEP(2640, 0, 24), STEP(2100, 0, 24), STEP(1560, 0, 36)};
static const Step BUY[] PROGMEM = {STEP(3140, 0, 24), REST(10), STEP(4180, 0, 60)};
static const Step MESSAGE[] PROGMEM = {STEP(2100, 0, 40), REST(20), STEP(2800, 0, 70)};
static const Step LAND[] PROGMEM = {STEP(1560, 0, 60), STEP(2100, 0, 60), STEP(2640, 0, 60), STEP(3140, 0, 140)};
// Noise: a crack, then a rumble dying away (the noise voice has no pitch: only the lengths count).
static const Step BLAST[] PROGMEM = {STEP(5000, 3000, 40), STEP(3000, 800, 160), STEP(800, 160, 400)};
// C E G, C - G C: a short fanfare.
static const Step CONTRACT[] PROGMEM = {STEP(2100, 0, 80), STEP(2640, 0, 80), STEP(3140, 0, 80), STEP(4180, 0, 160),
                                        REST(30), STEP(3140, 0, 80), STEP(4180, 0, 300)};
// The long one: up through C, F and G to a high C.
static const Step WIN[] PROGMEM = {STEP(2100, 0, 100), STEP(2640, 0, 100), STEP(3140, 0, 100), STEP(4180, 0, 200), REST(30),
                                   STEP(2100, 0, 100), STEP(2800, 0, 100), STEP(3520, 0, 100), STEP(4180, 0, 200), REST(30),
                                   STEP(2340, 0, 100), STEP(3140, 0, 100), STEP(3960, 0, 100), STEP(4700, 0, 200), REST(30),
                                   STEP(3140, 0, 80), REST(20), STEP(3140, 0, 80), REST(20), STEP(4180, 0, 500)};

#define SOFT 0x10  // quieter
#define NOISE 0x40 // on the noise voice
struct Effect {
    const Step *steps;
    uint8_t n;
    uint8_t flags; // the priority, 0-15, and the flags above
};
#define EFFECT(steps, flags) {steps, sizeof(steps) / sizeof(Step), flags}

// In the order of Sfx, each with its priority.
static const Effect SOUNDS[] PROGMEM = {
    EFFECT(CURSOR, 0 | SOFT),
    EFFECT(PICK, 1),
    EFFECT(PLACE, 1),
    EFFECT(ROTATE, 1),
    EFFECT(REMOVE, 1),
    EFFECT(DENY, 1),
    EFFECT(OPEN, 1),
    EFFECT(CLOSE, 1),
    EFFECT(BUY, 1),
    EFFECT(MESSAGE, 2),
    EFFECT(LAND, 3),
    EFFECT(BLAST, 3 | NOISE),
    EFFECT(CONTRACT, 4),
    EFFECT(WIN, 5),
};
static_assert(sizeof(SOUNDS) / sizeof(SOUNDS[0]) == (int)Sfx::COUNT, "a sound for every Sfx");

#define VOICE_TONE 1  // the square: the clearest on the buzzer
#define VOICE_NOISE 3 // never write its frequency: it is the noise generator
#define VOLUME 48
#define VOLUME_SOFT 20

// Silence that keeps the player running, for the effects while the music is off: every voice loops
// one long rest.
static const uint8_t SILENCE[] PROGMEM = {
    1, 0, 0,          // one track, at 0
    0, 0, 0, 0,       // every voice plays it
    ATM_LONG_DELAY(192), ATM_GOTO(0),
};

static bool soundEnabled = true;
static bool musicEnabled = true;

// The effect playing: its next steps, the step now and the voice.
static const Step *fxStep = nullptr;
static uint8_t fxStepsLeft = 0, fxFrames = 0, fxVoice = 0, fxVolume = 0, fxPriority = 0;
static uint16_t fxFreq = 0;
static int8_t fxSlide = 0;

static void setMute(uint8_t voice, bool mute) {
    uint8_t sreg = SREG;
    cli(); // the player runs in the interrupt
    if (mute) {
        ATM.muteChannel(voice);
    } else {
        ATM.unMuteChannel(voice);
    }
    SREG = sreg;
}

static void stopEffect() {
    if (fxStep) {
        osc[fxVoice].vol = 0;
        setMute(fxVoice, false);
        fxStep = nullptr;
    }
}

static void startMusic() {
    stopEffect();
    ATM.play(musicEnabled ? SONG : SILENCE);
}

void initSounds() {
    startMusic();
}

void sfx(Sfx s) {
    if (!soundEnabled) {
        return;
    }
    Effect e;
    memcpy_P(&e, &SOUNDS[(uint8_t)s], sizeof(e));
    uint8_t priority = e.flags & 0x0F;
    if (fxStep && priority < fxPriority) {
        return; // a more important one plays
    }
    stopEffect();
    fxStep = e.steps;
    fxStepsLeft = e.n;
    fxFrames = 0;
    fxPriority = priority;
    fxVoice = e.flags & NOISE ? VOICE_NOISE : VOICE_TONE;
    fxVolume = e.flags & SOFT ? VOLUME_SOFT : VOLUME;
    if (fxVoice == VOICE_NOISE) {
        fxVolume /= 2;
    }
    updateSounds(); // heard from this frame
}

void updateSounds() {
    if (!fxStep) {
        return;
    }
    if (fxFrames == 0) {
        if (fxStepsLeft == 0) {
            stopEffect();
            return;
        }
        Step st;
        memcpy_P(&st, fxStep, sizeof(st));
        fxStep++;
        fxStepsLeft--;
        fxFrames = st.frames;
        fxSlide = st.slide;
        fxFreq = st.freq;
    }
    setMute(fxVoice, true); // again every frame: the player lifts the mutes when the song loops
    uint8_t sreg = SREG;
    cli();
    if (fxVoice != VOICE_NOISE) {
        osc[fxVoice].freq = fxFreq;
    }
    osc[fxVoice].vol = fxFreq ? fxVolume : 0;
    SREG = sreg;
    int16_t f = (int16_t)fxFreq + fxSlide * 4;
    fxFreq = fxFreq == 0 ? 0 : f < 1 ? 1 : f;
    fxFrames--;
}

static uint8_t ledFrames = 0;

void blinkLed(uint8_t blinks) {
    ledFrames = blinks * FRAMES(16);
}

void updateLed() {
    if (ledFrames) {
        ledFrames--;
        arduboy.digitalWriteRGB(RGB_OFF, ledFrames & FRAMES(8) ? RGB_ON : RGB_OFF, RGB_OFF);
    }
}

bool soundOn() {
    return soundEnabled;
}

void setSoundOn(bool on) {
    if (on == soundEnabled) {
        return;
    }
    soundEnabled = on;
    if (on) {
        startMusic();
    } else {
        stopEffect();
        ATM.stop();
        osc[0].vol = osc[1].vol = osc[2].vol = osc[3].vol = 0;
    }
}

bool musicOn() {
    return musicEnabled;
}

void setMusicOn(bool on) {
    if (on == musicEnabled) {
        return;
    }
    musicEnabled = on;
    if (soundEnabled) {
        startMusic(); // the tune from the start, or the silence
    }
}
