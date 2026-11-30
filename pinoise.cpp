// Plays quiet brown noise mixed with a rain loop and random thunder through the
// Pico-Audio board.
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "hardware/watchdog.h"
#include "i2s.pio.h"
#include "bootsel.h"
#include "gain.h"
#include "noise.h"
#include "sample.h"
#include "sounds.h"
#include "tuning.h"

static constexpr uint PIN_DIN = 26;
static constexpr uint PIN_BCK = 27; // LRCK is BCK + 1 (GP28)

// Output rate: the rate of the QOA samples (RATE in sounds/qoa/make-qoa.sh,
// passed on by CMake), so they play with no resampling. The PCM5101A has no
// rate setting: it measures LRCK and BCK, which main() produces with the PIO
// clock divider (32 BCK per LRCK). The rates it accepts are not checked against
// the datasheet (SLAS859C).
static_assert(RAIN_RATE_HZ == THUNDER_RATE_HZ, "samples must share one rate");
static constexpr uint SAMPLE_RATE = RAIN_RATE_HZ;

// Base gain of each source, in dB: the match_db that makes the sources equally
// loud (sounds/processing/loudness.py). Never an amplification, so the encoded
// peak (see PEAK_DBFS in make-qoa.sh) stays under full scale.
static_assert(RAIN_MATCH_DB <= 0 && THUNDER_MATCH_DB <= 0 && NOISE_MATCH_DB <= 0, "a match_db amplifies");

// 100 ms: the usual rule of thumb for a press to feel instant, and much longer
// than a contact bounce (a few ms), so one press is almost never read twice.
static constexpr uint BUTTON_POLL_SAMPLES = SAMPLE_RATE / 10;

// Longer than any blocking operation will be (flash sector erase is about
// 400 ms worst case, see docs/requirements.md), short enough to recover fast.
static constexpr uint WATCHDOG_TIMEOUT_MS = 1000;

// Fed every 1024 samples (46 ms at 22.05 kHz), far inside the watchdog timeout.
static constexpr uint WATCHDOG_FEED_MASK = 0x3FF;

// Frames queued for the PIO: DMA reads this ring with no CPU help. 2048 frames
// (93 ms at 22.05 kHz) cover decoding one QOA frame (estimated about 1 ms,
// unmeasured) and the BOOTSEL read. A power of two, for the DMA ring wrap.
static constexpr uint RING_FRAMES_LOG2 = 11;
static constexpr uint RING_FRAMES = 1u << RING_FRAMES_LOG2;
alignas(RING_FRAMES * 4) static uint32_t ring[RING_FRAMES];

// Frames in the ring not yet played, given the write position.
static uint ring_fill(uint dma_channel, uint32_t write) {
    uint32_t read = ((uint32_t)dma_channel_hw_addr(dma_channel)->read_addr - (uint32_t)ring) / 4;
    return (write - read) & (RING_FRAMES - 1);
}

// Frames until the next thunder, random within the configured range.
static uint32_t thunder_gap_frames() {
    uint32_t span = THUNDER_GAP_MAX_S - THUNDER_GAP_MIN_S;
    uint32_t seconds = THUNDER_GAP_MIN_S + (((uint16_t)rand16() * span) >> 16);
    return seconds * SAMPLE_RATE;
}

int main() {
    stdio_init_all(); // enables USB reset so picotool can reflash without BOOTSEL
    PIO pio = pio0;
    uint sm = 0;
    uint offset = pio_add_program(pio, &i2s_program);
    // 2 PIO cycles per bit, 32 bits per frame (16 per channel, 2 channels).
    float clkdiv = (float)clock_get_hz(clk_sys) / (SAMPLE_RATE * 32 * 2);
    i2s_program_init(pio, sm, offset, PIN_DIN, PIN_BCK, clkdiv);

    static Sample rain(
        rain_qoa,
        rain_qoa_end,
        scale(db_gain(RAIN_MATCH_DB), volume_gain(RAIN_LEVEL)),
        true,
        SAMPLE_RATE,
        RAIN_PREEMPHASIS
    );
    static Sample thunder(
        thunder_qoa,
        thunder_qoa_end,
        scale(db_gain(THUNDER_MATCH_DB), volume_gain(THUNDER_LEVEL)),
        false,
        SAMPLE_RATE,
        THUNDER_PREEMPHASIS
    );
    rain.start();
    uint32_t thunder_wait = thunder_gap_frames();

    const int32_t noise_gain = scale(db_gain(NOISE_MATCH_DB), volume_gain(NOISE_LEVEL));
    const int32_t gain = volume_gain(VOLUME_LEVEL);
    uint32_t count = 0;
    uint32_t write = 0;
    bool was_pressed = false;

    // Test modes, one per BOOTSEL press, in a cycle: the full mix, the samples
    // alone (to compare their levels without the noise), then silence.
    enum class Mode { MIX, SAMPLES, OFF };
    Mode mode = Mode::MIX;

    // Mixes one frame into the ring. In OFF mode the frames are silent and the
    // samples stand still.
    auto mix = [&]() {
        if (count % BUTTON_POLL_SAMPLES == 0) {
            bool pressed = bootsel_pressed();
            if (pressed && !was_pressed) {
                mode = mode == Mode::MIX ? Mode::SAMPLES : mode == Mode::SAMPLES ? Mode::OFF : Mode::MIX;
            }
            was_pressed = pressed;
        }
        int32_t out = 0;
        if (mode != Mode::OFF) {
            if (!thunder.active() && thunder_wait-- == 0) thunder.start();
            bool was_active = thunder.active();
            int32_t noise = mode == Mode::MIX ? scale(brown(), noise_gain) : 0;
            int32_t m = noise + rain.next() + thunder.next();
            if (was_active && !thunder.active()) thunder_wait = thunder_gap_frames();
            out = scale(soft_limit(m), gain);
        }
        uint16_t s = (uint16_t)out;
        ring[write++ & (RING_FRAMES - 1)] = ((uint32_t)s << 16) | s;
        ++count;
    };

    // Fill the ring before DMA starts. One frame stays empty: a full ring would
    // look like an empty one.
    for (uint i = 0; i < RING_FRAMES - 1; ++i) mix();

    // TEST ONLY: the loop just feeds the watchdog unconditionally, so it only
    // catches a total hang. It does not check that audio is actually playing.
    // The real firmware must feed it only after verifying the audio path
    // (and any other tasks) are alive.
    watchdog_enable(WATCHDOG_TIMEOUT_MS, true);

    uint ch = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(ch);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));
    channel_config_set_ring(&c, false, RING_FRAMES_LOG2 + 2); // wrap reads, size in bytes
    dma_channel_configure(ch, &c, &pio->txf[sm], ring, dma_encode_endless_transfer_count(), true);

    while (true) {
        while (ring_fill(ch, write) < RING_FRAMES - 1) {
            mix();
            if ((count & WATCHDOG_FEED_MASK) == 0) watchdog_update();
        }
    }
}
