#include "noise.h"

// Any non-zero seed works (xorshift32 never reaches 0); this is Marsaglia's.
static uint32_t rng_state = 2463534242u;

// xorshift32, Marsaglia's 13/17/5 shifts, which give the full 2^32-1 period.
// The top bits are used: they are better mixed.
int16_t rand16() {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (int16_t)(rng_state >> 16);
}

// Brown noise is random numbers added up over time (a random walk):
//   - Fast random jitter cancels out when summed; slow drift survives.
//     That boosts the low frequencies, which is the deep rumble.
//   - The leak pulls the sum back toward 0 each sample, so it can't wander
//     off. Removing 1/1024 per sample cuts everything below
//     SAMPLE_RATE / 1024 / 2 pi, which is inaudible at the rate in use.
//   - The >> 6 makes each step at most 512. With the leak, the sum then has an
//     RMS of about 6700 (step RMS 295 * sqrt(512)), so peaks of 4 sigma
//     (about 27000) fit in 16 bits and clipping is rare.
int16_t brown() {
    static int32_t y = 0;
    y += rand16() >> 6;
    y -= y >> 10;
    if (y > 32767) y = 32767;
    if (y < -32768) y = -32768;
    return (int16_t)y;
}
