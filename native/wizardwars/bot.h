// The bot, as src/bot/ is in Godot, but a simpler one (src/shared/duel_bot.gd). What it does is in bot_impl.h.
#pragma once
#include <stdint.h>

#include "duel_bot_gen.h"
#include "mover.h"
#include "player.h"

namespace ww {

// The bot: a wizard with a mind, walking by pmove as the player does.
struct rival : wizard {
	mover::body body;
	duel_bot::rules<rival> mind;
	pmove::command step {};
	pmove::config gait = player_config();
	int32_t foe_at[3] {}; // where it last saw them
	int casts = 0; // the spell it fights with now; 0: its class has none
	space::dice luck;

	const wizard & foe() const;
	bool fooled = false; // it goes for your likeness, for as long as there is one, or till you hurt it
	const int32_t * foe_pos() const;
	bool foe_seen();
	bool foe_hidden() { return foe().hidden(); }
	real foe_distance();
	void choose();
	bool can_cast();
	bool bursts() { return spells::of(is->carries[casts]).bursts; }
	real spell_range() { return is->carries[casts].bot_range; }
	void face(real dt);
	bool faced();
	void go(int32_t ahead, int32_t side);
	void hold(int32_t weapon, bool down) {
		pick(weapon == duel_bot::SPELL ? casts : 0);
		trigger_down = down;
	}
	int32_t roll(int32_t n) { return luck.roll(0, n - 1); }
};

} // namespace ww
