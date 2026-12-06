// Everything to tune by ear, in one place. Levels are on the volume scale: 0 is
// silent, 64 (VOLUME_MAX) is the top (gain 1, no change).
//
// Levels in dB, for VOLUME_MAX 64 and VOLUME_MIN_DB -18 (formula in gain.h):
//
//   level     0   1    8   16     24    32    40    48    56  64
//   dB   silent -18  -16 -13.7  -11.4  -9.1  -6.9  -4.6  -2.3   0
#pragma once
#include "channels.h"

// Number of volume levels above silent; the dB scale is in gain.h.
static constexpr int VOLUME_MAX = 64;

// Volume of the whole mix. Range: 0 to 64. This and the channel levels are
// defaults: saved settings win.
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
// levels only turn a channel down. Range: 0 to 64.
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

// Animation: default levels of its four bars. Saved settings win. Changes are
// relative to the set volume.
//
// WOBBLE: how many volume levels each channel swings above and below its set
// volume. Range: 0 to 64.
static constexpr int WOBBLE_LEVEL = 5;
// WOBBLE_SPEED: how long one swing takes, in seconds. The bar goes from one step
// to the maximum, a step per press.
static constexpr int WOBBLE_SPEED_STEP_S = 5;
static constexpr int WOBBLE_SPEED_MAX_S = 300;
static constexpr int WOBBLE_SPEED_S = 50;
// FADE: how many volume levels the mix drops by at the end. Range: 0 to 64.
// A drop at or above the set volume ends silent, sooner than FADE_MINUTES. A mix set
// at 50 ends at 30 with 20, and silent with 50 or more.
static constexpr int FADE_LEVEL = 10;
// FADE_MINUTES: time from switch-on to the final change, in minutes. The bar goes
// from one step to the maximum, a step per press.
static constexpr int FADE_STEP_MINUTES = 10;
static constexpr int FADE_MAX_MINUTES = 600;
static constexpr int FADE_MINUTES = 180;

// Speed of each channel's wobble against the WOBBLE_SPEED_S period, in percent, in
// the order of the channels (generators, loops, stingers): 11 is 11% faster, -17 is
// 17% slower. Prime numbers and different, so the channels never fall into step.
static constexpr int WOBBLE_FASTER_PERCENT[] = {11, -17, 13};

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units. Range: 20785 (lower overflows soft_limit()) to 32767 (full scale, no
// bend). Lower starts the bend earlier.
static constexpr int LIMITER_KNEE = 24576;
