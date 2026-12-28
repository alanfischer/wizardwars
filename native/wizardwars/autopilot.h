// A player for the checks: it chooses each map from the menu in turn and plays a duel there by the keys,
// from what the duel says, then takes one of the map's pickups and falls where the map kills whoever
// falls, and logs it all once a second. The same on every machine, tick by tick, so the GBA's log must be the PC's
// (gba/Makefile's check). Integer only.
#pragma once
#include <stdint.h>

#include "game.h"
#include "hud.h"

namespace autopilot {

constexpr uint32_t menu_ticks = 20, duel_ticks = 1200; // a duel is a minute
constexpr uint32_t leg = menu_ticks + duel_ticks + 300; // and the pickup and the fall
constexpr uint32_t ticks = leg * game::num_maps;

// What came of the pickup and the fall, for the check on the PC to insist on.
struct tried {
	int tries; // at a pickup
	bool took, dropped, fell;
};
inline tried after_duel[game::num_maps];

// A line of how wizard w does: where (whole map units, from the map's corner so that none is below
// zero), health, mana, what it holds, kills.
inline char * line_of(char * p, const duel::wizard & w) {
	char num[12];
	for (int i = 0; i < 3; i++)
		p = hud::cat(hud::cat(p, hud::utoa(static_cast<uint32_t>((w.pos[i] >> 16) + 8192), num)), " ");
	p = hud::cat(hud::cat(p, "HP "), hud::utoa(static_cast<uint32_t>(w.health / 1000), num));
	p = hud::cat(hud::cat(p, " MANA "), hud::utoa(static_cast<uint32_t>(w.mana / 1000), num));
	p = hud::cat(p, w.held ? " FIREBALL " : " STAFF ");
	return hud::cat(hud::cat(p, "KILLS "), hud::utoa(static_cast<uint32_t>(w.kills), num));
}

// The duel now, into out (200 characters is plenty).
inline void describe(uint32_t tick, char * out) {
	char num[12];
	const duel::arena & a = game::arena();
	char * p = hud::cat(hud::cat(hud::cat(out, "DUEL "), hud::utoa(tick, num)), " ");
	p = hud::cat(p, game::map_names[game::chosen()]);
	if (game::choosing()) {
		hud::cat(p, " MENU");
		return;
	}
	p = hud::cat(p, " YOU ");
	p = hud::cat(line_of(p, a.who(duel::you)), " BOT ");
	p = hud::cat(line_of(p, a.who(duel::bot)), " ");
	const uint64_t h = a.hash();
	for (int k = 60; k >= 0; k -= 4)
		*p++ = "0123456789abcdef"[(h >> k) & 15];
	*p = 0;
}

// After the duel: onto the player's pickups in turn, or beside them, till one is taken (a model may stand
// too near a wall for a player just where it is); then over a trigger_hurt that hurts the player, if the map has one, to
// fall into it.
inline void after(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const duel::wizard & you = a.who(duel::you);
	const goods::all & on = a.on_map();
	if (you.dead) {
		t.fell |= t.dropped;
		return;
	}
	if (!t.took) {
		constexpr int32_t aside = 24 * duel::unit;
		static constexpr int32_t beside[][2] = { { 0, 0 }, { aside, 0 }, { -aside, 0 }, { 0, aside }, { 0, -aside } };
		constexpr int ways = sizeof beside / sizeof beside[0];
		if (t.tries && !on.at((t.tries - 1) / ways).there()) {
			t.took = true;
			return;
		}
		while (t.tries < on.count() * ways && on.at(t.tries / ways).mind.team_no == duel::red)
			t.tries++;
		if (t.tries == on.count() * ways)
			return;
		int32_t eye[3];
		on.at(t.tries / ways).middle(eye);
		eye[0] += beside[t.tries % ways][0];
		eye[2] += beside[t.tries % ways][1];
		t.tries++;
		eye[1] += mover::body_feet + duel::eye_height + duel::unit; // its feet by the middle: a model's is on the floor
		loop::place(eye, 0);
	} else if (!t.dropped) {
		for (int i = 0; i < on.num_hurts(); i++) {
			const goods::hurt & h = on.hurt_at(i);
			if (h.mind.team_no == duel::red)
				continue;
			t.dropped = true;
			const int32_t eye[3] = { h.in.lo[0] / 2 + h.in.hi[0] / 2, h.in.hi[1] + 400 * duel::unit, h.in.lo[2] / 2 + h.in.hi[2] / 2 };
			loop::place(eye, 0);
			return;
		}
	}
}

// The next tick's keys (loop::drive's). In the menu, on to the leg's map, and play. Then first a fireball at its own feet, for the push; then it goes
// for the bot: fireballs from afar, and the staff once near or out of mana.
inline uint32_t keys(uint32_t ticks_so_far) {
	using namespace platform;
	auto when = [](bool pressed, uint32_t action) { return pressed ? action : 0u; };
	const duel::arena & a = game::arena();
	const uint32_t into = ticks_so_far % leg;
	if (game::choosing()) {
		const bool there = game::chosen() == static_cast<int>(ticks_so_far / leg);
		return when(into % 2 && !there, act_turn_right) | when(into % 2 && there && into >= menu_ticks, act_rise);
	}
	if (into == 0)
		return act_menu;
	const uint32_t tick = a.clock() / 50;
	if (tick >= duel_ticks) {
		after(a);
		return 0;
	}
	const duel::wizard & you = a.who(duel::you), & bot = a.who(duel::bot);
	if (you.dead)
		return 0;
	auto want = [&](int held) { return when(you.held != held && tick % 2, act_item_next); };
	if (tick < 60) {
		const bool down = you.pitch8 <= -(190 << 8);
		return want(duel_bot::FIREBALL) | act_look_down | when(down && tick > 30 && tick < 34, act_attack | act_rise);
	}
	const int64_t dx = int64_t(bot.pos[0]) - you.pos[0], dz = int64_t(bot.pos[2]) - you.pos[2];
	const int gap = ((yaw_of(dx, dz) - (you.yaw8 >> 8) + 512) & 1023) - 512;
	uint32_t k = 0;
	if (you.pitch8 < -(12 << 8))
		k |= act_look_up;
	if (gap > 14 || gap < -14)
		k |= gap > 0 ? act_turn_left : act_turn_right;
	const bool aimed = gap <= 40 && gap >= -40;
	if (bot.dead)
		return k;
	int32_t eye[3];
	you.eye(eye);
	if (!mover::clear_line(*walk::world(), eye, bot.pos)) // it waits for the bot to come
		return k | want(duel_bot::STAFF);
	const int32_t far = space::thousandths(space::length(dx, dz));
	if (far > 5000 && you.mana >= duel::wizard::ball_brain::MANA_COST)
		return k | want(duel_bot::FIREBALL) | when(aimed && you.held, act_attack) | when(far > 9000, act_forward);
	return k | want(duel_bot::STAFF) | when(far > 1300, act_forward) | when(aimed && far < 1600 && !you.held, act_attack);
}

} // namespace autopilot
