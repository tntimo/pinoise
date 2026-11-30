// Fixed-point gains. Gain 2^15 is full scale (0 dB).
#pragma once
#include <math.h>
#include <stdint.h>
#include "tuning.h"

// A 16-bit sample times a gain of at most 2^15 fits in 32 bits, and the quietest
// level (about 4100) stays distinct from its neighbours.
static constexpr int GAIN_ONE = 1 << 15;

// Gain for a level in dB: GAIN_ONE * 10^(dB / 20). Gains above 0 dB are
// allowed, so apply them with scale().
inline int32_t db_gain(float db) {
    return (int32_t)(GAIN_ONE * powf(10.0f, db / 20.0f));
}

// Gain for a level from 0 (silent) to VOLUME_MAX (full scale). Levels 1 to
// VOLUME_MAX are evenly spaced in dB from VOLUME_MIN_DB up to 0 dB, so each step
// is the same size.
inline int32_t volume_gain(int level) {
    if (level <= 0) return 0;
    return db_gain(VOLUME_MIN_DB * (VOLUME_MAX - level) / (VOLUME_MAX - 1));
}

// sample * gain / GAIN_ONE. 64 bits: a gain above 0 dB overflows 32.
inline int32_t scale(int32_t sample, int32_t gain) {
    return (int32_t)(((int64_t)sample * gain) >> 15);
}

// Gain of a source: its match_db (the gain that levels it against the other
// sources) combined with its volume level.
inline int32_t source_gain(float match_db, int level) {
    return scale(db_gain(match_db), volume_gain(level));
}
