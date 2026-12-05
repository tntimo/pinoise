#include "controls.h"
#include "pico/stdlib.h"
#include "bootsel.h"

// In the order of Controls::Button, with the board turned: see "Screen" in
// docs/hardware.md.
static constexpr uint BUTTON_PINS[] = {
    21, // POWER: key Y
    19, // LIGHT: key X
    17, // ANIMATION: key B
    15, // VOLUMES: key A
    3,  // PRESS
    18, // UP
    2,  // DOWN
    20, // LEFT
    16, // RIGHT
};

// A read every 20 ms: longer than contact bounce, still feels instant.
static constexpr uint32_t POLLS_PER_SECOND = 50;
// BOOTSEL is read every 5th poll (100 ms), as its read stops interrupts.
static constexpr uint32_t BOOTSEL_POLLS = 5;
// A held up or down repeats after 400 ms (longer than a deliberate single press),
// then every 100 ms.
static constexpr uint32_t REPEAT_DELAY_POLLS = 20;
static constexpr uint32_t REPEAT_POLLS = 5;
// Levels per step: with the dB range in tuning.h, under the roughly 1 dB a
// listener notices, and half as many presses as single levels.
static constexpr int LEVEL_STEP = 2;
// The display light goes off after a minute without a press.
static constexpr uint32_t LIGHT_TIMEOUT_POLLS = 60 * POLLS_PER_SECOND;

Controls::Controls(
    Mixer& mixer,
    uint32_t rate
)
    : mixer_(mixer), poll_frames_(rate / POLLS_PER_SECOND) {
    static_assert(count_of(BUTTON_PINS) == BUTTON_COUNT);
    // The buttons pull their pin to ground. With no screen board the pull-ups
    // read every button as released.
    for (uint pin : BUTTON_PINS) {
        gpio_init(pin);
        gpio_pull_up(pin);
    }
}

void Controls::update(uint32_t frames) {
    elapsed_ += frames;
    if (elapsed_ < poll_frames_) return;
    elapsed_ -= poll_frames_;
    poll_screen_board();
    if (++polls_ % BOOTSEL_POLLS == 0) poll_bootsel();
}

bool Controls::fired(Button button) {
    if (gpio_get(BUTTON_PINS[button])) {
        held_[button] = 0;
        return false;
    }
    uint32_t held = ++held_[button];
    if (held == 1) return true;
    if (button != UP && button != DOWN) return false;
    return held > REPEAT_DELAY_POLLS && (held - REPEAT_DELAY_POLLS) % REPEAT_POLLS == 0;
}

void Controls::poll_screen_board() {
    bool press[BUTTON_COUNT];
    bool down = false;
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        press[i] = fired((Button)i);
        down = down || held_[i] > 0;
    }
    if (down) idle_polls_ = 0;
    else if (++idle_polls_ >= LIGHT_TIMEOUT_POLLS) lit_ = false;

    if (wait_release_) {
        wait_release_ = down;
        return;
    }
    if (!lit_) {
        bool wake = down;
        lit_ = wait_release_ = wake;
        if (wake) page_ = VOLUMES_PAGE;
        return;
    }
    if (press[LIGHT]) {
        lit_ = false;
        wait_release_ = true;
        return;
    }
    if (press[ANIMATION]) page_ = ANIMATION_PAGE;
    if (press[VOLUMES]) page_ = VOLUMES_PAGE;
    uint32_t& selected = selected_[page_];
    if (press[LEFT] && selected > 0) --selected;
    if (press[RIGHT] && selected + 1 < page().count) ++selected;
    uint32_t index = page().first + selected;
    Fader& fader = mixer_.fader(index);
    if (press[UP]) fader.set_level(fader.level() + LEVEL_STEP);
    if (press[DOWN]) fader.set_level(fader.level() - LEVEL_STEP);
    if (press[POWER]) mixer_.set_on(index, !fader.on());
}

void Controls::poll_bootsel() {
    bool pressed = bootsel_pressed();
    if (pressed && !bootsel_was_pressed_) {
        Mode now = mode();
        apply(now == Mode::ALL ? Mode::SAMPLES : now == Mode::SAMPLES ? Mode::OFF : Mode::ALL);
    }
    bootsel_was_pressed_ = pressed;
}

Controls::Mode Controls::mode() const {
    if (!mixer_.master().on()) return Mode::OFF;
    for (uint32_t i = 0; i < mixer_.source_count(); ++i) {
        const Source& s = mixer_.source(i);
        if (s.generated() && !s.on()) return Mode::SAMPLES;
    }
    return Mode::ALL;
}

void Controls::apply(Mode mode) {
    mixer_.master().set_on(mode != Mode::OFF);
    for (uint32_t i = 0; i < mixer_.source_count(); ++i) {
        Source& s = mixer_.source(i);
        s.set_on(!(mode == Mode::SAMPLES && s.generated()));
    }
}
