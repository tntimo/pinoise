// Plays the mix of the channels in tuning.h through the Pico-Audio board, with
// the screen board, if fitted, to set it.
#include <new>
#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "controls.h"
#include "i2s_out.h"
#include "mixer.h"
#include "screen.h"
#include "settings.h"
#include "tuning.h"

// Output rate: the rate of the QOA samples and the noise (rate_hz in their .info
// files), so they play with no resampling. CMake checks that they all agree.
static constexpr uint SAMPLE_RATE = SAMPLE_RATE_HZ;

static constexpr uint PIN_DIN = 26;
static constexpr uint PIN_BCK = 27; // LRCK is BCK + 1 (GP28)

// Queue in normal play, which delays level changes. 2048 frames (93 ms) cover a
// QOA frame decode (about 1 ms, unmeasured), the BOOTSEL read, a screen bar and
// a flash page program.
static constexpr uint32_t QUEUE_FRAMES = 2048;

// Queue before a flash sector erase: 350 ms, over the erase's maximum ("Audio
// buffering" in docs/requirements.md).
static constexpr uint32_t ERASE_QUEUE_FRAMES = SAMPLE_RATE * 350 / 1000;
static_assert(ERASE_QUEUE_FRAMES < RING_FRAMES, "the ring is too short");

// Longer than any blocking operation (the longest is a flash sector erase), short
// enough to recover fast.
static constexpr uint WATCHDOG_TIMEOUT_MS = 1000;

// Mixes one block into the output if at most limit frames are then queued. False
// when there is no room.
static bool pump(
    Mixer& mixer,
    I2sOut& out,
    uint32_t limit
) {
    static uint32_t block[BLOCK_FRAMES];
    if (out.queued_frames() + BLOCK_FRAMES > limit) return false;
    mixer.mix(block, BLOCK_FRAMES);
    out.write(block, BLOCK_FRAMES);
    return true;
}

int main() {
    stdio_init_all(); // enables USB reset so picotool can reflash without BOOTSEL
    static I2sOut out(PIN_DIN, PIN_BCK, SAMPLE_RATE);

    // One source per channel in tuning.h, built in static storage.
    static constexpr uint FUNCTION_COUNT = count_of(FUNCTIONS);
    static constexpr uint LOOP_COUNT = count_of(LOOPS);
    static constexpr uint STINGER_COUNT = count_of(STINGERS);
    static constexpr uint SAMPLE_COUNT = LOOP_COUNT + STINGER_COUNT;
    static constexpr uint FADER_COUNT = 1 + FUNCTION_COUNT + SAMPLE_COUNT; // with the master
    static_assert(FADER_COUNT <= Screen::MAX_BARS, "too many channels in tuning.h for the screen");
    static_assert(
        FUNCTION_COUNT + SAMPLE_COUNT <= count_of(WOBBLE_FASTER_PERCENT),
        "a channel in tuning.h has no WOBBLE_FASTER_PERCENT"
    );
    static_assert(Mixer::ANIMATION_COUNT <= Screen::MAX_BARS, "too many animation faders for the screen");
    static_assert(
        FADER_COUNT + Mixer::ANIMATION_COUNT <= Settings::MAX_FADERS,
        "too many channels in tuning.h for the settings"
    );
    alignas(GeneratorSource) static unsigned char function_storage[FUNCTION_COUNT][sizeof(GeneratorSource)];
    alignas(SampleSource) static unsigned char sample_storage[SAMPLE_COUNT][sizeof(SampleSource)];
    static Source* sources[FUNCTION_COUNT + SAMPLE_COUNT];
    uint count = 0;
    uint samples = 0;
    for (uint i = 0; i < FUNCTION_COUNT; ++i) {
        sources[count++] = new (function_storage[i]) GeneratorSource(FUNCTIONS[i]);
    }
    for (uint i = 0; i < LOOP_COUNT; ++i) {
        sources[count++] = new (sample_storage[samples++]) SampleSource(LOOPS[i], SAMPLE_RATE);
    }
    for (uint i = 0; i < STINGER_COUNT; ++i) {
        sources[count++] = new (sample_storage[samples++]) SampleSource(STINGERS[i], SAMPLE_RATE);
    }
    static Mixer mixer(sources, count, VOLUME_LEVEL);
    static Settings settings(mixer, SAMPLE_RATE); // restores the saved levels
    static Controls controls(mixer, SAMPLE_RATE);
    static Screen screen(mixer);
    screen.init(controls.page(), controls.selected());

    while (pump(mixer, out, QUEUE_FRAMES)) {}

    // The loop feeds the watchdog only after mixing a block, which needs the
    // ring to drain, so a hang or a stalled DMA/PIO reboots. It does not check
    // that the output is correct. The real firmware must also feed only after
    // any other tasks have checked in.
    watchdog_enable(WATCHDOG_TIMEOUT_MS, true);
    out.start();

    while (true) {
        if (!pump(mixer, out, QUEUE_FRAMES)) {
            screen.update(controls.page(), controls.selected()); // with the queue full
            continue;
        }
        watchdog_update();
        controls.update(BLOCK_FRAMES);
        screen.set_light(controls.lit());
        if (settings.update(BLOCK_FRAMES)) {
            // An erase outlasts the normal queue: lengthen it first.
            if (settings.needs_erase()) {
                while (pump(mixer, out, ERASE_QUEUE_FRAMES)) watchdog_update();
            }
            settings.save();
        }
    }
}
