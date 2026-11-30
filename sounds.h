// The QOA samples embedded in flash. CMake (add_sound) generates the table, one
// row per sample, from the files and their .info files.
#pragma once
#include <stdint.h>

enum class SoundKind { LOOP, STINGER };

struct SoundFile {
    const char* name; // the file name without the freesound id and author
    const uint8_t* begin;
    const uint8_t* end;
    float preemphasis; // the filter the file was encoded with
    float match_db; // the gain that levels it against the other sources
    SoundKind kind; // from the folder of the file: loops or stingers
};

// SOUND_COUNT rows. The sample rate is SAMPLE_RATE_HZ for all, checked by CMake.
extern const SoundFile SOUNDS[SOUND_COUNT];
