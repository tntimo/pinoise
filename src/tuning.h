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

// Animation: default levels of its four bars, 0 to 64. Saved settings win. A
// change in dB is relative to the set volume of a sound.
//
// WOBBLE: how far each sound swings above and below its set volume:
// 6 dB (WOBBLE_MAX_DB) * level / 64. 22 is up to 2 dB louder and 2 dB quieter.
static constexpr int WOBBLE_LEVEL = 22;
// SPEED: how long one swing takes, from 120 s at 0 (WOBBLE_SLOWEST_S) to 10 s at
// 64 (WOBBLE_FASTEST_S), each level shorter by the same ratio:
// 120 s * (10 / 120) ^ (level / 64). 24 gives 47 s.
static constexpr int SPEED_LEVEL = 24;
// FADE: the final volume change: 12 dB (FADE_MAX_DB) * (level - 32) / 32. The
// middle, 32, is no change. 16 ends 6 dB quieter than set.
static constexpr int FADE_LEVEL = 16;
// MINUTES: time from switch-on to the final change. One level is one minute.
static constexpr int MINUTES_LEVEL = 60;

// The largest wobble, above and below the set volume (WOBBLE bar at the top),
// and the largest fade (FADE bar at either end), in dB.
static constexpr float WOBBLE_MAX_DB = 6.0f;
static constexpr float FADE_MAX_DB = 12.0f;

// Time of one swing at the bottom and top of the SPEED bar, in seconds.
static constexpr float WOBBLE_SLOWEST_S = 120.0f;
static constexpr float WOBBLE_FASTEST_S = 10.0f;

// The two wobble waves run this fraction above and below the speed, so the
// wobble grows and dies down about every 4 swings.
static constexpr float WOBBLE_DETUNE = 0.13f;

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units. Range: 20785 (lower overflows soft_limit()) to 32767 (full scale, no
// bend). Lower starts the bend earlier.
static constexpr int LIMITER_KNEE = 24576;
