// The Fire Wizard, for the engine's walk (lite-godot's walk_player.h includes this from whichever game
// it is built with): how fast they go, in pmove's terms. The other classes' speeds are put in its place
// as a match begins (player.h's gait_of).
#pragma once
#include <pmove.h>

// fire_wizard.gd's speed_multiplier, 0.65, of PmoveConfig's 8 m/s, in map units, 40 to the metre. The
// rest are pmove's defaults, which are GoldSrc's and the game's.
inline constexpr pmove::config player_config() {
	pmove::config k;
	k.max_speed = pmove::lit(208);
	k.walk_speed = pmove::lit(104);
	k.ladder_knockoff_speed = pmove::lit(400); // player_movement_context.gd's LADDER_KNOCKOFF_SPEED, 10 m/s
	return k;
}
