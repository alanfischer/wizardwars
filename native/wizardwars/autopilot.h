// A player for the checks. It chooses one map from the menu (leg: a check of its own for each, so that they can all run at
// once), and there, by the keys and by being put in places:
//   - plays a duel, from what the duel says;
//   - takes one of the map's pickups, and falls where the map kills whoever falls;
//   - presses a button, if the map has one;
//   - rides a lift or a train, and stands in a train's way;
//   - takes the other team's flag, dies with it, waits for it to go home, and brings it home to score; or on a map without
//     flags sets off ww_chasm's chains;
//   - goes back to the menu and begins on the next map, for what one leaves behind to show in the other.
// Or, the last leg, has every wizard in turn cast each of its spells at another, on the first map, chosen from the menu.
// It logs it all once a second. The same on every machine, tick by tick, so the GBA's log must be the PC's (gba/Makefile's
// check). Integer only.
#pragma once
#include <stdint.h>

#include "climbs.h"
#include "game.h"
#include "hud.h"

namespace autopilot {

constexpr uint32_t menu_ticks = 20;
constexpr uint32_t duels[game::num_maps] = { 1200, 1200, 300, 300 }; // a duel is a minute, or on the maps that are for riding, less
constexpr uint32_t after_ticks[game::num_maps] = { 1300, 800, 600, 1000 }; // the pickup and the fall, the chains, and the flags
constexpr uint32_t next_ticks = 100; // on the next map
inline int leg = 0; // the map it is here for, or bouts_leg
constexpr int bouts_leg = game::num_maps, legs = bouts_leg + 1;
constexpr uint32_t bout_ticks = 240, grows_ticks = 260; // with its menu, and how much longer the wizard has whose plant has to grow first
constexpr uint32_t bout_from(int n) { return static_cast<uint32_t>(n) * bout_ticks + (n > wizards::NATURE ? grows_ticks : 0); }
constexpr int home_of(int leg) { return leg == bouts_leg ? 0 : leg; } // the map it is played on
inline uint32_t leg_ticks() { return leg == bouts_leg ? bout_from(wizards::elements) : menu_ticks + duels[leg] + after_ticks[leg]; } // till it leaves that
inline uint32_t ticks() { return leg_ticks() + (leg == bouts_leg ? 0 : menu_ticks + next_ticks); }

// What came of the pickup and the fall, for the check on the PC to insist on.
struct tried {
	int16_t tries; // at a pickup
	bool took, dropped, fell;
	int16_t flag; // how far it has got with the flag: flag_steps
	uint16_t flag_tries;
	int16_t point, under, pit; // at a script's point, under a comet, in the pit: how long
	int16_t starts, kills; // yours as you went into the pit
	bool burnt, sent_back; // the comet got you; the pit's chain put you back at your base, at a point's cost
	uint32_t pressed; // the chains' firings as it pressed a button
	uint32_t chained; // and how many more there have been
	bool button, taken; // the button did something, the point was taken
	int ride, shove; // on a lift or a train, in a train's way: how long
	int32_t from[3]; // where you were then
	int32_t ridden, shoved; // how far it took you, whole map units
	uint32_t walls_gone; // the tick ww_chasm's walls went, 0 not yet
};
enum flag_steps { to_take, to_lose, to_wait, to_take_again, to_score, scored };
inline tried after_duel[game::num_maps];
// What came of the bouts: how often each wizard cast what each slot has, and what harm it did the other.
struct bout {
	uint8_t casts[5];
	int32_t harm;
	uint16_t seen; // what it left the other with, a bit for each status::Status; and what became of itself and its own, some of these
};
enum marks : uint16_t { a_bear = 1 << 4, bit = 1 << 5, ate = 1 << 6, rose = 1 << 7, cracked = 1 << 8, doubled = 1 << 9, climbed = 1 << 10, stung = 1 << 11 };
inline bout bouts[wizards::elements];

// A line of how wizard w does: where (whole map units, from the map's corner so that none is below
// zero), health, mana, what it holds, kills.
inline char * line_of(char * p, const duel::wizard & w) {
	char num[12];
	for (int i = 0; i < 3; i++)
		p = hud::cat(hud::cat(p, hud::utoa(static_cast<uint32_t>((w.pos[i] >> 16) + 8192), num)), " ");
	p = hud::cat(hud::cat(p, "HP "), hud::utoa(static_cast<uint32_t>(w.health / 1000), num));
	p = hud::cat(hud::cat(p, " MANA "), hud::utoa(static_cast<uint32_t>(w.mana / 1000), num));
	p = hud::cat(hud::cat(hud::cat(p, " "), spells::name_of(w.weapon())), " ");
	static constexpr const char * ailments[] = { "", "POISON ", "FIRE ", "FROST " };
	for (int s = status::POISON; s <= status::FROSTED; s++)
		p = hud::cat(p, w.ailing(s) ? ailments[s] : "");
	return hud::cat(hud::cat(p, "KILLS "), hud::itoa(w.kills, num));
}

// The duel now, into out (240 characters is plenty).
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
	hud::hex(a.hash(), p);
}

