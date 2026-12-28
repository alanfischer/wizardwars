@ The game's data, read in place from the cartridge: the maps and their collision hulls, and the
@ resource pack with the sprites and sounds, little-endian. In the build folder, which the Makefile
@ has the assembler look in.
    .section .rodata
    .macro blob name, file
    .align  4
    .global \name
\name:
    .incbin "\file"
    .endm
#define MAP(name, title, file) blob name##_map, map_##file.bin; blob name##_hulls, hulls_##file.bin
#include "maps.h"
    blob resource_pack, resources.res
