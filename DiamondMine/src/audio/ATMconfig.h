#pragma once
// ATMlib's compile-time options (see its README), included before <ATMlib.h> in Sounds.cpp.
// The tune (song.h) uses volume, volume slides, transposition, vibrato, tempo, GOTO_ADV and STOP:
// everything else is left out. The sound effects write the oscillators themselves
// (Sounds.cpp), so they need only mute / unmute.

// The voices: the original had a triangle on channel 2; ATMlib's closest is the saw.
#define ATM_WAVE_PULSE 0
#define ATM_WAVE_SQUARE 1
#define ATM_WAVE_NOISE 2
#define ATM_WAVE_SAW 3
#define ATM_WAVE_OFF 255
#define ATM_WAVE_CH0 ATM_WAVE_PULSE
#define ATM_WAVE_CH1 ATM_WAVE_SQUARE
#define ATM_WAVE_CH2 ATM_WAVE_SAW
#define ATM_WAVE_CH3 ATM_WAVE_NOISE
#define ATM_ALT_WIRING 0

// The song calls one track deep: the channel tracks (12-15) REPEAT / GOTO tracks 0-11, which only RETURN.
#define ATM_STACK_DEPTH 1

#define ATM_FX_VOLUME 1
#define ATM_FX_VOL_SLIDE 1
#define ATM_FX_FREQ_SLIDE 0
#define ATM_FX_ARP 0
#define ATM_FX_NOISE 0
#define ATM_FX_TRANSPOSE 1
#define ATM_FX_TREMOLO 0
#define ATM_FX_VIBRATO 1
#define ATM_FX_GLISSANDO 0
#define ATM_FX_NOTE_CUT 0
#define ATM_FX_CUE 0
#define ATM_FX_TEMPO 1
#define ATM_FX_GOTO_ADV 1
#define ATM_FX_STOP 1

#define ATM_FUNC_STOP 1
#define ATM_FUNC_PAUSE 0
#define ATM_FUNC_RESUME 0
#define ATM_FUNC_PLAYPAUSE 0
#define ATM_FUNC_MUTE 1
#define ATM_FUNC_UNMUTE 1
#define ATM_FUNC_SFX 0
#define ATM_FUNC_TEMPO 0
#define ATM_FUNC_CUE 0

#define ATM_OCTAVE_2 1
#define ATM_OCTAVE_3 1
#define ATM_OCTAVE_4 1
#define ATM_OCTAVE_5 1
#define ATM_OCTAVE_6 1
#define ATM_OCTAVE_7 1
