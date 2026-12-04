// Everything to tune by ear, in one place. Levels are on the volume scale: 0 is
// silent, VOLUME_MAX is the top (gain 1, no change).
//
// Levels in dB, for VOLUME_MAX 64 and VOLUME_MIN_DB -18 (formula in gain.h):
//
//   level     0   1    8   16     24    32    40    48    56  64
//   dB   silent -18  -16 -13.7  -11.4  -9.1  -6.9  -4.6  -2.3   0
#pragma once
#include "channels.h"

// Number of volume levels above silent; the dB scale is in gain.h.
static constexpr int VOLUME_MAX = 64;

// Volume of the whole mix. Range: 0 to VOLUME_MAX. This and the channel levels
// are defaults: saved settings win.
static constexpr int VOLUME_LEVEL = 50;

// Volume level 1, the quietest audible one, in dB. Range: -90 (gain.h rounds
// anything lower to silence) to 0. Depends on the trimmer and speaker: see
// "Volume reference" in docs/hardware.md.
static constexpr float VOLUME_MIN_DB = -18.0f;

// The channels of the mix: one line each, up to Screen::MAX_BARS - 1. The names
// are the generators in channels.h and the samples in CMakeLists.txt (add_sound).
//
// level: default volume of the channel, a manual gain on top of its base gain
// (the measured match_db, see "Level matching" in docs/requirements.md). Lower
// levels only turn a channel down. Range: 0 to VOLUME_MAX.
static constexpr FunctionChannel FUNCTIONS[] = {
    // generator, level
    {BROWN_NOISE, 40},
};

// Loops play all the time.
static constexpr LoopChannel LOOPS[] = {
    // sample, level
    {RAIN, 60},
};

// A stinger plays once, at a random time between its min and max gap after the
// previous play ended (or after power-up). Gap range: 0 to 65535 seconds (16-bit
// random scaling in mixer.h), min at most max.
static constexpr StingerChannel STINGERS[] = {
    // sample, level, min gap s, max gap s
    {THUNDER, 56, 30, 90},
};

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units. Range: 20785 (lower overflows soft_limit()) to 32767 (full scale, no
// bend). Lower starts the bend earlier.
static constexpr int LIMITER_KNEE = 24576;
