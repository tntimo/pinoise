// Mixes the sources into blocks of stereo frames. A source is a generator, a loop
// or a stinger; a new kind is a new Source subclass.
#pragma once
#include <stdint.h>
#include <algorithm>
#include "channels.h"
#include "gain.h"
#include "noise.h"
#include "sample.h"

// Frames mixed per call: short enough to feed the watchdog far inside its timeout
// and apply gains often, long enough to spread each virtual call over the block.
static constexpr uint32_t BLOCK_FRAMES = 32;

// The levels a fader goes through. The value it stands for is level * unit.
struct Range {
    int min;
    int max;
    int step; // levels per press
    int unit; // what one level is worth, shown under the bar
};

// Volume levels, one level per press.
static constexpr Range VOLUME_RANGE = {0, VOLUME_MAX, 1, 1};
// The wobble cycle in seconds and the fade time in minutes: one level is the step
// in tuning.h.
static constexpr Range SECONDS_RANGE = {1, WOBBLE_SPEED_MAX_S / WOBBLE_SPEED_STEP_S, 1, WOBBLE_SPEED_STEP_S};
static constexpr Range MINUTES_RANGE = {1, FADE_MAX_MINUTES / FADE_STEP_MINUTES, 1, FADE_STEP_MINUTES};

// A fader: a level and an on/off switch.
class Fader {
public:
    // name is the label on the screen. match_db is a fixed gain in dB, applied with
    // the gain of the level. The fader starts on, at default_level.
    Fader(
        const char* name,
        float match_db,
        int default_level,
        const Range& range = VOLUME_RANGE
    )
        : name_(name), match_db_(match_db), range_(range) {
        set_level(default_level);
    }

    const char* name() const { return name_; }
    const Range& range() const { return range_; }

    // Level, within the range (set_level clamps), kept while off.
    int level() const { return level_; }
    void set_level(int level) {
        level_ = std::clamp(level, range_.min, range_.max);
        apply();
    }
    // What the level stands for, shown on the screen.
    int value() const { return level_ * range_.unit; }
    // Sets the level nearest to value, among those a press can reach from the
    // range's minimum.
    void set_value(int value) {
        int level = std::clamp((value + range_.unit / 2) / range_.unit, range_.min, range_.max);
        set_level(range_.min + (level - range_.min + range_.step / 2) / range_.step * range_.step);
    }

    bool on() const { return on_; }
    void set_on(bool on) {
        on_ = on;
        apply();
    }

    // 0 when off.
    int32_t gain() const { return gain_; }
    // The gain the fader would have at another level.
    int32_t gain_at(int level) const { return on_ ? fader_gain(match_db_, level) : 0; }

private:
    void apply() { gain_ = on_ ? fader_gain(match_db_, level_) : 0; }

    const char* name_;
    float match_db_;
    Range range_;
    int level_ = 0;
    bool on_ = true;
    int32_t gain_ = 0;
};

// The faders shown side by side on one page: count faders from index first.
struct FaderPage {
    uint32_t first;
    uint32_t count;
};

// The pages: volumes, then animation.
static constexpr uint32_t VOLUMES_PAGE = 0;
static constexpr uint32_t ANIMATION_PAGE = 1;
static constexpr uint32_t PAGE_COUNT = 2;

// A channel in the mix, and its own fader. The mixer skips a source with gain 0.
class Source : public Fader {
public:
    // match_db levels the source against the others
    // (sounds/processing/loudness.py).
    using Fader::Fader;

    virtual ~Source() = default;

    // Adds the next n frames, times gain, to out.
    virtual void add_to(int32_t* out, uint32_t n, int32_t gain) = 0;

    // True for a source that is not a recording.
    virtual bool generated() const { return false; }
};

// A generator function, one sample per frame.
class GeneratorSource : public Source {
public:
    explicit GeneratorSource(const FunctionChannel& c)
        : Source(c.generator.name, c.generator.match_db, c.level), next_(c.generator.next) {}

    void add_to(int32_t* out, uint32_t n, int32_t gain) override {
        for (uint32_t i = 0; i < n; ++i) out[i] += scale(next_(), gain);
    }
    bool generated() const override { return true; }

private:
    int16_t (*next_)();
};

// A sample: a loop plays all the time and restarts at its end; a stinger plays
// once, then again after a random gap.
class SampleSource : public Source {
public:
    // rate is the output rate, which is the sample's.
    SampleSource(
        const LoopChannel& c,
        uint32_t rate
    )
        : SampleSource(c.loop.file, c.level, rate, true, 0, 0) {}

    SampleSource(
        const StingerChannel& c,
        uint32_t rate
    )
        : SampleSource(c.stinger.file, c.level, rate, false, c.gap_min_s, c.gap_max_s) {}