// You with your feet at feet, just off what is there.
inline void stand_at(const int32_t feet[3]) {
	const int32_t eye[3] = { feet[0], feet[1] + mover::body_feet + duel::eye_height + duel::unit, feet[2] };
	loop::place(eye, 0);
}

// After the duel: onto the player's pickups in turn, or beside them, till one is taken (a model may stand
// too near a wall for a player just where it is); then over a trigger_hurt that hurts the player, if the map has one, to
// fall into it.
inline void after(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const duel::wizard & you = a.who(duel::you);
	const goals::all & on = a.goals();
	auto gives = [&](int i) { return on.at(i).mind.by_touch && on.at(i).mind.team_no != duel::red && (goals::deed::health_of(*on.at(i).is) > 0 || goals::deed::mana_of(*on.at(i).is) > 0); };
	if (you.dead) {
		t.fell |= t.dropped;
		return;
	}
	if (!t.took) {
		constexpr int32_t aside = 24 * duel::unit;
		static constexpr int32_t beside[][2] = { { 0, 0 }, { aside, 0 }, { -aside, 0 }, { 0, aside }, { 0, -aside } };
		constexpr int ways = sizeof beside / sizeof beside[0];
		if (t.tries && !on.at((t.tries - 1) / ways).shown) {
			t.took = true;
			return;
		}
		while (t.tries < on.count() * ways && !gives(t.tries / ways))
			t.tries++;
		if (t.tries == on.count() * ways)
			return;
		int32_t feet[3];
		on.at(t.tries / ways).in.middle(feet); // a model's is on the floor
		feet[0] += beside[t.tries % ways][0];
		feet[2] += beside[t.tries % ways][1];
		t.tries++;
		stand_at(feet);
	} else if (!t.dropped) {
		for (int i = 0; i < a.hurts().count(); i++) {
			const map::brush & b = *a.hurts().at(i).shape();
			if (a.hurts().team_of(i) == duel::red)
				continue;
			t.dropped = true;
			int32_t eye[3];
			middle_of(b.mins, b.maxs, eye);
			eye[1] = (b.maxs[1] + 400) * duel::unit;
			loop::place(eye, 0);
			return;
		}
	}
}

// The flag you can take, and the goal it is wanted at; null if the map has none.
inline const goals::item * your_flag(const goals::all & on) {
	for (int i = 0; i < on.num_items(); i++)
		if (on.item_at(i).mind.by_touch && on.item_at(i).mind.team_no == duel::blue)
			return &on.item_at(i);
	return nullptr;
}
inline const goals::goal * wanted_at(const goals::all & on, const goals::item & flag) {
	for (int i = 0; i < on.count(); i++)
		if (on.at(i).mind.team_no == duel::blue && on.at(i).is->number("items_allowed") == flag.no)
			return &on.at(i);
	return nullptr;
}

