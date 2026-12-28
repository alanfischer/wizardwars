// What lite-godot's gba/platform_gba.cpp needs of Wizard Wars: its maps (gba/src/gamedata.S), its frame,
// and the key help.
#pragma once
#include "game.h"

extern "C" const uint8_t wasteland_map[], wasteland_hulls[], chasm_map[], chasm_hulls[]; // little-endian

namespace game_gba {

inline constexpr game::place places[game::num_maps] = {
	{ game::map_names[game::wasteland], { wasteland_map, wasteland_hulls } },
	{ game::map_names[game::chasm], { chasm_map, chasm_hulls } },
};
inline bool start() { return game::init(places, game::num_maps); }
inline bool frame() { return loop::frame(); }

inline const char * const walking_help[] = { "PAD MOVE  SELECT UP DOWN LOOK", "L R STRAFE  A JUMP  B CAST",
	                                         "SELECT LEFT RIGHT SPELL", nullptr };
inline const char * const flying_help[] = { "PAD MOVE  SELECT UP DOWN LOOK", "L R STRAFE  A UP  B DOWN",
	                                        "START WALK  SELECT L R VIEW", nullptr };

} // namespace game_gba
