// What is planted, as src/shared/planter.gd has it. What it does is in planter_impl.h.
#pragma once
#include <stdint.h>

#include "brushes.h"
#include "game_consts.h"
#include "geom_util.h"
#include "lite_world.h"
#include "platform.h"
#include "walk.h"

namespace ww {

// What the two plants have in common, yours both, as the bots plant none: where one stands, and what of planting it is the same
// (planter.gd).
struct plant_root {
	using real = int32_t;
	arena * world = nullptr;
	bool there = false;
	int32_t foot[3] {};

	real now() const;
	bool stands() const { return there; }
	void warn() { platform::play_voice("talk"); }

protected:
	bool root(); // before you, if there is ground
	bool ride(); // on with what it stands on: whether that has moved
	void end(const char * said); // and tells you, if it wasn't your doing

private:
	const brushes::one * on = nullptr; // the map's brush it stands on, and where that was
	int32_t on_at[3] {};
};
using solid = walk_player::sim_t::solid_ptr;

// A box of hop's, out of the way till it is wanted: so wide and so tall, thousandths of a metre. Then with its foot at foot.
inline solid box_of(walk_player::sim_t & sim, int32_t wide, int32_t tall) {
	using F = walk_player::F;
	const F half = F::from_raw(wide * 8192 / 250), up = F::from_raw(tall * 8192 / 250);
	return sim.add_body(hop::rounded_box<F>::box({ half, up, half }), { F {}, F::from_int(-700), F {} }, F {}, hop::body_static);
}
inline void put_box(const solid & b, const int32_t * foot, int32_t tall) {
	using F = walk_player::F;
	if (!b) // the simulator had no room for it
		return;
	if (!foot) {
		b.set_position({ F {}, F::from_int(-700), F {} });
		return;
	}
	const F at[3] = { F::from_raw(foot[0]), F::from_raw(foot[1] + units(tall) / 2), F::from_raw(foot[2]) };
	b.set_position(lite_world::to_metres(at));
}

} // namespace ww