// The flag, once the rest is done: each step tried from a little further along till what it is for has happened.
inline void with_flag(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const goals::all & on = a.goals();
	const goals::item * const flag = your_flag(on);
	const goals::goal * const zone = flag ? wanted_at(on, *flag) : nullptr;
	const duel::wizard & you = a.who(duel::you);
	if (!zone || t.flag == scored)
		return;
	const bool have = on.carried_by(duel::you) == flag;
	switch (t.flag) {
	case to_take:
	case to_take_again:
	case to_score:
		if (t.flag == to_score ? on.score[duel::blue] > 0 : have)
			t.flag = t.flag == to_take && game::chosen() != game::wasteland ? to_score : t.flag + 1; // lost and home again on one map will do
		break;
	case to_lose:
		if (flag->mind.lying)
			t.flag++;
		break;
	case to_wait:
		if (!flag->mind.moved && !you.dead)
			t.flag++;
		break;
	}
	if (you.dead || t.flag == to_wait || t.flag == scored || t.flag_tries++ % 10)
		return;
	int32_t feet[3];
	if (t.flag == to_score) {
		zone->in.middle(feet);
		feet[1] = zone->in.lo[1]; // on its floor
	} else if (t.flag == to_lose) { // where the other team's base kills
		for (int i = 0; i < a.hurts().count(); i++)
			if (a.hurts().team_of(i) == duel::blue)
				middle_of(a.hurts().at(i).shape()->mins, a.hurts().at(i).shape()->maxs, feet);
	} else {
		memcpy(feet, flag->pos, sizeof feet);
	}
	const int k = static_cast<int>(t.flag_tries / 10 % 9);
	feet[0] += (k % 3 - 1) * 24 * duel::unit;
	feet[2] += (k / 3 - 1) * 24 * duel::unit;
	stand_at(feet);
}

// You in the first of the map's volumes that sets off target and lets your side in; false if it has none.
inline bool stand_in(const duel::arena & a, const char * target) {
	for (int i = 0; i < a.chains().volumes(); i++) {
		const map::entity & v = a.chains().volume_at(i);
		const int32_t team = v.number("team_no");
		if (strcmp(v.get("target"), target) != 0 || (team && team != a.who(duel::you).side))
			continue;
		int32_t feet[3];
		middle_of(v.shape()->mins, v.shape()->maxs, feet);
		feet[1] = v.shape()->mins[1] * duel::unit;
		stand_at(feet);
		return true;
	}
	return false;
}

// ww_chasm's chains, one after another: at its first point till your team has scored by it, where the other base's
// guard drops a comet on you, till you are dead of it, and in the pit, till you are sent back from there alive.
inline void at_chains(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const duel::wizard & you = a.who(duel::you);
	if (t.taken && !t.burnt && you.dead)
		t.burnt = true;
	if (you.dead)
		return;
	if (!t.taken) {
		t.taken = a.goals().score[duel::blue] > 0;
		if (!t.taken && t.point++ % 20 == 0)
			stand_in(a, "point1code");
	} else if (!t.burnt) {
		if (t.under++ % 60 == 0)
			stand_in(a, "comet");
	} else if (!t.sent_back) {
		if (t.pit == 0) {
			t.starts = a.starts();
			t.kills = you.kills;
		}
		t.sent_back = t.pit && a.starts() > t.starts && you.kills == t.kills - 1 && you.health == you.is->health;
		if (!t.sent_back && t.pit++ % 60 == 0)
			stand_in(a, "fade");
	}
}

// In your team's lift, put back there now and then, till it has had you a_climb up. False once it has.
constexpr int32_t a_climb = 800, a_ride = 200, a_shove = 40;
inline bool in_lift(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const duel::wizard & you = a.who(duel::you);
	if (t.ridden >= a_climb)
		return false;
	if (you.dead) {
		t.ride = 0;
	} else if (t.ride++ % 400 == 0) {
		stand_in(a, "blue_lift");
		loop::player(t.from);
	} else {
		const int32_t up = (you.pos[1] - t.from[1]) >> 16;
		t.ridden = up > t.ridden ? up : t.ridden;
	}
	return true;
}

