// Writes SECONDS seconds of the firmware's brown noise (noise.cpp) as raw 16-bit
// mono PCM to stdout, so make-qoa.sh can measure it like the samples.
// Usage: noise-pcm RATE SECONDS
#include <cstdio>
#include <cstdlib>
#include "../../src/noise.h"

int main(int argc, char** argv) {
    if (argc != 3) return 1;
    long frames = atol(argv[1]) * atol(argv[2]);
    for (long i = 0; i < frames; ++i) {
        int16_t s = brown();
        fwrite(&s, sizeof s, 1, stdout);
    }
    return 0;
}
