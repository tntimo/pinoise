#include "sounds.h"

#define EMBED(name, path)                                                     \
    asm(".section .rodata\n.balign 4\n.global " #name "\n" #name ":\n"        \
        ".incbin \"" path "\"\n.global " #name "_end\n" #name "_end:\n"       \
        ".balign 4\n.text\n")
EMBED(rain_qoa, RAIN_QOA);
EMBED(thunder_qoa, THUNDER_QOA);
