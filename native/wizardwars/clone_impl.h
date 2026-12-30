// A clone, in the arena: what clone.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline bool likeness::on_ground() { return world->moving(world->who(you)).on_ground; }
inline int32_t likeness::speed() {
	const pmove::player & p = world->moving(world->who(you));
	return space::thousandths(space::length(p.velocity[0].raw, p.velocity[2].raw));
}
inline void likeness::turned(real degrees, int32_t out[3]) {
	const pmove::player & p = world->moving(world->who(you));
	const int by = static_cast<int>(degrees / 1000 * 1024 / 360) & 1023;
	const int32_t c = space::cos1024(by), s = space::sin1024(by), x = p.velocity[0].raw, z = p.velocity[2].raw;
	out[0] = space::mul(x, c) + space::mul(z, s);
	out[1] = 0;
	out[2] = space::mul(z, c) - space::mul(x, s);
}
inline void likeness::send(real degrees) {
	there = true;
	mind.age = 0;
	memcpy(pos, world->who(you).pos, sizeof pos);
	memcpy(was, pos, sizeof was);
	turned(degrees, vel);
	yaw = yaw_of(vel[0], vel[2]);
	world->fool(world->luck(0, 1)); // the bot can't tell which of you is you
}
inline void likeness::turn(real degrees) {
	int32_t to[3];
	turned(degrees, to);
	pmove::player & p = world->moving(world->who(you));
	p.velocity[0] = pmove::F::from_raw(to[0]);
	p.velocity[2] = pmove::F::from_raw(to[2]);
}
inline void likeness::drift(real dt) {
	memcpy(was, pos, sizeof was);
	for (int i = 0; i < 3; i++)
		pos[i] += space::part(vel[i], dt, 1000);
}

} // namespace ww
