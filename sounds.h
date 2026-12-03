// The QOA samples embedded in flash. CMake (add_sound) generates one constant
// per sample, from the file and its .info file.
#pragma once
#include <stdint.h>

// The sample rate is SAMPLE_RATE_HZ for all, checked by CMake.
struct SoundFile {
    const char* name; // the file name without the freesound id and author
    const uint8_t* begin;
    const uint8_t* end;
    float preemphasis; // the filter the file was encoded with
    float match_db; // the gain that levels it against the other sources
};

// A sample is a loop or a stinger by its folder under sounds/qoa.
struct LoopFile {
    SoundFile file;
};

struct StingerFile {
    SoundFile file;
};

// Generated: declares the constants, by the names given to add_sound.
#include "sound_names.h"
