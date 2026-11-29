#pragma once
#include <stdint.h>

// Pseudo-random 16-bit number.
int16_t rand16();

// One sample of brown noise per output frame. Level and spectrum: see noise.cpp.
int16_t brown();
