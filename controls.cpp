#include "controls.h"
#include "bootsel.h"

Controls::Controls(
    Mixer& mixer,
    uint32_t rate
)
    : mixer_(mixer), poll_frames_(rate / 10) {}

void Controls::update(uint32_t frames) {
    elapsed_ += frames;
    if (elapsed_ < poll_frames_) return;
    elapsed_ -= poll_frames_;
    poll();
}

void Controls::poll() {
    bool pressed = bootsel_pressed();
    if (pressed && !was_pressed_) {
        mode_ = mode_ == Mode::MIX ? Mode::SAMPLES : mode_ == Mode::SAMPLES ? Mode::OFF : Mode::MIX;
        apply(mode_);
    }
    was_pressed_ = pressed;
}

void Controls::apply(Mode mode) {
    for (uint32_t i = 0; i < mixer_.source_count(); ++i) {
        Source& s = mixer_.source(i);
        bool muted = mode == Mode::OFF || (mode == Mode::SAMPLES && s.generated());
        s.set_level(muted ? 0 : s.default_level());
    }
}
