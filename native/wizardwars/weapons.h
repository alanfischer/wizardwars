// What casting each spell does, as godot/weapons/ is in Godot, but for the beams (beam_system.h).
#pragma once
#include "arena.h"
#include "burst_gen.h"
#include "comet_spell_gen.h"
#include "force_blast_gen.h"
#include "grimfeast_gen.h"
#include "mover.h"
#include "pellets_gen.h"
#include "platform.h"
#include "sacrifice_gen.h"

namespace ww {

// Whether what w holds can be cast now (Weapon.can_fire). If not it has said so.
inline bool arena::ready(const wizard & w) {
	switch (w.weapon().is) {
	case wizards::CLONE:
		return double_of_you_.spell.ready();
	case wizards::BEANSTALK:
		return stalk_.hands.ready();
	case wizards::THORNPLANT:
		return thorns_.hands.ready();
	default:
		return true;
	}
}

// A spore of a thornplant's.
inline void arena::spit(const int32_t from[3], const int32_t dir[3]) {
	dart & d = shots::free_of(darts_);
	d.world = this;
	d.owner = you;
	d.mind.body = &d;
	d.mind.kind = bolt::SPORE;
	d.as = dart::spore;
	d.does = harm::DEATH;
	for (int i = 0; i < 3; i++) {
		d.was[i] = d.pos[i] = from[i] + along(dir[i], 900); // clear of the plant
		d.vel[i] = along(dir[i], d.mind.pace());
	}
}

// w casts what it holds, which it has the mana for.
inline void arena::cast(wizard & w) {
	using bolts = bolt::rules<dart>;
	int32_t from[3], dir[3], right[3], up[3];
	const auto muzzle = [&](int32_t below = 0) { // Combat.get_spawn_pos
		w.eye(from);
		w.aim(dir);
		from[1] -= 8 * unit + below;
		for (int i = 0; i < 3; i++)
			from[i] += space::mul(48 * unit, dir[i]);
	};
	muzzle();
	w.across(right, up);
	if (w.id == bot)
		quiet_ms_ = 0;
	const auto aside = [&](int32_t to_right, int32_t to_up) { // thousandths of a metre
		for (int i = 0; i < 3; i++)
			from[i] += along(right[i], to_right) + along(up[i], to_up);
	};
	switch (w.weapon().is) {
	case wizards::FIREBALL:
		loose(shots::free_of(balls_), w, from, dir, fireball::rules<ball>::SPEED);
		break;
	case wizards::MISSILE:
	case wizards::DOUBLE_MISSILE:
		aside(w.right_hand ? bolts::SIDE : -bolts::SIDE, 0);
		w.right_hand = !w.right_hand && w.weapon().is == wizards::DOUBLE_MISSILE;
		throw_dart(w, bolt::MAGIC, w.weapon().missile == harm::DEATH ? dart::poison : dart::plain, w.weapon().missile, from, dir);
		break;
	case wizards::MIND_MISSILE:
		aside(-bolts::SIDE, 0);
		throw_dart(w, bolt::MIND, dart::violet, harm::PHYSICAL, from, dir);
		break;
	case wizards::ICE_POKE: {
		const int32_t middle[3] = { from[0], from[1], from[2] };
		for (int k = 0; k < bolt::SHARDS; k++) {
			const int turn = k * 1024 / bolt::SHARDS;
			memcpy(from, middle, sizeof from);
			aside(space::mul(bolts::SHARD_RING, space::cos1024(turn)), space::mul(bolts::SHARD_RING, space::sin1024(turn)));
			throw_dart(w, bolt::SHARD, dart::ice, harm::ICE, from, dir);
		}
		break;
	}
	case wizards::THORNBLAST:
		pellets_of(w, pellets::THORNS, dir, right, up);
		break;
	case wizards::PEBBLEBLAST:
		pellets_of(w, pellets::PEBBLES, dir, right, up);
		break;
	case wizards::FREEZE_RAY:
		pulse(w, ray::FREEZE, harm::ICE);
		break;
	case wizards::LIFE_RAY:
		pulse(w, ray::LIFE, harm::PHYSICAL);
		break;
	case wizards::DEATH_RAY:
		pulse(w, ray::DEATH, harm::DEATH);
		break;
	case wizards::LIGHTNINGBOLT:
		zap(w);
		break;
	case wizards::FLAMELICK:
		burst_of(w, burst::FLAME, harm::FIRE);
		break;
	case wizards::UPDRAFT:
		burst_of(w, burst::UPDRAFT, harm::PHYSICAL);
		break;
	case wizards::FORCE_BLAST:
		force_of(w);
		break;
	case wizards::COMET:
		call_comet(w);
		break;
	case wizards::SKULL:
	case wizards::BIRD: {
		hunter & h = shots::free_of(hunters_);
		loose(h, w, from, dir, 0);
		memcpy(h.way, dir, sizeof h.way);
		h.set_out(w.weapon().is == wizards::SKULL ? seeker::SKULL : seeker::BIRD);
		break;
	}
	case wizards::ROLLING_STONE: {
		using stones = rolling_stone::rules<boulder>;
		w.lob(stones::SPEED, stones::GRAVITY);
		muzzle(units(stones::GIRTH));
		loose(shots::free_of(boulders_), w, from, dir, stones::SPEED);
		break;
	}
	case wizards::LEVITATE:
		if (!w.lasting.paid) // it begins
			push(w, straight_up, casting::rules<wizard>::LEVITATE_LIFT);
		break;
	case wizards::SACRIFICE:
		sacrifice(w);
		break;
	case wizards::GRIMFEAST:
		grimfeast(w);
		break;
	case wizards::BEAR_SPELL:
		w.beast.turn();
		break;
	case wizards::FISSURE: {
		rift & r = shots::free_of(rifts_);
		r.world = this;
		r.owner = static_cast<int8_t>(w.id);
		r.mind.body = &r;
		memcpy(r.way, dir, sizeof r.way);
		for (int i = 0; i < 3; i++)
			r.was[i] = r.pos[i] = w.pos[i] + along(dir[i], rift_rules::BEFORE);
		w.rooted_ms = rift_rules::STOPS_FOR;
		break;
	}
	case wizards::SPOTBOLT: {
		using charges = charge::rules<wizard>;
		const int met = aim_beam(w, charges::RANGE);
		w.ray.of = wizards::SPOTBOLT;
		w.ray.left_ms = beam::strike_for;
		if (met != nobody)
			wound(met, w.power.harm_of(w.charged), w, harm::LIGHTNING);
		for (int i = 0; i < 3; i++)
			w.ray.end[i] -= along(dir[i], 800); // it shows this side of what it struck, crooked as it is
		platform::play_voice("thunder");
		break;
	}
	case wizards::CLONE:
		double_of_you_.spell.cast(false);
		break;
	case wizards::BEANSTALK:
		stalk_.hands.cast();
		break;
	case wizards::THORNPLANT:
		w.spends = thorns_.hands.cast();
		break;
	default: // not here (spells.h), so not held
		break;
	}
}

// A shotgun spell of w's, who aims along dir.
inline void arena::pellets_of(wizard & w, pellets::Kind kind, const int32_t dir[3], const int32_t right[3], const int32_t up[3]) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by;
		dart::look as;
		const int32_t *dir, *right, *up;
		int32_t from[3], hand[3]; // the eye, and where the light of them is from
		int32_t hole[3]; // where the last met something, just off it
		bool holed;
		real stray(real most) { return world.luck(-most, most); }
		bool pellet(real to_right, real to_up, real reach, real damage) {
			int32_t way[3], to[3];
			for (int i = 0; i < 3; i++) {
				way[i] = dir[i] + (right[i] * to_right + up[i] * to_up) / 1000;
				to[i] = from[i] + along(way[i], reach);
			}
			int on;
			holed = world.trace(by.id, from, to, on);
			if (!holed)
				return false;
			world.show_shot(hand, to, as);
			if (on != nobody)
				world.wound(on, damage, by);
			for (int i = 0; i < 3; i++)
				hole[i] = to[i] - along(way[i], 50);
			return on != nobody;
		}
		void splash(real radius, real damage) {
			wizard & other = world.who(1 - by.id);
			if (holed && !other.dead && near(hole, other.pos, radius) && world.open(hole, other))
				world.hurt(other, damage, by);
		}
	};
	body gun { *this, w, kind == pellets::THORNS ? dart::thorn : dart::pebble, dir, right, up, {}, {}, {}, false };
	w.eye(gun.from);
	for (int i = 0; i < 3; i++)
		gun.hand[i] = gun.from[i] + along(dir[i], 1000) - along(right[i], 300);
	gun.hand[1] -= metre * 3 / 10;
	on<pellets::rules>(gun).cast(kind);
}

