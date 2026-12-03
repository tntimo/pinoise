// Mixes any number of sources into blocks of stereo frames. The sources are
// generated noise and samples (loops and stingers); a new kind of source is a
// new Source subclass.
#pragma once
#include <atomic>
#include <stdint.h>
#include "channels.h"
#include "gain.h"
#include "noise.h"
#include "sample.h"

// Frames mixed per call. 32 frames are 1.45 ms at 22.05 kHz: short enough that
// a level change is heard at once and the watchdog is fed far inside its
// timeout, long enough that the per-source virtual call is spread over 32 frames.
static constexpr uint32_t BLOCK_FRAMES = 32;

class Source {
public:
    virtual ~Source() = default;

    // name is for a menu. match_db is the gain that levels the source against
    // the others (sounds/processing/loudness.py). default_level is the volume
    // level (gain.h) the source starts at.
    Source(
        const char* name,
        float match_db,
        int default_level
    )
        : name_(name), match_db_(match_db), default_level_(default_level) {
        set_level(default_level);
    }

    const char* name() const { return name_; }
    int default_level() const { return default_level_; }

    // Volume level of this source in the mix: 0 mutes it, and a muted source
    // stands still. One thread at a time may set it (the UI's); the mixer reads
    // the gain once per block, so it sees the old gain or the new one, never a
    // mix of both.
    int level() const { return level_; }
    void set_level(int level) {
        level_ = level;
        gain_.store(source_gain(match_db_, level), std::memory_order_relaxed);
    }

    // Gain the mixer applies to the frames of add_to().
    int32_t gain() const { return gain_.load(std::memory_order_relaxed); }

    // Adds the next n frames, times gain, to out.
    virtual void add_to(int32_t* out, uint32_t n, int32_t gain) = 0;

    // True for a source that is not a recording.
    virtual bool generated() const { return false; }

private:
    const char* name_;
    float match_db_;
    int default_level_;
    int level_ = 0;
    std::atomic<int32_t> gain_{0};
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
    // Mixes sources[0..count), each at its own level, then applies the master
    // gain. The sources must outlive the mixer.
    Mixer(
        Source* const* sources,
        uint32_t count,
        int32_t gain
    )
        : sources_(sources), source_count_(count), gain_(gain) {}

    // The sources, for a menu and for setting their levels.
    uint32_t source_count() const { return source_count_; }
    Source& source(uint32_t i) const { return *sources_[i]; }

    // Mixes n frames, n at most BLOCK_FRAMES, into out as stereo words: the same
    // 16-bit sample in both halves.
    void mix(uint32_t* out, uint32_t n);

private:
    Source* const* sources_;
    const uint32_t source_count_;
    const int32_t gain_;
    int32_t sum_[BLOCK_FRAMES];
};