    void add_to(int32_t* out, uint32_t n, int32_t gain) override {
        for (uint32_t i = 0; i < n; ++i) out[i] += scale(frame(), gain);
    }

private:
    SampleSource(
        const SoundFile& file,
        int default_level,
        uint32_t rate,
        bool loop,
        uint32_t gap_min_s,
        uint32_t gap_max_s
    )
        : Source(file.name, file.match_db, default_level),
          sample_(file.begin, file.end, loop, rate, file.preemphasis),
          loop_(loop), rate_(rate), gap_min_s_(gap_min_s), gap_max_s_(gap_max_s),
          wait_(loop ? 0 : gap_frames()) {
        if (loop) sample_.start();
    }

    int32_t frame() {
        if (loop_) return sample_.next();
        if (!sample_.active() && wait_-- == 0) sample_.start();
        bool was_active = sample_.active();
        int32_t next = sample_.next();
        if (was_active && !sample_.active()) wait_ = gap_frames();
        return next;
    }

    uint32_t gap_frames() const {
        uint32_t span = gap_max_s_ - gap_min_s_;
        uint32_t seconds = gap_min_s_ + (((uint16_t)rand16() * span) >> 16);
        return seconds * rate_;
    }

    Sample sample_;
    bool loop_;
    uint32_t rate_;
    uint32_t gap_min_s_, gap_max_s_;
    uint32_t wait_; // stinger: frames until the next play
};

class Mixer {
public:
    // The animation faders. The wobble and the fade change the level played, not
    // the levels of the faders they act on.
    enum Animation { WOBBLE, WOBBLE_SPEED, FADE, FADE_MIN, ANIMATION_COUNT };

    // Mixes sources[0..count), each through its own fader, then through the
    // master fader, which starts at master_level. The sources must outlive the
    // mixer.
    Mixer(
        Source* const* sources,
        uint32_t count,
        int master_level
    )
        : sources_(sources), source_count_(count), master_("MASTER VOLUME", 0.0f, master_level) {}

    Fader& master() { return master_; }

    uint32_t source_count() const { return source_count_; }
    Source& source(uint32_t i) const { return *sources_[i]; }

    // All the faders: the master, one per source, then the animation's.
    uint32_t volume_count() const { return source_count_ + 1; }
    uint32_t fader_count() const { return volume_count() + ANIMATION_COUNT; }
    Fader& fader(uint32_t i) {
        if (i == 0) return master_;
        if (i < volume_count()) return source(i - 1);
        return animation_[i - volume_count()];
    }
    // Switches fader i. The two faders of an animation effect (WOBBLE and WOBBLE_SPEED,
    // FADE and FADE_MIN) switch together.
    void set_on(uint32_t i, bool on) {
        fader(i).set_on(on);
        if (i >= volume_count()) fader(volume_count() + ((i - volume_count()) ^ 1)).set_on(on);
    }
    // Page p, below PAGE_COUNT.
    FaderPage page(uint32_t p) const {
        if (p == VOLUMES_PAGE) return {0, volume_count()};
        return {volume_count(), ANIMATION_COUNT};
    }

    // Mixes n frames, n at most BLOCK_FRAMES, into out as stereo words: the same
    // 16-bit sample in both halves.
    void mix(uint32_t* out, uint32_t n);

    // The level fader i plays at now: its level with the wobble (a source) or
    // the fade (the master) applied, 0 when it is off.
    int playing_level(uint32_t i) const;
    // True while the wobble acts on source fader i, or the fade on the master.
    bool animated(uint32_t i) const {
        if (i == 0) return animation_[FADE].on();
        return i < volume_count() && animation_[WOBBLE].on();
    }

private:
    // How many volume levels the fade has taken off the master by now.
    int fade_levels() const;
    // Moves the wobble and the fade n frames on.
    void animate(uint32_t n);
    // How many volume levels the wobble adds to source i now, negative when it
    // takes off.
    int wobble_levels(uint32_t i) const;

    Source* const* sources_;
    const uint32_t source_count_;
    Fader master_;
    Fader animation_[ANIMATION_COUNT] = {
        // Labels must fit the bar height (screen.cpp), in the characters of font.h.
        {"WOBBLE VOLUME", 0.0f, WOBBLE_LEVEL},
        {"WOBBLE CYCLE SEC", 0.0f, WOBBLE_SPEED_S / SECONDS_RANGE.unit, SECONDS_RANGE},
        {"FADE DELTA LEVEL", 0.0f, FADE_LEVEL},
        {"FADE IN MINUTES", 0.0f, FADE_MINUTES / MINUTES_RANGE.unit, MINUTES_RANGE},
    };
    static_assert(WOBBLE_SPEED_S % SECONDS_RANGE.unit == 0, "WOBBLE_SPEED_S must be a multiple of the step");
    static_assert(FADE_MINUTES % MINUTES_RANGE.unit == 0, "FADE_MINUTES must be a multiple of the step");
    float wobble_s_ = 0.0f;  // since the master was switched on
    uint32_t on_frames_ = 0; // since the master was switched on
    int32_t sum_[BLOCK_FRAMES];
};
