// What hurts and what shoves, as godot/systems/combat.gd is in Godot: the arena's lines, blasts and blows.
#pragma once
#include "arena.h"
#include "loop.h"
#include "mover.h"

namespace ww {

// The line of wizard i's from a toward b, one trace of hop's through the map and the bodies alike: whether it met something,
// where, into b, and whom, or nobody for the map: the other wizard, or a plant of yours. The dead are in nobody's way.
inline bool arena::trace(int i, const int32_t a[3], int32_t b[3], int & whom, int32_t * normal) { // and the way out of it, Q14
	bool body = false;
	const bool planted = i == you && (stalk_.there || thorns_.there); // the bot's body is out of the way as it is, dead
	const bool met = who(1 - i).dead && !planted ? mover::probe_level(seen_by(i), a, b, normal) : mover::probe(seen_by(i), a, b, &body, normal);
	whom = body ? body_at(b, 1 - i) : nobody;
	return met;
}

// The line from w's eye the way it aims, dir, and reach off at most.
inline bool arena::trace_aim(const wizard & w, int32_t reach, int32_t dir[3], int32_t end[3], int & whom) {
	int32_t from[3];
	w.eye(from);
	w.aim(dir);
	for (int i = 0; i < 3; i++)
		end[i] = from[i] + along(dir[i], reach);
	return trace(w.id, from, end, whom);
}

// Whose body a line has just met at at: hop doesn't say, but it stops a line a hair off what it meets. A plant's, or other.
inline int arena::body_at(const int32_t at[3], int other) const {
	const auto in = [&](const plant_root & p, int32_t wide, int32_t tall) {
		const int32_t half = units(wide) / 2 + unit / 8, up = at[1] - p.foot[1];
		return p.there && abs(at[0] - p.foot[0]) <= half && abs(at[2] - p.foot[2]) <= half && up >= -unit / 8 && up <= units(tall) + unit / 8;
	};
	if (in(thorns_, thorns::plants::SIZE, thorns::plants::HEIGHT))
		return the_thorns;
	if (in(stalk_, stalk::rules::TRUNK, stalk_.tall * stalk::rules::SEGMENT)) {
		const int part = (at[1] - stalk_.foot[1]) / units(stalk::rules::SEGMENT);
		return the_stalk + (part < stalk_.tall ? part : stalk_.tall - 1);
	}
	return other;
}

// What a line met, hurt: a wizard, unless they are by's friend; a plant, whosever.
inline void arena::wound(int whom, int32_t damage, wizard & by, harm does) {
	if (whom < wizards)
		hurt(who(whom), damage, by, does);
	else if (whom == the_thorns)
		thorns_.health.hurt(damage);
	else
		stalk_.parts[whom - the_stalk].hurt(damage);
}

// How fast w goes along dir (Q14), thousandths of a metre a second.
inline int32_t arena::so_fast(wizard & w, const int32_t dir[3]) {
	int64_t so = 0;
	for (int k = 0; k < 3; k++)
		so += int64_t(moving(w).velocity[k].raw) * dir[k] >> 14;
	return static_cast<int32_t>(so * 1000 / metre);
}

// Combat.apply_aoe_damage: by's blast at at, or nobody's, the same for all it reaches but spared.
inline void arena::blast(const int32_t at[3], int by, int32_t damage, int32_t radius, harm does, int spared) {
	for (int i = 0; i < wizards; i++) {
		wizard & w = who(i);
		if (i != spared && !w.dead && near(at, w.pos, radius) && open(at, w))
			hurt(w, damage, by == nobody ? w : who(by), does);
	}
	const auto reaches = [&](const int32_t p[3]) { return near(at, p, radius) && mover::clear_line(*walk::world(), at, p); };
	int32_t p[3] = { thorns_.foot[0], thorns_.foot[1] + units(thorns::plants::FROM), thorns_.foot[2] };
	if (thorns_.there && reaches(p))
		wound(the_thorns, damage, player_);
	for (int i = 0; stalk_.there && i < stalk_.tall; i++) {
		memcpy(p, stalk_.foot, sizeof p);
		p[1] += units(stalk::rules::SEGMENT * i + stalk::rules::SEGMENT / 2);
		if (reaches(p))
			wound(the_stalk + i, damage, player_);
	}
}

// Combat.apply_aoe_knockback: w away from at, at speed there and nothing radius off. Up by lift of what it goes away, if there is any, and then
// no faster that way for having been so already. False if it isn't there, or not in the open.
inline bool arena::shove(wizard & w, const int32_t at[3], int32_t speed, int32_t radius, int32_t lift) {
	int32_t dir[3] {};
	const int64_t r = units(radius), d = way_to(at, w.pos, dir);
	if (w.dead || d > r || !open(at, w))
		return false;
	if (d <= metre / 100) // from right in the middle there is no way out but up
		dir[0] = dir[2] = 0, dir[1] = 1 << 14;
	const int32_t give = static_cast<int32_t>(speed * (r - d) / r); // thousandths of a metre a second
	if (lift)
		launch(w, dir, (1 << 14) * lift / 1000, give);
	else
		push(w, dir, give);
	return true;
}

// w pushed along dir (Q14), up by so much more of it: so fast, less what it goes that way already.
inline void arena::launch(wizard & w, const int32_t dir[3], int32_t lift, int32_t speed) {
	int32_t up[3] = { dir[0], dir[1] + lift, dir[2] };
	if (to_unit(up) > 1 << 7)
		push(w, up, speed - so_fast(w, up));
	else // the two all but cancel
		push(w, dir, speed);
}

inline void arena::push(wizard & w, const int32_t dir[3], int32_t speed) {
	const int32_t vel[3] = { along(dir[0], speed), along(dir[1], speed), along(dir[2], speed) };
	push(w, vel);
}

// w, on the way it is going, by speed, if that is faster than from.
inline void arena::kick(wizard & w, int32_t speed, int32_t from) {
	const pmove::player & p = moving(w);
	int32_t dir[3];
	if (way_of(p.velocity[0].raw, p.velocity[1].raw, p.velocity[2].raw, dir) > units(from))
		push(w, dir, speed);
}

// Another's shots within radius of w and in the open, away from it.
template <class Shot, int N> inline void arena::deflect(const wizard & w, Shot (&all)[N], int32_t speed, int32_t radius) {
	const int64_t r = units(radius);
	for (Shot & s : all) {
		if (!s.flying || s.owner == w.id)
			continue;
		int32_t dir[3];
		const int64_t d = way_to(w.pos, s.pos, dir);
		if (d > r || d < metre / 10 || !mover::clear_line(*walk::world(), w.pos, s.pos))
			continue;
		const int32_t give = static_cast<int32_t>(speed * (r - d) / r);
		for (int k = 0; k < 3; k++)
			s.vel[k] += along(dir[k], give);
		if constexpr (requires { s.turned_aside(); })
			s.turned_aside();
	}
}

inline void arena::deflect(const wizard & w, int32_t speed, int32_t radius) {
	deflect(w, balls_, speed, radius);
	deflect(w, darts_, speed, radius);
	deflect(w, hunters_, speed, radius);
	deflect(w, boulders_, speed, radius);
}

inline void arena::push(wizard & w, const int32_t vel[3]) {
	if (w.id == you && !loop::flying())
		walk::push(vel);
	else if (w.id == bot)
		for (int i = 0; i < 3; i++)
			rival_.body.mover.velocity[i] += pmove::F::from_raw(vel[i]);
}

inline void arena::hurt(wizard & w, int32_t damage, wizard & by, harm does) {
	if (w.dead || (by.side == w.side && &by != &w))
		return;
	quiet_ms_ = 0;
	if (w.id == bot)
		fool(false);
	w.ails.fall_ill(w.ails.left_by(static_cast<int>(does))); // StatusSystem.on_damage_dealt
	w.health -= damage;
	if (w.health > 0)
		return;
	w.health = 0;
	w.dead = true;
	w.dead_ms = 0;
	w.ails.clear_all();
	w.trig.clear();
	w.trigger_down = false;
	w.over();
	w.remains = damage <= vitals::rules<stalk>::BURSTS_OVER;
	if (!w.remains)
		show_puff(w.pos, dart::gore);
	w.show(anims::die);
	if (&by != &w)
		by.kills++;
	said_ms_ = respawn_ms;
	if (w.id == you)
		loop::hold_still(true);
	else
		mover::park(rival_.body);
}

} // namespace ww