// A comet of by's, or nobody's, on wizard on.
inline void arena::drop_comet(int on, int by) {
	meteor & m = shots::free_of(comets_);
	m.world = this;
	m.owner = static_cast<int8_t>(by);
	m.hunted = on;
	m.mind.body = &m;
	memcpy(m.pos, who(on).pos, sizeof m.pos);
	m.pos[1] += units(comet::rules<meteor>::SKY);
	memcpy(m.was, m.pos, sizeof m.was);
}

// A shot of w's, on its way from from along dir at speed.
template <class Shot> inline Shot & arena::loose(Shot & s, const wizard & w, const int32_t from[3], const int32_t dir[3], int32_t speed) {
	s.world = this;
	s.owner = static_cast<int8_t>(w.id);
	s.mind.body = &s;
	// From the eye to there first, or it would begin beyond whoever, or whatever wall, is nearer: it stops just short of them.
	int32_t eye[3];
	int whom;
	w.eye(eye);
	memcpy(s.pos, from, sizeof s.pos);
	trace(w.id, eye, s.pos, whom);
	memcpy(s.was, s.pos, sizeof s.was);
	for (int i = 0; i < 3; i++)
		s.vel[i] = along(dir[i], speed);
	return s;
}

inline void arena::throw_dart(const wizard & w, bolt::Kind kind, dart::look as, harm does, const int32_t from[3], const int32_t dir[3]) {
	dart & d = shots::free_of(darts_);
	d.mind.kind = kind;
	d.as = as;
	d.does = does;
	loose(d, w, from, dir, d.mind.pace());
}

