// The aeromancer's clone. What it does is in clone_impl.h.
#pragma once
#include <stdint.h>

#include "clone_gen.h"
#include "clone_spell_gen.h"
#include "game_consts.h"

namespace ww {

// The likeness of an aeromancer that runs on as they turn aside: yours, as the bots don't cast it. It casts the spell too.
struct likeness {
	using real = int32_t;
	arena * world = nullptr;
	bool there = false;
	int32_t pos[3] {}, was[3] {}, vel[3] {};
	int yaw = 0;
	clone::rules<likeness> mind;
	clone_spell::rules<likeness> spell;

	bool on_ground();
	real speed();
	void send(real degrees);
	void turn(real degrees);
	void drift(real dt);
	void gone() { there = false; }

private:
	void turned(real degrees, int32_t out[3]); // your way, level, turned to the left
};

using likeness_rules = clone::rules<likeness>;

} // namespace ww
