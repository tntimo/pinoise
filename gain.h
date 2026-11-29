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

// Soft limiter for the mix. Below the knee the signal passes unchanged. Above
// it the signal bends toward full scale and never reaches it, so peaks that add
// up are rounded instead of clipped. The curve is
// knee + room * t / (room + t), t being the excess over the knee; its slope is
// 1 at the knee, so there is no kink.
inline int16_t soft_limit(int32_t x) {
    constexpr int32_t KNEE = LIMITER_KNEE;
    constexpr int32_t ROOM = 32767 - KNEE;
    // Larger inputs saturate anyway, and the clamp keeps ROOM * t in 32 bits.
    constexpr int32_t MAX_IN = 200000;
    int32_t a = x < 0 ? -x : x;
    if (a > MAX_IN) a = MAX_IN;
    if (a > KNEE) {
        int32_t t = a - KNEE;
        a = KNEE + ROOM * t / (ROOM + t);
    }
    return (int16_t)(x < 0 ? -a : a);
}
