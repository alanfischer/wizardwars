// What lite-godot's gba/platform_gba.cpp needs of Wizard Wars: its maps (gba/src/gamedata.S), its frame,
// and the key help.
#pragma once
#include "game.h"

#define MAP(name, title, file) extern "C" const uint8_t name##_map[], name##_hulls[]; // little-endian
#include "maps.h"

namespace game_gba {

inline constexpr game::place places[game::num_maps] = {
#define MAP(name, title, file) { title, { name##_map, name##_hulls } },
#include "maps.h"
};
inline bool start() { return game::init(places, game::num_maps); }
inline bool frame() { return loop::frame(); }

inline const char * const walking_help[] = { "PAD MOVE  SELECT UP DOWN LOOK", "L R STRAFE  A JUMP  B CAST",
	                                         "SELECT LEFT RIGHT SPELL", "SELECT B USE" };
inline const char * const flying_help[] = { "PAD MOVE  SELECT UP DOWN LOOK", "L R STRAFE  A UP  B DOWN",
	                                        "START WALK  SELECT L R VIEW", nullptr };

} // namespace game_gba
