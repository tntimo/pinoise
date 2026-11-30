// I2S output: stereo frames go through a ring to the PIO by DMA, with no CPU
// help once started.
#pragma once
#include <stdint.h>
#include "pico/stdlib.h"

// Frames queued for the PIO. 2048 frames (93 ms at 22.05 kHz) cover decoding
// one QOA frame (estimated about 1 ms, unmeasured) and the BOOTSEL read. A power
// of two, for the DMA ring wrap.
static constexpr uint32_t RING_FRAMES_LOG2 = 11;
static constexpr uint32_t RING_FRAMES = 1u << RING_FRAMES_LOG2;

class I2sOut {
public:
    // Sets up the PIO: data on din_pin, bit clock on bck_pin, word clock on
    // bck_pin + 1, at rate frames per second. The PCM5101A has no rate setting:
    // it measures LRCK and BCK, which the PIO clock divider produces (32 BCK per
    // LRCK). The rates it accepts are not checked against the datasheet
    // (SLAS859C). Silent until start().
    I2sOut(
        uint din_pin,
        uint bck_pin,
        uint32_t rate
    );

    // Frames that fit in the ring now. One frame stays empty: a full ring would
    // look like an empty one.
    uint32_t free_frames() const;

    // Queues n frames, n at most free_frames().
    void write(const uint32_t* frames, uint32_t n);

    // Starts playing the queued frames.
    void start();

private:
    alignas(RING_FRAMES * 4) uint32_t ring_[RING_FRAMES];
    uint32_t write_ = 0;
    uint dma_channel_;
};
