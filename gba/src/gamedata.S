@ The game's data, read in place from the cartridge: the map and its collision hulls, and the
@ resource pack with the sprites and sounds, little-endian. The Makefile names the files.
    .section .rodata
    .align  4
    .global map_blob
map_blob:
    .incbin MAP_BLOB
    .align  4
    .global map_hulls
map_hulls:
    .incbin MAP_HULLS
    .align  4
    .global resource_pack
resource_pack:
    .incbin RESOURCE_PACK
