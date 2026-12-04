#include "bootsel.h"
#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"

// Reads the BOOTSEL button (flash chip select pin), from raspberrypi/pico-examples
// picoboard/button. Runs from RAM with interrupts off. The wait loop is the
// example's value; estimated at 20-40 us (150 MHz, unmeasured), well under the
// time the DMA ring holds (see QUEUE_FRAMES in pinoise.cpp).
bool __no_inline_not_in_flash_func(bootsel_pressed)() {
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
