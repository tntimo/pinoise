#include "i2s_out.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "i2s.pio.h"

I2sOut::I2sOut(
    uint din_pin,
    uint bck_pin,
    uint32_t rate
) {
    PIO pio = pio0;
    uint sm = 0;
    uint offset = pio_add_program(pio, &i2s_program);
    // 2 PIO cycles per bit, 32 bits per frame (16 per channel, 2 channels).
    float clkdiv = (float)clock_get_hz(clk_sys) / (rate * 32 * 2);
    i2s_program_init(pio, sm, offset, din_pin, bck_pin, clkdiv);

    dma_channel_ = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_channel_);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));
    channel_config_set_ring(&c, false, RING_FRAMES_LOG2 + 2); // wrap reads, size in bytes
    dma_channel_configure(dma_channel_, &c, &pio->txf[sm], ring_, dma_encode_endless_transfer_count(), false);
}

uint32_t I2sOut::free_frames() const {
    uint32_t read = ((uint32_t)dma_channel_hw_addr(dma_channel_)->read_addr - (uint32_t)ring_) / 4;
    uint32_t queued = (write_ - read) & (RING_FRAMES - 1);
    return RING_FRAMES - 1 - queued;
}

void I2sOut::write(const uint32_t* frames, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) ring_[write_++ & (RING_FRAMES - 1)] = frames[i];
}

void I2sOut::start() {
    dma_channel_start(dma_channel_);
}
