// What flies or rolls, in the arena: what projectiles.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline bool ball::fly(real dt) { return advance(dt); }

inline void dart::strike(real damage) {
	if (met != nobody)
		world->wound(met, damage, world->who(owner), does);
}
inline void dart::press() {
	if (met == nobody)
		world->press(pos, world->who(owner));
}
inline void dart::show_hit() {
	burst = true;
	age_ms = 0;
	platform::play_voice(as == spore ? "sporehit" : "bolt_hit");
}

inline bool missile::advance(real dt) {
	int32_t to[3];
	for (int i = 0; i < 3; i++)
		to[i] = pos[i] + space::part(vel[i], dt, 1000);
	int whom;
	const bool stopped = world->trace(owner, pos, to, whom);
	met = static_cast<int8_t>(whom);
	memcpy(pos, met_wizard() ? world->who(met).pos : to, sizeof pos); // Projectile's: at a body's middle
	return stopped;
}

inline void missile::show_burst() {
	burst = true;
	age_ms = 0;
	platform::play_voice("explode");
}

inline void ball::push_out(real speed, real radius) {
	for (int i = 0; i < wizards; i++)
		if (i == owner || world->who(i).side != world->who(owner).side)
			world->shove(world->who(i), pos, speed, radius);
}

// A fireball's or a comet's, so they burn.
inline void missile::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::FIRE); }

// --- A comet's body ---

inline bool meteor::hunted_dead() { return world->who(hunted).dead; }
inline int32_t meteor::distance() { return space::thousandths(space::distance(pos, world->who(hunted).pos, false)); }
inline bool meteor::fly(real dt) {
	const int32_t * to = world->who(hunted).pos;
	int32_t dir[3] {};
	way_to(pos, to, dir);
	for (int i = 0; i < 3; i++) {
		vel[i] = along(dir[i], comet::rules<meteor>::SPEED);
		pos[i] += space::part(vel[i], dt, 1000);
	}
	const int other = 1 - hunted; // in its way
	const bool met = other != owner && !world->who(other).dead && space::distance(pos, world->who(other).pos, false) <= contact_radius;
	if (met)
		memcpy(pos, world->who(other).pos, sizeof pos);
	return met;
}

inline void meteor::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::FIRE, owner); }

// --- A skull's and a bird's body ---

inline void hunter::set_out(seeker::Kind kind) {
	mind.begin(kind);
	nose.body = this;
	nose.sees = mind.sees();
	nose.turns = mind.turns();
	nose.looks_every = mind.looks_every();
}
inline void hunter::turned_aside() { way_of(vel[0], vel[1], vel[2], way); }
inline bool hunter::prey_lives() { return !world->who(prey()).dead; }
inline bool hunter::find(real sees) {
	const wizard & w = world->who(prey());
	return !w.dead && space::distance(pos, w.pos, false) < units(sees) && world->open(pos, w);
}
inline void hunter::turn(real degrees, real dt) {
	int32_t to[3] = { way[0], way[1], way[2] };
	way_to(pos, world->who(prey()).pos, to);
	turn_to(way, to, degrees, dt);
}
inline bool hunter::fly(real dt) {
	const int32_t from[3] = { pos[0], pos[1], pos[2] };
	for (int i = 0; i < 3; i++)
		vel[i] = along(way[i], mind.pace());
	const bool stopped = advance(dt);
	if (const wizard & w = world->who(prey()); met == nobody && !w.dead) { // or close by the way it came
		int64_t on = 0;
		for (int i = 0; i < 3; i++)
			on += (int64_t(w.pos[i]) - from[i]) * way[i] >> 14;
		const int64_t gone = space::distance(from, pos, false);
		on = on < 0 ? 0 : on > gone ? gone : on;
		int32_t nearest[3];
		for (int i = 0; i < 3; i++)
			nearest[i] = from[i] + static_cast<int32_t>(on * way[i] >> 14);
		if (near(nearest, w.pos, seeker::rules<hunter>::GIRTH)) {
			met = static_cast<int8_t>(w.id);
			memcpy(pos, w.pos, sizeof pos);
		}
	}
	return met_wizard() || stopped;
}
inline void hunter::strike(real damage) {
	world->hurt(world->who(met), damage, world->who(owner));
	platform::play_voice("bolt_hit");
}
inline void hunter::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::PHYSICAL); }
inline void hunter::drop(bool) { // what falls of it isn't here, but for the dust
	flying = false;
	world->show_puff(pos, dart::dust);
}
inline void hunter::climb(real degrees, real dt) {
	turn_to(way, straight_up, degrees, dt);
	for (int i = 0; i < 3; i++) {
		vel[i] = along(way[i], mind.pace());
		pos[i] += space::part(vel[i], dt, 1000);
	}
}

