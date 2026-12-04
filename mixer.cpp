#include "mixer.h"
#include "tuning.h"

// Soft limiter for the mix. Below the knee the signal passes unchanged. Above
// it the signal bends toward full scale and never reaches it, so peaks that add
// up are rounded instead of clipped. The curve is
// knee + room * t / (room + t), t being the excess over the knee; its slope is
// 1 at the knee, so there is no kink.
static int16_t soft_limit(int32_t x) {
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

void Mixer::mix(uint32_t* out, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) sum_[i] = 0;
    for (uint32_t i = 0; i < source_count_; ++i) {
        Source& s = *sources_[i];
        int32_t gain = s.gain();
        if (gain != 0) s.add_to(sum_, n, gain);
    }
    int32_t master = master_.gain();
    for (uint32_t i = 0; i < n; ++i) {
        uint16_t s = (uint16_t)scale(soft_limit(sum_[i]), master);
        out[i] = ((uint32_t)s << 16) | s;
    }
}