// On one of the map's trains, each in turn, till one has taken you a_ride; then in the way of one, till it has pushed you
// a_shove. False once they have, or if the map has none.
inline bool on_train(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	const duel::wizard & you = a.who(duel::you);
	const trains::all & on = a.trains();
	if (!on.count() || (t.ridden >= a_ride && t.shoved >= a_shove))
		return false;
	if (you.dead) {
		t.ride = t.shove = 0;
		return true;
	}
	const bool aboard = t.ridden < a_ride;
	int & step = aboard ? t.ride : t.shove; // a hundred for each train
	int32_t & most = aboard ? t.ridden : t.shoved;
	const int which = step / 100 % on.count(), phase = step % 100;
	const bool rolling = on.rolling(which);
	if (phase == 1 && !rolling)
		return true; // it waits for it to go on
	step++;
	if (phase) {
		const int32_t far = static_cast<int32_t>(space::distance(you.pos, t.from, false) >> 16);
		most = phase > 2 && far > most ? far : most;
		return true;
	}
	if (!rolling)
		return true;
	step++;
	const brushes::one & b = on.at(which);
	int32_t eye[3];
	middle_of(b.mins, b.maxs, eye);
	eye[1] = (b.maxs[1] + 66) * duel::unit;
	if (!aboard) { // before it, on the floor, the way it is going
		const int64_t across = space::length(b.step[0], b.step[2]);
		for (int k = 0; across && k < 3; k += 2)
			eye[k] += static_cast<int32_t>(int64_t(b.step[k]) * (60 << 16) / across);
		eye[1] = (b.mins[1] + 70) * duel::unit;
	}
	loop::place(eye, 0);
	loop::player(t.from);
	return true;
}

// The map's first button: you before it, each side of it in turn, and the use key. The chain it sets off fires more.
inline uint32_t at_button(const duel::arena & a) {
	tried & t = after_duel[game::chosen()];
	static int step;
	if (t.button || a.who(duel::you).dead)
		return 0;
	for (int i = 0; i < a.doors().count(); i++) {
		if (!a.doors().usable(i))
			continue;
		const brushes::one & b = a.doors().at(i);
		const int yaw = step / 4 % 4 * 256;
		if (step == 0)
			t.pressed = a.chains().fired();
		if (a.chains().fired() > t.pressed) {
			t.button = true;
			return 0;
		}
		if (step % 4 == 0) {
			int32_t eye[3];
			climbs::in_front(*b.shape, yaw, climbs::deep(*b.shape, yaw) + 30, eye);
			eye[1] = (b.mins[1] + b.maxs[1]) * 32768;
			loop::place(eye, yaw);
		}
		return step++ % 4 == 2 ? uint32_t(platform::act_use) : 0;
	}
	return 0;
}