// --- A rolling stone's body ---

inline void boulder::roll(real dt) {
	using stones = rolling_stone::rules<boulder>;
	if (!flying)
		return;
	vel[1] -= space::part(units(stones::GRAVITY), dt, 1000);
	for (int bounces = 0; bounces < 3 && dt > 0; bounces++) {
		int32_t to[3], out[3], at[3];
		int most = 0; // the way it goes furthest
		for (int i = 0; i < 3; i++) {
			at[i] = to[i] = pos[i] + space::part(vel[i], dt, 1000);
			if (abs(vel[i]) > abs(vel[most]))
				most = i;
		}
		int whom;
		const bool stopped = world->trace(owner, pos, at, whom, out);
		met = static_cast<int8_t>(whom);
		if (!stopped) {
			memcpy(pos, to, sizeof pos);
			return;
		}
		const int64_t all = int64_t(to[most]) - pos[most];
		dt -= all ? static_cast<int32_t>(dt * (int64_t(at[most]) - pos[most]) / all) : dt;
		for (int i = 0; i < 3; i++)
			pos[i] = at[i] + space::mul(unit, out[i]);
		int64_t into = 0;
		for (int i = 0; i < 3; i++)
			into -= int64_t(vel[i]) * out[i] >> 14;
		if (into <= 0)
			return;
		int32_t flat[3]; // its speed along what it met
		for (int i = 0; i < 3; i++)
			flat[i] = vel[i] + static_cast<int32_t>(into * out[i] >> 14);
		const bool rests = met == nobody && into < metre && out[1] > 11469; // 0.7: on the floor, no more than its weight in it
		const int64_t across = space::length(flat[0], flat[1], flat[2]);
		int64_t lost = across * grip / 1000;
		if (rolls && lost > into * grip / 1000)
			lost = into * grip / 1000;
		if (rests)
			lost = 0;
		const int64_t back = rests ? 0 : into * stones::BOUNCE / 1000;
		for (int i = 0; i < 3; i++)
			vel[i] = (across ? static_cast<int32_t>(flat[i] * (across - lost) / across) : 0) + static_cast<int32_t>(back * out[i] >> 14);
		rolls = true;
		if (!rests)
			mind.knock(space::thousandths(space::length(vel[0], vel[1], vel[2])), met != nobody);
		if (!flying)
			return;
		if (out[1] < 11469 && met == nobody) { // off a wall by its girth
			int32_t clear[3];
			for (int i = 0; i < 3; i++)
				clear[i] = pos[i] + along(out[i], stones::GIRTH);
			world->trace(owner, pos, clear, whom);
			memcpy(pos, clear, sizeof pos);
		}
	}
}
inline void boulder::show_bounce() { platform::play_voice("stone_bounce"); }
// By how fast it is as it leaves whom it hit, as Godot has it by the time it says so.
inline void boulder::smash(real whole, real impact, real full) {
	world->wound(met, static_cast<int32_t>(int64_t(whole) * impact / full), world->who(owner));
}

} // namespace ww
