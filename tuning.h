// Everything to tune by ear, in one place. Levels are on the volume scale: 0 is
// silent, VOLUME_MAX is the top (gain 1, no change).
//
// Levels in dB, for VOLUME_MAX 64 and VOLUME_MIN_DB -18 (formula in gain.h):
//
//   level     0   1    8   16     24    32    40    48    56  64
//   dB   silent -18  -16 -13.7  -11.4  -9.1  -6.9  -4.6  -2.3   0
#pragma once

// Number of volume levels above silent; the dB scale is in gain.h.
static constexpr int VOLUME_MAX = 64;

// Volume of the whole mix. Range: 0 to VOLUME_MAX.
static constexpr int VOLUME_LEVEL = 50;

// Volume level 1, the quietest audible one, in dB. Range: -90 (gain.h rounds
// anything lower to silence) to 0. Depends on the trimmer and speaker: see
// "Volume reference" in docs/hardware.md.
static constexpr float VOLUME_MIN_DB = -18.0f;

// Level of each source before the mix: a manual gain on top of its base gain
// (the measured match_db, see "Level matching" in docs/requirements.md). Lower
// levels only turn a source down. Range: 0 to VOLUME_MAX.
static constexpr int NOISE_LEVEL = 40;
static constexpr int SAMPLE_LEVEL = VOLUME_MAX;

// A stinger starts at a random time between these after the previous play ended
// (or after power-up). Loops are steady, stingers rare. Range: 0 to 65535
// seconds (16-bit random scaling in mixer.h), MIN at most MAX.
static constexpr unsigned STINGER_GAP_MIN_S = 30;
static constexpr unsigned STINGER_GAP_MAX_S = 90;

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units. Range: 20785 (lower overflows soft_limit()) to 32767 (full scale, no
// bend). Lower starts the bend earlier.
static constexpr int LIMITER_KNEE = 24576;
