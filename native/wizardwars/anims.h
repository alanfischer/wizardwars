// The animations the sprite sheets can have (native/tools/render_sprites.gd renders them), numbered
// as gba/Makefile's ANIMS lists them for lite-godot's sprites.py. A sheet without one plays its first.
#pragma once
#include <stdint.h>

namespace anims {

enum anim : uint8_t { idle, run, staff, cast, die, count };

} // namespace anims
