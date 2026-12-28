// A player for the checks: it plays the duel by the keys, from what the duel says, and logs it once
// a second. The same on every machine, tick by tick, so the GBA's log must be the PC's
// (gba/Makefile's check). Integer only.
#pragma once
#include <stdint.h>

#include "game.h"
#include "hud.h"

namespace autopilot {

constexpr uint32_t ticks = 1200; // a minute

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
	char * p = hud::cat(hud::cat(hud::cat(out, "DUEL "), hud::utoa(tick, num)), " YOU ");
	p = hud::cat(line_of(p, a.who(duel::you)), " BOT ");
	p = hud::cat(line_of(p, a.who(duel::bot)), " ");
	const uint64_t h = a.hash();
	for (int k = 60; k >= 0; k -= 4)
		*p++ = "0123456789abcdef"[(h >> k) & 15];
	*p = 0;
}

// The next tick's keys (loop::drive's). First a fireball at its own feet, for the push; then it goes
// for the bot: fireballs from afar, and the staff once near or out of mana.
inline uint32_t keys(uint32_t tick) {
	using namespace platform;
	auto when = [](bool pressed, uint32_t action) { return pressed ? action : 0u; };
	const duel::arena & a = game::arena();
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
