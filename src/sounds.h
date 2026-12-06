// The QOA samples embedded in flash. CMake (add_sound) generates one constant
// per sample, from the file and its .info file.
#pragma once
#include <stdint.h>

// Every sample has the output rate, SAMPLE_RATE_HZ: CMake checks it.
struct SoundFile {
    const char* name; // the name given to add_sound, the label on the screen
    const uint8_t* begin;
    const uint8_t* end;
    float preemphasis; // coefficient the file was encoded with, 0 is none
    float match_db; // gain in dB, at most 0, that levels it with the other channels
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
