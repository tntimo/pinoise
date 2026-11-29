// Hardware test: plays quiet brown noise through the Pico-Audio board.
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "hardware/watchdog.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"
#include "i2s.pio.h"

static constexpr uint PIN_DIN = 26;
static constexpr uint PIN_BCK = 27; // LRCK is BCK + 1 (GP28)

// Common audio rate. The PCM5101A has no rate setting: it measures LRCK and
// BCK. 48 kHz with 32 BCK per LRCK (1.536 MHz) is listed in the datasheet's
// PLL table (Table 11, SLAS859C), used when SCK is grounded.
// The rate is produced in main() by the PIO clock divider.
static constexpr uint SAMPLE_RATE = 48000;

// Volume is a level from 0 (silent) to VOLUME_MAX (full scale). Levels 1 to
// VOLUME_MAX are the 64 audible ones, evenly spaced in dB from VOLUME_MIN_DB up
// to 0 dB, so each step is the same (0.29 dB). VOLUME_MIN_DB depends on the
// trimmer and speaker: see "Volume reference" in docs/hardware.md. Level 22 is
// -12 dB: quiet enough for a first test.
static constexpr int VOLUME_MAX = 64;
static constexpr int VOLUME_LEVEL = 28;
static constexpr float VOLUME_MIN_DB = -18.0f;

// Gain 2^15 is full scale. A 16-bit sample times a gain of at most 2^15 fits in
// 32 bits, and the quietest level (about 4100) stays distinct from its neighbours.
static constexpr int GAIN_ONE = 1 << 15;

// Gain for a level: 0 for level 0, else GAIN_ONE * 10^(dB / 20).
static int32_t volume_gain(int level) {
    if (level <= 0) return 0;
    float db = VOLUME_MIN_DB * (VOLUME_MAX - level) / (VOLUME_MAX - 1);
    return (int32_t)(GAIN_ONE * powf(10.0f, db / 20.0f));
}

// 100 ms: the usual rule of thumb for a press to feel instant, and much longer
// than a contact bounce (a few ms), so one press is almost never read twice.
static constexpr uint BUTTON_POLL_SAMPLES = SAMPLE_RATE / 10;

// Longer than any blocking operation will be (flash sector erase is about
// 400 ms worst case, see docs/requirements.md), short enough to recover fast.
static constexpr uint WATCHDOG_TIMEOUT_MS = 1000;

// Fed every 1024 samples (about 21 ms), far inside the watchdog timeout.
static constexpr uint WATCHDOG_FEED_MASK = 0x3FF;

// Any non-zero seed works (xorshift32 never reaches 0); this is Marsaglia's.
static uint32_t rng_state = 2463534242u;

// Pseudo-random 16-bit number (xorshift32, Marsaglia's 13/17/5 shifts, which
// give the full 2^32-1 period). The top bits are used: they are better mixed.
static int16_t rand16() {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (int16_t)(rng_state >> 16);
}

// Brown noise is random numbers added up over time (a random walk):
//   - Fast random jitter cancels out when summed; slow drift survives.
//     That boosts the low frequencies, which is the deep rumble.
//   - The leak pulls the sum back toward 0 each sample, so it can't wander
//     off. Removing 1/1024 per sample cuts everything below about 7.5 Hz
//     (48000 / 1024 / 2 pi), which is inaudible.
//   - The >> 6 makes each step at most 512. With the leak, the sum then has an
//     RMS of about 6700 (step RMS 295 * sqrt(512)), so peaks of 4 sigma
//     (about 27000) fit in 16 bits and clipping is rare.
static int16_t brown() {
    static int32_t y = 0;
    y += rand16() >> 6;
    y -= y >> 10;
    if (y > 32767) y = 32767;
    if (y < -32768) y = -32768;
    return (int16_t)y;
}

// Reads the BOOTSEL button (flash chip select pin), from raspberrypi/pico-examples
// picoboard/button. Runs from RAM with interrupts off. The wait loop is the
// example's value; estimated at 20-40 us (150 MHz, unmeasured), well under the
// 166 us the PIO FIFO holds (8 samples at 48 kHz).
static bool __no_inline_not_in_flash_func(bootsel_pressed)() {
    uint32_t flags = save_and_disable_interrupts();
    hw_write_masked(
        &ioqspi_hw->io[1].ctrl,
        GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
        IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS
    );
    // Lets the floated CS pin settle before reading it. 1000 is the value from
    // the official pico-examples button.c, not measured here. No sleep call:
    // flash is unavailable and sleep functions live in flash.
    for (volatile int i = 0; i < 1000; ++i);
    bool pressed = !(sio_hw->gpio_hi_in & SIO_GPIO_HI_IN_QSPI_CSN_BITS);
    hw_write_masked(
        &ioqspi_hw->io[1].ctrl,
        GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
        IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS
    );
    restore_interrupts(flags);
    return pressed;
}

int main() {
    stdio_init_all(); // enables USB reset so picotool can reflash without BOOTSEL
    PIO pio = pio0;
    uint sm = 0;
    uint offset = pio_add_program(pio, &i2s_program);
    // 2 PIO cycles per bit, 32 bits per frame (16 per channel, 2 channels).
    float clkdiv = (float)clock_get_hz(clk_sys) / (SAMPLE_RATE * 32 * 2);
    i2s_program_init(pio, sm, offset, PIN_DIN, PIN_BCK, clkdiv);

    // TEST ONLY: the loop just feeds the watchdog unconditionally, so it only
    // catches a total hang. It does not check that audio is actually playing.
    // The real firmware must feed it only after verifying the audio path
    // (and any other tasks) are alive.
    watchdog_enable(WATCHDOG_TIMEOUT_MS, true);

    const int32_t gain = volume_gain(VOLUME_LEVEL);
    uint32_t count = 0;
    bool playing = true;
    bool was_pressed = false;
    while (true) {
        // A press toggles playback.
        if (count % BUTTON_POLL_SAMPLES == 0) {
            bool pressed = bootsel_pressed();
            if (pressed && !was_pressed) playing = !playing;
            was_pressed = pressed;
        }
        uint16_t s = playing ? (uint16_t)((brown() * gain) / GAIN_ONE) : 0;
        pio_sm_put_blocking(pio, sm, ((uint32_t)s << 16) | s);
        if ((++count & WATCHDOG_FEED_MASK) == 0) watchdog_update();
    }
}
