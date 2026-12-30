// The bot, in the arena: what bot.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline const wizard & rival::foe() const { return static_cast<const arena *>(world)->who(you); }

inline const int32_t * rival::foe_pos() const {
	const likeness & l = static_cast<const arena *>(world)->clone();
	return fooled && l.there ? l.pos : foe().pos;
}

inline bool rival::foe_seen() {
	if (foe().dead)
		return false;
	int32_t from[3];
	eye(from);
	if (!mover::clear_line(body.world, from, foe_pos()))
		return false;
	memcpy(foe_at, foe_pos(), sizeof foe_at);
	return true;
}

// The spell for how far the foe is: the one for the least range that will do, or for the longest; not while the last still rests.
inline void rival::choose() {
	if (casts && trig.cooldown_ms)
		return;
	const int32_t gap = foe_distance();
	casts = 0;
	for (int i = 1; i < is->slots; i++) {
		const int32_t now = is->carries[casts].bot_range, reach = is->carries[i].bot_range;
		if (reach && spells::here(is->carries[i]) && (!casts || (now < gap ? reach > now : reach >= gap && reach < now)))
			casts = i;
	}
}
inline bool rival::can_cast() {
	choose();
	return casts && mana >= spells::of(is->carries[casts]).mana;
}

inline int32_t rival::foe_distance() { return space::thousandths(space::distance(pos, foe_pos(), false)); }

inline void rival::face(real dt) {
	int32_t from[3];
	eye(from);
	const int64_t dx = int64_t(foe_at[0]) - from[0], dy = int64_t(foe_at[1]) - from[1], dz = int64_t(foe_at[2]) - from[2];
	space::turn(yaw8, yaw_of(dx, dz), 8, dt);
	const int up = angle_of(space::length(dx, dz), dy);
	pitch8 = (up > 512 ? up - 1024 : up) << 8;
}

inline bool rival::faced() {
	int gap = (yaw_of(int64_t(foe_at[0]) - pos[0], int64_t(foe_at[2]) - pos[2]) - (yaw8 >> 8)) & 1023;
	if (gap > 512)
		gap = 1024 - gap;
	return gap <= 12; // 4 degrees
}

inline void rival::go(int32_t ahead, int32_t side) {
	step = walk_script::make_command(yaw8 >> 8, static_cast<int>(ahead), static_cast<int>(side), false, true);
}

} // namespace ww