// One bout after another: you as each wizard, against the next. The menu's keys choose them; then you stand facing them and
// cast one spell and another, and whoever dies is back in a while.
inline uint32_t bout_keys(uint32_t ticks_so_far) {
	using namespace platform;
	const duel::arena & a = game::arena();
	static int n;
	while (n + 1 < wizards::elements && ticks_so_far >= bout_from(n + 1))
		n++;
	const uint32_t into = ticks_so_far - bout_from(n);
	const wizards::element yours = static_cast<wizards::element>(n % wizards::elements), theirs = static_cast<wizards::element>((n + 1) % wizards::elements);
	if (game::choosing()) {
		if (into % 2 == 0)
			return 0;
		return game::yours != yours ? act_back : game::theirs != theirs ? act_strafe_right : act_rise;
	}
	if (into == 0)
		return act_menu;
	const duel::wizard & you = a.who(duel::you), & bot = a.who(duel::bot);
	bout & b = bouts[yours];
	static int32_t mana, health;
	static int8_t held;
	static bool bear, remains;
	static uint32_t clock;
	if (a.clock() > clock) { // the same bout: what the last tick did
		if (you.mana < mana && !bear)
			b.casts[held]++;
		if (bot.health < health) {
			b.harm += health - bot.health;
			b.seen |= bear ? bit : 0;
		}
		b.seen |= (you.beast.is_bear ? a_bear : 0) | (remains && !bot.remains && bot.dead ? ate : 0) | (you.levitates() && walk::body().velocity[1].raw > duel::metre ? rose : 0);
		b.seen |= (a.fissure().flying && a.fissure().mind.phase != fissure::LENGTHENS ? cracked : 0) | (a.clone().there ? doubled : 0) | (a.thornplant().mind.shooting ? stung : 0);
		b.seen |= a.beanstalk().there && walk::on_ladder() && you.pos[1] - mover::body_feet > a.beanstalk().foot[1] + duel::metre ? climbed : 0; // the map has no other ladder where they are
	}
	mana = you.mana, health = bot.health, held = static_cast<int8_t>(you.held), clock = a.clock(), bear = you.beast.is_bear, remains = bot.remains;
	if (you.dead)
		return 0;
	int slot = 0;
	for (int i = 1; i < you.is->slots; i++)
		slot = you.is->carries[i].is == wizards::GRIMFEAST ? i : slot;
	if (bot.dead) { // by its body, for whoever eats those
		if (!slot || !bot.remains)
			return 0;
		if (space::distance(you.pos, bot.pos, false) > duel::metre * 3 / 2) {
			const int turn = static_cast<int>(a.clock() / 50 % 8) * 128; // one side of it and another, for where there is room
			const int32_t by[3] = { bot.pos[0] + space::way_x(turn) * 160, bot.pos[1] + duel::eye_height + duel::unit, bot.pos[2] + space::way_z(turn) * 160 };
			loop::place(by, 0);
			return 0;
		}
		return a.clock() / 50 % 2 ? uint32_t(you.held != slot ? act_item_next : act_attack) : 0u;
	}
	for (int s = status::POISON; s <= status::FROSTED; s++)
		b.seen |= bot.ailing(s) << s;
	// What needs all their mana, or a run, or time: before anything else.
	const uint32_t since = into - menu_ticks;
	for (int i = 1; i < you.is->slots; i++) {
		const wizards::spell is = you.is->carries[i].is;
		const uint32_t gets = is == wizards::FISSURE ? 20 : is == wizards::CLONE ? 30 : is == wizards::BEANSTALK ? 55 : is == wizards::THORNPLANT ? 90 : 0;
		if (since >= gets || (is != wizards::BEANSTALK && b.casts[i]))
			continue;
		if (you.held != i)
			return into % 2 ? uint32_t(act_item_next) : 0u;
		const uint32_t now_and_then = since % 2 ? uint32_t(act_attack) : 0u;
		if (is == wizards::BEANSTALK) // two segments or so, and up them
			return since < 28 ? uint32_t(act_attack) : uint32_t(act_forward | act_look_up);
		if (is == wizards::CLONE)
			return act_forward | (space::length(walk::body().velocity[0].raw, walk::body().velocity[2].raw) > 6 * duel::metre ? now_and_then : 0u);
		return now_and_then;
	}
	if (const duel::thorns & t = a.thornplant(); t.there && !t.mind.growing && !(b.seen & stung)) { // by it, for the bot to come there
		if (into % 20 == 0) {
			const int turn = static_cast<int>(into / 20 % 8) * 128; // a side of it, for where there is room
			const int32_t by[3] = { t.foot[0] + space::way_x(turn) * 320, t.foot[1] + mover::body_feet + duel::eye_height + duel::unit, t.foot[2] + space::way_z(turn) * 320 };
			loop::place(by, 0);
		}
		return 0;
	}
	int32_t eye[3];
	you.eye(eye);
	bool casts = false;
	for (int i = 1; i < you.is->slots; i++)
		casts |= spells::here(you.is->carries[i]);
	casts &= !you.beast.is_bear;
	const int32_t off = slot ? 9 * duel::metre : casts ? 4 * duel::metre : 5 * duel::metre / 4; // who has to kill it first, out of its staff's reach; with a staff alone, or teeth, near enough for it
	const int64_t gap = space::distance(you.pos, bot.pos, false);
	if (gap > off * 7 / 4 || (slot && gap < off / 2) || !mover::clear_line(*walk::world(), eye, bot.pos)) {
		// So far off the bot, facing it, on a side of it where there is room.
		for (int turn = 0; turn < 1024; turn += 128) {
			const int32_t x = -space::way_x(turn), z = -space::way_z(turn);
			const int32_t past[3] = { bot.pos[0] + space::mul(off + duel::metre, x), bot.pos[1], bot.pos[2] + space::mul(off + duel::metre, z) };
			const int32_t at[3] = { bot.pos[0] + space::mul(off, x), bot.pos[1] + duel::eye_height + duel::unit, bot.pos[2] + space::mul(off, z) };
			if (mover::clear_line(*walk::world(), bot.pos, past)) {
				loop::place(at, turn);
				break;
			}
		}
		return 0;
	}
	// Once in four ticks you are turned to it; then it is fired at.
	const uint32_t tick = a.clock() / 50;
	if (slot && (you.held == 0 || you.held == slot)) // neither will do it from here
		return tick % 2 ? uint32_t(act_item_next) : 0u;
	if (tick % 12 == 10)
		return act_item_next;
	if (tick % 4 == 0)
		loop::place(eye, yaw_of(int64_t(bot.pos[0]) - you.pos[0], int64_t(bot.pos[2]) - you.pos[2]));
	return tick % 4 ? uint32_t(act_attack) : 0u;
}

