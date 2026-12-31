// What everything of a match shares, as godot/game_consts.gd is in Godot: who is who, and the numbers of them all.
//
// Lengths are Q16 map units, 40 to the metre; health, mana and the scripts' numbers thousandths.
#pragma once
#include <stdint.h>

#include "living_gen.h"
#include "space.h"
#include "visitor.h"
#include "walk.h"
#include "wizards_gen.h"

namespace ww {

using space::metre;

class arena;
struct wizard;

constexpr int32_t full = 100000; // mana (wizard.gd); health is each class's
using lives = living::rules<arena>; // a wizard's health, and their way back
constexpr uint32_t respawn_ms = lives::RESPAWNS_IN;
constexpr int32_t eye_height = pmove::eye_above_origin << 16; // over the centre of a wizard's box
constexpr int32_t unit = 1 << 16; // a map unit
enum { you = 0, bot = 1, wizards = 2 };
// What else a line can meet (arena::trace): your thornplant, and the segments of your beanstalk from the lowest up.
enum { the_thorns = wizards, the_stalk };
enum team : uint8_t { none = 0, blue = 1, red = 2 }; // GameConsts.Team, the map's team_no

using wizards::harm;

// A script on a body for as long as it takes to ask it something.
template <template <typename> class Rules, typename Body> Rules<Body> on(Body & b) {
	Rules<Body> script;
	script.body = &b;
	return script;
}

} // namespace ww
