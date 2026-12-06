#pragma once
#include <algorithm>
#include "gain.h"
#include "qoa.h"

// A mono QOA file at the output rate, decoded one QOA frame at a time, one output
// frame per next(). A loop restarts at the first frame: its seam is already
// crossfaded in the file.
class Sample {
public:
    // preemphasis is the coefficient the file was encoded with (make-qoa.sh, 0 is
    // none); playing undoes it, which also lowers the codec noise in the highs.
    Sample(
        const uint8_t* begin,
        const uint8_t* end,
        bool loop,
        uint32_t output_rate,
        float preemphasis
    )
        : data_(begin), size_(end - begin), loop_(loop),
          deemphasis_((int32_t)(preemphasis * GAIN_ONE)) {
        header_size_ = qoa_decode_header(data_, size_, &desc_);
        // A file that is invalid, not mono or not at the output rate stays silent.
        if (header_size_ == 0 || desc_.channels != 1 || desc_.samplerate != output_rate) {
            size_ = 0;
        }
    }

    bool active() const { return active_; }

    void start() {
        pos_ = header_size_;
        len_ = idx_ = 0;
        prev_ = 0;
        active_ = size_ != 0;
    }

    // Next output frame, before any gain.
    int32_t next() {
        if (!active_) return 0;
        // One-pole filter y[n] = x[n] + a * y[n-1], the inverse of the pre-emphasis.
        int32_t y = next_source() + scale(prev_, deemphasis_);
        y = std::clamp<int32_t>(y, INT16_MIN, INT16_MAX);
        prev_ = y;
        return y;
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
    int32_t deemphasis_; // the filter coefficient, on the gain scale (GAIN_ONE is 1)
    qoa_desc desc_;
    uint32_t header_size_ = 0;
    uint32_t pos_ = 0; // file offset of the next frame
    int16_t buf_[QOA_FRAME_LEN];
    uint32_t len_ = 0, idx_ = 0; // decoded frame length, next sample in it
    int32_t prev_ = 0; // the previous output of the filter
    bool active_ = false;
};
