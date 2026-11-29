// Hardware test: plays quiet brown noise through the Pico-Audio board.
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
static constexpr uint SAMPLE_RATE = 48000;
static constexpr int VOLUME_SHIFT = 2; // higher = quieter

static uint32_t rng_state = 2463534242u;

// Pseudo-random 16-bit number (xorshift32).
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
//     off. It removes everything below about 8 Hz, which is inaudible.
//   - The >> 6 keeps each step small so the sum stays in 16-bit range.
static int16_t brown() {
    static int32_t y = 0;
    y += rand16() >> 6;
    y -= y >> 10;
    if (y > 32767) y = 32767;
    if (y < -32768) y = -32768;
    return (int16_t)y;
}

// Reads the BOOTSEL button (flash chip select pin), from raspberrypi/pico-examples
// picoboard/button. Runs from RAM with interrupts off for about 10 us, which the
// PIO FIFO (8 samples, 166 us) covers.
static bool __no_inline_not_in_flash_func(bootsel_pressed)() {
    uint32_t flags = save_and_disable_interrupts();
    hw_write_masked(
        &ioqspi_hw->io[1].ctrl,
        GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
        IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS
    );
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
    // 2 PIO cycles per BCK edge pair, 32 BCK per frame.
    float clkdiv = (float)clock_get_hz(clk_sys) / (SAMPLE_RATE * 32 * 2);
    i2s_program_init(pio, sm, offset, PIN_DIN, PIN_BCK, clkdiv);

    // TEST ONLY: the loop just feeds the watchdog unconditionally, so it only
    // catches a total hang. It does not check that audio is actually playing.
    // The real firmware must feed it only after verifying the audio path
    // (and any other tasks) are alive.
    watchdog_enable(1000, true);

    uint32_t count = 0;
    bool playing = true;
    bool was_pressed = false;
    while (true) {
        // Poll BOOTSEL every 480 samples (10 ms); a press toggles playback.
        if (count % 480 == 0) {
            bool pressed = bootsel_pressed();
            if (pressed && !was_pressed) playing = !playing;
            was_pressed = pressed;
        }
        uint16_t s = playing ? (uint16_t)(brown() >> VOLUME_SHIFT) : 0;
        pio_sm_put_blocking(pio, sm, ((uint32_t)s << 16) | s);
        if ((++count & 0x3FF) == 0) watchdog_update();
    }
}
