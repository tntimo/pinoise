#include "mixer.h"
#include <math.h>
#include "tuning.h"

static constexpr float TWO_PI = 6.2831853f;
static constexpr uint32_t FRAMES_PER_MINUTE = 60 * SAMPLE_RATE_HZ;

// A fader's level as a fraction of the top.
static float fraction(const Fader& fader) {
    return (float)fader.level() / VOLUME_MAX;
}

void Mixer::animate(uint32_t n) {
    // While the master is off, the wobble and the fade stay at their start.
    if (!master_.on()) {
        phases_[0] = phases_[1] = 0.0f;
        on_frames_ = 0;
        return;
    }
    // Counts up to the longest fade, VOLUME_MAX minutes.
    constexpr uint32_t LONGEST = VOLUME_MAX * FRAMES_PER_MINUTE;
    if (on_frames_ < LONGEST) on_frames_ += n;

    float period = WOBBLE_SLOWEST_S * powf(WOBBLE_FASTEST_S / WOBBLE_SLOWEST_S, fraction(animation_[SPEED]));
    float turns = n / (period * SAMPLE_RATE_HZ);
    phases_[0] = fmodf(phases_[0] + turns * (1 + WOBBLE_DETUNE), 1.0f);
    phases_[1] = fmodf(phases_[1] + turns * (1 - WOBBLE_DETUNE), 1.0f);
}

float Mixer::animation_db(uint32_t i) const {
    float db = 0.0f;
    if (animation_[WOBBLE].on() && animation_[SPEED].on()) {
        // The sources are spread over a turn, so they move against each other.
        float shift = (float)i / source_count_;
        float waves = sinf(TWO_PI * (phases_[0] + shift)) + sinf(TWO_PI * (phases_[1] + shift));
        db += WOBBLE_MAX_DB * fraction(animation_[WOBBLE]) * waves / 2;
    }
    if (animation_[FADE].on() && animation_[MINUTES].on()) {
        uint32_t length = animation_[MINUTES].level() * FRAMES_PER_MINUTE;
        float done = on_frames_ < length ? (float)on_frames_ / length : 1.0f;
        // The fade bar is the final change, none at its middle, reached gradually.
        db += FADE_MAX_DB * (2 * fraction(animation_[FADE]) - 1) * done;
    }
    return db;
}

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
    animate(n);
    for (uint32_t i = 0; i < source_count_; ++i) {
        Source& s = *sources_[i];
        int32_t gain = scale(s.gain(), db_gain(animation_db(i)));
        if (gain != 0) s.add_to(sum_, n, gain);
    }
    int32_t master = master_.gain();
    for (uint32_t i = 0; i < n; ++i) {
        uint16_t s = (uint16_t)scale(soft_limit(sum_[i]), master);
        out[i] = ((uint32_t)s << 16) | s;
    }
}
