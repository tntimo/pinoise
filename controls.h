// User input. For now the BOOTSEL button, which cycles test modes: every source
// at its default level, the recordings alone (to compare their levels), then
// silence.
#pragma once
#include <stdint.h>
#include "mixer.h"

class Controls {
public:
    Controls(
        Mixer& mixer,
        uint32_t rate
    );

    // Call after each mixed block, with its frame count. Reads the button every
    // 100 ms: the usual rule of thumb for a press to feel instant, and much longer
    // than a contact bounce (a few ms), so one press is almost never read twice.
    void update(uint32_t frames);

private:
    enum class Mode { MIX, SAMPLES, OFF };

    void poll();
    void apply(Mode mode);

    Mixer& mixer_;
    const uint32_t poll_frames_;
    uint32_t elapsed_ = 0;
    bool was_pressed_ = false;
    Mode mode_ = Mode::MIX;
};