// A burst of w's, where it aims.
inline void arena::burst_of(wizard & w, burst::Kind kind, harm does) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by;
		harm does;
		int32_t at[3];
		void land(real reach) {
			int32_t dir[3];
			int met;
			world.trace_aim(by, reach, dir, at, met);
			for (int i = 0; i < 3; i++)
				at[i] -= along(dir[i], 100); // off what it met
			const bool fire = does == harm::FIRE;
			world.show_puff(at, fire ? dart::flame : dart::gust);
			platform::play_voice(fire ? "flamelick_hit" : "updraft_hit");
		}
		void hurt_near(real damage, real radius) { world.blast(at, by.id, damage, radius, does); }
		void lift(real speed, real up, real radius) {
			for (int i = 0; i < wizards; i++)
				world.shove(world.who(i), at, speed, radius, up);
		}
	};
	body where { *this, w, does, {} };
	on<burst::rules>(where).cast(kind);
}

// A force blast of w's, round it.
inline void arena::force_of(wizard & w) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by;
		void kick(real speed, real from) { world.kick(by, speed, from); }
		void blow(real speed, real radius, real damage) {
			world.deflect(by, speed, radius);
			wizard & other = world.who(1 - by.id);
			if (!world.shove(other, by.pos, speed, radius))
				return;
			world.show_puff(other.pos, dart::gust);
			world.hurt(other, damage, by);
		}
	};
	body where { *this, w };
	on<force_blast::rules>(where).cast();
}

// The archmage's comet: on whom w aims at, if there is anyone.
inline void arena::call_comet(const wizard & w) {
	struct body {
		using real = int32_t;
		const wizard & by, & on;
		int32_t from[3], dir[3];
		int32_t foes() const { return on.dead ? 0 : 1; }
		real how_far(int32_t) const { return space::thousandths(space::distance(from, on.pos, false)); }
		real facing(int32_t) const { return cosine(from, dir, on.pos); }
		bool in_sight(int32_t) const { return mover::clear_line(*walk::world(), from, on.pos); }
	};
	body sky { w, who(1 - w.id), {}, {} };
	w.eye(sky.from);
	w.aim(sky.dir);
	const bool found = on<comet_spell::rules>(sky).pick() >= 0;
	if (found)
		drop_comet(sky.on.id, w.id);
	platform::play_voice(found ? "comet_cast" : "comet_miss");
}

inline void arena::sacrifice(wizard & w) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by, & other;
		void show_ring() { world.show_puff(by.pos, dart::halo); }
		int32_t foes_near(real radius) { return !other.dead && near(by.pos, other.pos, radius); }
		void bless(int32_t, real health) { other.heal(health, true); }
		void blind(int32_t) {} // the bot has no screen to go white
		real life_of(int32_t) { return other.health; }
		void wound(int32_t, real damage) { world.hurt(other, damage, by); }
		void perish() { world.hurt(by, by.health, by); }
	};
	body where { *this, w, who(1 - w.id) };
	on<::sacrifice::rules>(where).cast();
}

inline void arena::grimfeast(wizard & w) {
	struct body {
		using real = int32_t;
		wizard & by, & other;
		bool eat(real radius) {
			const bool there = other.dead && other.remains && near(by.pos, other.pos, radius);
			platform::play_voice(there ? "grimfeast" : "comet_miss");
			other.remains = other.remains && !there;
			return there;
		}
		void feast() { by.heal(by.is->health, true); }
	};
	body where { w, who(1 - w.id) };
	on<::grimfeast::rules>(where).cast();
}

} // namespace ww
