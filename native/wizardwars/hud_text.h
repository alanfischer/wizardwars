// What the match says on the screen, as godot/systems/hud.gd does in Godot.
#pragma once
#include "arena.h"
#include "caption.h"
#include "hud.h"
#include "spells.h"

namespace ww {

inline int arena::caption(caption::rows & out, int rows_max) const {
	char num[12];
	int n = 0;
	rows_max = rows_max < caption::max_rows ? rows_max : caption::max_rows;
	if (told_ms_ && rows_max > 1) {
		n = caption::page(told_, rows_max - 1, 0, 1, out);
	} else if (said_ms_ && rows_max > 1) {
		char * p = hud::cat(out[n++], player_.dead ? "YOU DIED  " : "THE BOT DIED  ");
		if (!alone_) {
			p = hud::cat(p, hud::itoa(player_.kills, num)); // below 0, for a fall
			hud::cat(hud::cat(p, " - "), hud::itoa(rival_.kills, num));
		}
	} else if (const bool scored = goals_.flags() || chains_.scores(); (scored || player_.ailing() || player_.hidden() || stalk_.there || thorns_.there) && rows_max > 1) {
		// The score; and what ails you, and whether you carry, so far as there is room.
		char * p = out[n++];
		*p = 0;
		if (scored) {
			p = hud::cat(hud::cat(p, "BLUE "), hud::utoa(static_cast<uint32_t>(goals_.score[blue]), num));
			p = hud::cat(hud::cat(p, "  RED "), hud::utoa(static_cast<uint32_t>(goals_.score[red]), num));
		}
		const auto add = [&](bool so, const char * what) {
			const bool first = p == out[n - 1];
			if (so && p - out[n - 1] + strlen(what) + (first ? 0 : 2) <= caption::cols)
				p = hud::cat(first ? p : hud::cat(p, "  "), what);
		};
		add(player_.hidden(), "HIDDEN");
		add(player_.ailing(ailments::BURNING), "BURNING");
		add(player_.ailing(ailments::FROSTED), "FROZEN");
		add(player_.ailing(ailments::POISON), "POISONED");
		add(goals_.carried_by(you), "CARRYING");
		char plant[16];
		hud::cat(hud::cat(plant, "THORNS "), hud::itoa((thorns_.health.health + 999) / 1000, num));
		add(thorns_.there, plant);
		hud::cat(hud::cat(plant, "STALK "), hud::itoa((stalk_.weakest() + 999) / 1000, num));
		add(stalk_.there, plant);
	}
	char * p = hud::cat(out[n++], "HP ");
	p = hud::cat(p, hud::utoa(static_cast<uint32_t>((player_.health + 999) / 1000), num));
	p = hud::cat(hud::cat(p, "  MANA "), hud::utoa(static_cast<uint32_t>(player_.mana / 1000), num));
	hud::cat(hud::cat(p, "  "), spells::name_of(player_.weapon()));
	return n;
}

} // namespace ww
