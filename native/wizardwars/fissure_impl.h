// A fissure, in the arena: what fissure.h says it does.
#pragma once
#include "arena.h"

namespace ww {

// It is at nobody's but its caster's foes, wherever they are within it, walls or none.
inline void rift::go_off(real damage, real radius) {
	flying = false;
	platform::play_voice("fissure_boom");
	wizard & w = world->who(1 - owner);
	if (near(pos, w.pos, radius))
		world->hurt(w, damage, world->who(owner), harm::FIRE);
}

} // namespace ww
