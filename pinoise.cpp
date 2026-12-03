// Plays the mix of the channels in tuning.h through the Pico-Audio board.
#include <new>
#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "controls.h"
#include "gain.h"
#include "i2s_out.h"
#include "mixer.h"
#include "tuning.h"

// Output rate: the rate of the QOA samples and the noise (rate_hz in their .info
// files), so they play with no resampling. CMake checks that they all agree.
static constexpr uint SAMPLE_RATE = SAMPLE_RATE_HZ;

static constexpr uint PIN_DIN = 26;
static constexpr uint PIN_BCK = 27; // LRCK is BCK + 1 (GP28)

// Longer than any blocking operation will be (flash sector erase is about
// 400 ms worst case, see docs/requirements.md), short enough to recover fast.
static constexpr uint WATCHDOG_TIMEOUT_MS = 1000;

// Mixes one block into the output if it fits. False when the ring is full.
static bool pump(
    Mixer& mixer,
    I2sOut& out
) {
    static uint32_t block[BLOCK_FRAMES];
    if (out.free_frames() < BLOCK_FRAMES) return false;
    mixer.mix(block, BLOCK_FRAMES);
    out.write(block, BLOCK_FRAMES);
    return true;
}

int main() {
    stdio_init_all(); // enables USB reset so picotool can reflash without BOOTSEL
    static I2sOut out(PIN_DIN, PIN_BCK, SAMPLE_RATE);

    // One source per channel in tuning.h, built in static storage.
    static constexpr uint FUNCTION_COUNT = sizeof(FUNCTIONS) / sizeof(FunctionChannel);
    static constexpr uint LOOP_COUNT = sizeof(LOOPS) / sizeof(LoopChannel);
    static constexpr uint STINGER_COUNT = sizeof(STINGERS) / sizeof(StingerChannel);
    static constexpr uint SAMPLE_COUNT = LOOP_COUNT + STINGER_COUNT;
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
    static Mixer mixer(sources, count, volume_gain(VOLUME_LEVEL));
    static Controls controls(mixer, SAMPLE_RATE);

    while (pump(mixer, out)) {}

    // The loop feeds the watchdog only after mixing a block, which needs the
    // ring to drain, so a hang or a stalled DMA/PIO reboots. It does not check
    // that the output is correct. The real firmware must also feed only after
    // any other tasks have checked in.
    watchdog_enable(WATCHDOG_TIMEOUT_MS, true);
    out.start();

    while (true) {
        if (pump(mixer, out)) {
            watchdog_update();
            controls.update(BLOCK_FRAMES);
        }
    }
}
