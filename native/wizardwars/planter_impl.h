// What is planted, in the arena: what planter.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline int32_t plant_root::now() const { return static_cast<int32_t>(world->clock()); }

inline bool plant_root::root() {
	using rules = stalk::rules; // either's
	const wizard & by = world->who(you);
	const int yaw = by.yaw8 >> 8;
	int32_t top[3] = { by.pos[0] + along(space::way_x(yaw), rules::BEFORE), by.pos[1] - mover::body_feet + units(rules::GROUND), by.pos[2] + along(space::way_z(yaw), rules::BEFORE) };
	int32_t at[3] = { top[0], top[1] - 2 * units(rules::GROUND), top[2] };
	if (!mover::probe_level(*walk::world(), top, at))
		return false;
	memcpy(foot, at, sizeof foot);
	there = true;
	on = nullptr;
	for (int i = 0; i < brushes::now.count; i++) {
		const brushes::one & b = brushes::now.list[i];
		const int x = at[0] >> 16, y = at[1] >> 16, z = at[2] >> 16;
		if (b.solid && x >= b.mins[0] && x <= b.maxs[0] && z >= b.mins[2] && z <= b.maxs[2] && y >= b.mins[1] && y <= b.maxs[1] + 1) {
			on = &b;
			memcpy(on_at, b.at, sizeof on_at);
		}
	}
	return true;
}
inline bool plant_root::ride() {
	if (!there || !on || !memcmp(on_at, on->at, sizeof on_at))
		return false;
	for (int i = 0; i < 3; i++)
		foot[i] += on->at[i] - on_at[i];
	memcpy(on_at, on->at, sizeof on_at);
	return true;
}
inline void plant_root::end(const char * said) {
	there = false;
	const int32_t at[3] = { foot[0], foot[1] + metre / 2, foot[2] };
	world->show_puff(at, dart::dust);
	if (said)
		world->tell(said);
}

} // namespace ww
