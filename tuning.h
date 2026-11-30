// Everything to tune by ear, in one place. Levels are on the volume scale: 0 is
// silent, VOLUME_MAX is the top (gain 1, no change).
#pragma once

// Number of volume levels above silent; the dB scale is in gain.h.
static constexpr int VOLUME_MAX = 64;

// Volume of the whole mix, about -5 dB. The first guess (28, -10 dB) was too
// quiet on the board's speaker.
static constexpr int VOLUME_LEVEL = 45;

// Volume level 1, the quietest audible one, in dB. Depends on the trimmer and
// speaker: see "Volume reference" in docs/hardware.md.
static constexpr float VOLUME_MIN_DB = -18.0f;

// Level of each source before the mix, a manual gain on top of its base gain
// (the measured match_db, see "Level matching" in docs/requirements.md). Lower
// levels only turn a source down. The noise is about -4 dB: it was too loud
// against the samples.
static constexpr int NOISE_LEVEL = 40;
static constexpr int SAMPLE_LEVEL = VOLUME_MAX;

// A stinger starts at a random time in this range after the previous play ended
// (or after power-up). Loops are steady, stingers rare.
static constexpr unsigned STINGER_GAP_MIN_S = 20;
static constexpr unsigned STINGER_GAP_MAX_S = 60;

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units where full scale is 2^15 - 1. 3/4 of it leaves the top quarter for the
// bend.
static constexpr int LIMITER_KNEE = 24576;
