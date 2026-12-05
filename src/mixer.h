// Mixes any number of sources into blocks of stereo frames. The sources are
// generated noise and samples (loops and stingers); a new kind of source is a
// new Source subclass.
#pragma once
#include <stdint.h>
#include <algorithm>
#include "channels.h"
#include "gain.h"
#include "noise.h"
#include "sample.h"

// Frames mixed per call. 32 frames are 1.45 ms at 22.05 kHz: short enough that
// a level change is heard at once and the watchdog is fed far inside its
// timeout, long enough that the per-source virtual call is spread over 32 frames.
static constexpr uint32_t BLOCK_FRAMES = 32;

// A volume control: a level and an on/off switch.
class Fader {
public:
    // name is shown on the screen. match_db is a fixed gain under the level.
    // default_level is the volume level (gain.h) the fader starts at, on.
    Fader(
        const char* name,
        float match_db,
        int default_level
    )
        : name_(name), match_db_(match_db) {
        set_level(default_level);
    }

    const char* name() const { return name_; }

    // Volume level, 0 to VOLUME_MAX (set_level clamps), kept while off.
    int level() const { return level_; }
    void set_level(int level) {
        level_ = std::clamp(level, 0, VOLUME_MAX);
        apply();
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
    int level_ = 0;
    bool on_ = true;
    int32_t gain_ = 0;
};

// The faders shown side by side on one view of the screen: count of the mixer's,
// from first on.
struct FaderPage {
    uint32_t first;
    uint32_t count;
};

// The pages: volumes, then animation.
static constexpr uint32_t VOLUMES_PAGE = 0;
static constexpr uint32_t ANIMATION_PAGE = 1;
static constexpr uint32_t PAGE_COUNT = 2;

// A sound in the mix, with its own fader. A silent source stands still.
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

    // True if the animation wobbles its volume. A stinger has its own variability.
    virtual bool wobbles() const { return true; }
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
    bool wobbles() const override { return loop_; }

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
    // The faders of the animation: the wobble of the sources' volumes and the
    // fade of the master volume, which leave their faders as set.
    enum Animation { WOBBLE, WOBBLE_SPEED, FADE, FADE_MIN, ANIMATION_COUNT };

    // Mixes sources[0..count), each through its own fader, then through the
    // master fader, which starts at master_level. The sources must outlive the
    // mixer.
    Mixer(
        Source* const* sources,
        uint32_t count,
        int master_level
    )
        : sources_(sources), source_count_(count), master_("ALL", 0.0f, master_level) {
        for (Fader& fader : animation_) fader.set_on(false);
    }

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

private:
    // Moves the wobble and the fade n frames on.
    void animate(uint32_t n);
    // How many volume levels the wobble adds to source i now, negative when it
    // takes off.
    int wobble_levels(uint32_t i) const;
    // How many volume levels the fade has taken off the master by now.
    int fade_levels() const;

    Source* const* sources_;
    const uint32_t source_count_;
    Fader master_;
    Fader animation_[ANIMATION_COUNT] = {
        {"WOBBLE", 0.0f, WOBBLE_LEVEL},
        {"WOBBLE_SPEED", 0.0f, WOBBLE_SPEED_LEVEL},
        {"FADE", 0.0f, FADE_LEVEL},
        {"FADE_MIN", 0.0f, FADE_MIN_LEVEL},
    };
    float wobble_s_ = 0.0f;  // since the master was switched on
    uint32_t on_frames_ = 0; // since the master was switched on
    int32_t sum_[BLOCK_FRAMES];
};
