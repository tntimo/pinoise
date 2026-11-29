#pragma once
#include "gain.h"
#include "qoa.h"

// A mono QOA file played at twice its own rate, decoded one frame at a time.
// Linear interpolation doubles the rate. A loop restarts at the first frame:
// the file has its seam crossfaded already.
class Sample {
public:
    // gain levels the sample against the other sources (see pinoise.cpp).
    Sample(
        const uint8_t* begin,
        const uint8_t* end,
        int32_t gain,
        bool loop,
        uint32_t output_rate
    )
        : data_(begin), size_(end - begin), loop_(loop), gain_(gain) {
        header_size_ = qoa_decode_header(data_, size_, &desc_);
        // Not valid, not mono or not half the output rate: stays silent.
        if (header_size_ == 0 || desc_.channels != 1 || desc_.samplerate * 2 != output_rate) {
            size_ = 0;
        }
    }

    bool active() const { return active_; }

    void start() {
        pos_ = header_size_;
        len_ = idx_ = 0;
        prev_ = cur_ = 0;
        half_ = false;
        active_ = size_ != 0;
    }

    // Next output frame, already scaled to the matched level.
    int32_t next() {
        if (!active_) return 0;
        if (half_) {
            half_ = false;
            return scale(cur_, gain_);
        }
        prev_ = cur_;
        cur_ = next_source();
        half_ = true;
        return scale((prev_ + cur_) / 2, gain_);
    }

private:
    int16_t next_source() {
        if (idx_ == len_) {
            if (pos_ >= size_) {
                if (!loop_) {
                    active_ = false;
                    return 0;
                }
                pos_ = header_size_;
            }
            unsigned int len;
            unsigned int used = qoa_decode_frame(data_ + pos_, size_ - pos_, &desc_, buf_, &len);
            len_ = len;
            if (used == 0) {
                active_ = false;
                return 0;
            }
            pos_ += used;
            idx_ = 0;
        }
        return buf_[idx_++];
    }

    const uint8_t* data_;
    uint32_t size_;
    bool loop_;
    int32_t gain_;
    qoa_desc desc_;
    uint32_t header_size_ = 0;
    uint32_t pos_ = 0; // file offset of the next frame
    int16_t buf_[QOA_FRAME_LEN];
    uint32_t len_ = 0, idx_ = 0; // decoded frame length, next sample in it
    int16_t prev_ = 0, cur_ = 0;
    bool half_ = false; // next output is cur_, not the midpoint
    bool active_ = false;
};
