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
    blob wasteland_map, map_ww_wstland4.bin
    blob wasteland_hulls, hulls_ww_wstland4.bin
    blob chasm_map, map_ww_chasm.bin
    blob chasm_hulls, hulls_ww_chasm.bin
    blob resource_pack, resources.res
