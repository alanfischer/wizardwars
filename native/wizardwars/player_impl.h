// A wizard, in the arena: what player.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline void wizard::hurt(real damage) { world->hurt(*this, damage, *this); }

inline int32_t wizard::price() {
	const int32_t whole = beast.is_bear ? 0 : weapon().is == wizards::THORNPLANT ? world->thorn_price() : spell().mana; // a bear's way back is free
	return id == you ? lasting.price(whole, spell().drain) : whole;
}
inline void wizard::over() {
	lasting.let_go();
	power.clear();
	sung_ms = 0;
	if (id == you)
		world->let_go();
}
// Held too long, it goes off in the hand.
inline void wizard::backfire() {
	trig.charging = false;
	trig.cooldown_ms = spell().cooldown;
	platform::play_voice("spotbolt");
	world->hurt(*this, charge::rules<wizard>::SELF_DAMAGE, *this, harm::LIGHTNING);
}

inline int32_t wizard::pull(bool secondary, real charge) {
	if (secondary)
		return trigger::REFUSED;
	const spells::spell & what = spell(); // it may hold another once it is cast
	rests = what.cooldown;
	if (swing())
		return trigger::FIRED;
	const int32_t costs = price();
	if (mana < costs)
		return trigger::DENIED;
	if (!world->ready(*this))
		return trigger::WARNED;
	spends = costs;
	charged = charge;
	begins = !lasting.paid;
	if (id == you)
		lasting.cast(what.drain);
	take_aim(INT32_MAX);
	world->cast(*this);
	mana -= spends;
	if (!sung_ms && what.sound) {
		platform::play_voice(what.sound);
		sung_ms = what.sung_ms;
	}
	if (!dead && &what == &spell())
		show(anims::cast);
	return trigger::FIRED;
}

// The staff's blow, or a bear's bite, if that is what it holds.
inline bool wizard::swing() {
	using bears = bear::rules<wizard>;
	const bool bites = weapon().is == wizards::BEAR_BITE;
	if (!bites && weapon().is != wizards::STAFF)
		return false;
	const int32_t reach = bites ? bears::BITE_REACH : blows::REACH;
	take_aim(units(reach) + metre / 2);
	const bool met = blow.swing(reach, bites ? bears::BITE_DAMAGE : blows::DAMAGE);
	platform::play_voice(bites ? !met ? "bite_miss" : struck == nobody ? "bite_wall" : "bite_hit" : met ? "staff_hit" : "staff_miss");
	show(anims::staff);
	return true;
}

// A bear, or a wizard again, with the same share of its health.
inline void wizard::change(bool to_bear) {
	const wizards::wizard * const to = to_bear ? &wizards::bear : born;
	health = static_cast<int32_t>(int64_t(health) * to->health / is->health);
	is = to;
	held = -1;
	pick(0);
	if (to_bear)
		platform::play_voice("bearmorph");
}

inline bool wizard::meets(real reach) {
	int32_t dir[3], to[3];
	return world->trace_aim(*this, reach, dir, to, struck);
}

inline void wizard::strike(real damage) {
	if (struck != nobody)
		world->wound(struck, damage, *this);
}

// Its right and its up as it aims, Q14 (GeomUtil.perpendicular_axes).
inline void wizard::across(int32_t right[3], int32_t up[3]) const {
	right[0] = -space::way_z(aim_yaw);
	right[1] = 0;
	right[2] = space::way_x(aim_yaw);
	space::way(aim_yaw, aim_pitch + 256, up);
}

inline bool wizard::take_aim(int32_t range) {
	aim_yaw = yaw8 >> 8;
	aim_pitch = pitch8 >> 8;
	aimed = id != you; // the bot faces whom it casts at
	const wizard & other = world->who(1 - id);
	if (id != you || other.dead)
		return aimed;
	int32_t from[3];
	eye(from);
	const int64_t dx = int64_t(other.pos[0]) - from[0], dy = int64_t(other.pos[1]) - from[1], dz = int64_t(other.pos[2]) - from[2];
	const int32_t flat = static_cast<int32_t>(space::length(dx, dz));
	const auto off = [](int a, int b) { return ((a - b + 512) & 1023) - 512; };
	const auto within = [](int64_t v, int64_t most) { return v <= most && v >= -most; };
	const int to = yaw_of(dx, dz), side = off(to, aim_yaw), up = off(angle_of(flat, dy), 0);
	// Ten degrees to either side, or as wide as they are close by, and five of those it makes up for. Up and down sixty from the
	// way you look, so that a fireball at your own feet still goes there.
	const bool close = within(side, 128) && within(space::mul(flat, space::sin1024(side & 1023)), metre / 2);
	if (flat > range || !(close || within(side, 28)) || !within(up - aim_pitch, 171) || !mover::clear_line(*walk::world(), from, other.pos))
		return false;
	aim_pitch = up;
	if (close || within(side, 14))
		aim_yaw = to;
	return aimed = true;
}

// The lower of the two ways up that get what is thrown at speed to them, tan = (v2 - sqrt(v4 - g (g x2 + 2 y v2))) / g x; or the one
// that gets it furthest. Millimetres and seconds.
inline void wizard::lob(int32_t speed, int32_t gravity) {
	const wizard & other = world->who(1 - id);
	if (!aimed || other.dead)
		return;
	int32_t from[3];
	eye(from);
	from[1] -= 8 * unit;
	int64_t x = space::thousandths(space::length(int64_t(other.pos[0]) - from[0], int64_t(other.pos[2]) - from[2]) - 48 * unit);
	const int64_t y = static_cast<int32_t>((int64_t(other.pos[1]) - from[1]) * 25 >> 16);
	x = x < 100 ? 100 : x > 100000 ? 100000 : x;
	const int64_t v2 = int64_t(speed) * speed, g = gravity;
	const int64_t under = v2 * v2 - g * (g * x * x + 2 * y * v2);
	aim_pitch = under < 0 ? 128 : angle_of(g * x, v2 - space::isqrt(under));
	if (aim_pitch > 512)
		aim_pitch -= 1024;
}

} // namespace ww