// The next tick's keys (loop::drive's). In the menu, on to the leg's map, and play. Then first a fireball at its own feet, for the push; then it goes
// for the bot: fireballs from afar, and the staff once near or out of mana.
inline uint32_t keys(uint32_t ticks_so_far) {
	using namespace platform;
	if (leg == bouts_leg)
		return bout_keys(ticks_so_far);
	auto when = [](bool pressed, uint32_t action) { return pressed ? action : 0u; };
	const duel::arena & a = game::arena();
	const bool next = ticks_so_far >= leg_ticks();
	const int map = next ? (leg + 1) % game::num_maps : leg;
	const uint32_t into = next ? ticks_so_far - leg_ticks() : ticks_so_far;
	if (game::choosing()) {
		const bool there = game::chosen() == map;
		return when(into % 2 && !there, act_turn_right) | when(into % 2 && there && into >= menu_ticks, act_rise);
	}
	if (into == 0)
		return act_menu;
	const uint32_t tick = a.clock() / 50;
	tried & t = after_duel[game::chosen()];
	for (int i = 0; i < brushes::now.count && !t.walls_gone; i++)
		if (tick > 60 && !strcmp(brushes::now.list[i].is->get("targetname"), "bluewall") && !brushes::now.list[i].shown)
			t.walls_gone = tick;
	if (t.button)
		t.chained = a.chains().fired() - t.pressed;
	const uint32_t duel_ticks = duels[map];
	if (tick >= duel_ticks + 200 && (map == game::two_fort ? in_lift(a) : on_train(a)))
		return 0;
	if (tick >= duel_ticks + 160 && tick < duel_ticks + 200)
		return at_button(a);
	if (!your_flag(a.goals()) && tick >= duel_ticks + 250) {
		at_chains(a);
		return 0;
	}
	if (your_flag(a.goals()) && tick >= duel_ticks + 200) {
		with_flag(a);
		return 0;
	}
	if (tick >= duel_ticks) {
		after(a);
		return 0;
	}
	const duel::wizard & you = a.who(duel::you), & bot = a.who(duel::bot);
	static int starts; // where a map with bases starts you, each time: out into the open, for the bot to be put before you
	if (you.dead)
		return 0;
	if (a.starts() != starts && a.bases())
		loop::place(renderer::get_camera(a.open_mark()).pos, 0);
	starts = a.starts();
	constexpr int staff = 0, fireball = 3; // the Fire Wizard's slots
	auto want = [&](int held) { return when(you.held != held && tick % 2, act_item_next); };
	if (tick < 60) {
		const bool down = you.pitch8 <= -(190 << 8);
		return want(fireball) | act_look_down | when(down && tick > 30 && tick < 34, act_attack | act_rise);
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
		return k | want(staff);
	const int32_t far = space::thousandths(space::length(dx, dz));
	if (far > 5000 && you.mana >= fireball::brain<duel::ball>::MANA_COST)
		return k | want(fireball) | when(aimed && you.held, act_attack) | when(far > 9000, act_forward);
	return k | want(staff) | when(far > 1300, act_forward) | when(aimed && far < 1600 && !you.held, act_attack);
}

} // namespace autopilot
