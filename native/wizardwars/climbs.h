// The checks' climbs: up each of the map's ladders from in front of each side of it, looking level and
// walking into it. A line each, the same on every machine (gba/Makefile's check).
#pragma once
#include <stdint.h>

#include "hud.h"
#include "map.h"
#include "space.h"
#include "walk.h"

namespace climbs {

struct result {
	bool fits = false, caught = false; // there is room to stand there; the ladder was taken hold of
	int32_t risen = 0; // whole map units, from the ladder's foot
	uint64_t hash = 0xcbf29ce484222325ull;
};

// yaw: an eighth of a turn or more of them, the way the player looks, into the ladder. From a unit or
// two clear of it: a panel is thin, and may stand across a corner.
inline result up(const map::brush & e, int yaw) {
	const int32_t clear = yaw % 256 ? 30 : 24 + ((yaw & 256 ? e.maxs[0] - e.mins[0] : e.maxs[2] - e.mins[2]) / 2);
	const int32_t eye[3] = { (e.mins[0] + e.maxs[0]) * 32768 - space::mul(clear << 16, space::way_x(yaw)), (e.mins[1] + 65) * 65536,
		                     (e.mins[2] + e.maxs[2]) * 32768 - space::mul(clear << 16, space::way_z(yaw)) };
	result r;
	r.fits = walk::place_eye(eye);
	if (!r.fits)
		return r;
	const int ticks = (e.maxs[1] - e.mins[1]) / 10 + 40; // 10 units a tick, and some to get there and off
	for (int t = 0; t < ticks; t++) {
		walk::tick(yaw, 0, 1, 0, false, false);
		int32_t at[3];
		walk::origin(at);
		r.caught |= walk::on_ladder();
		const int32_t risen = (at[1] >> 16) - pmove::feet_below_origin - e.mins[1];
		r.risen = risen > r.risen ? risen : r.risen;
		for (int32_t v : at)
			hulls::mix(r.hash, v);
	}
	return r;
}

// The map's ladders in turn, a line of each side with room to stand, to say.
template <class Say> void all(const uint8_t * map, Say say) {
	int n, ladder = 0;
	const map::entity * e = map::entities(map, n);
	for (int i = 0; i < n; i++) {
		if (!e[i].shape() || !e[i].is("func_ladder"))
			continue;
		ladder++;
		const map::brush & shape = *e[i].shape();
		for (int yaw = 0; yaw < 1024; yaw += 128) {
			const result r = up(shape, yaw);
			if (!r.fits)
				continue;
			char line[120], num[12];
			char * p = hud::cat(hud::cat(line, "CLIMB "), hud::utoa(static_cast<uint32_t>(ladder), num));
			p = hud::cat(hud::cat(p, " YAW "), hud::utoa(static_cast<uint32_t>(yaw), num));
			p = hud::cat(hud::cat(p, r.caught ? " UP " : " MISSED "), hud::utoa(static_cast<uint32_t>(r.risen), num));
			p = hud::cat(hud::cat(p, " OF "), hud::utoa(static_cast<uint32_t>(shape.maxs[1] - shape.mins[1]), num));
			*p++ = ' ';
			for (int k = 60; k >= 0; k -= 4)
				*p++ = "0123456789abcdef"[(r.hash >> k) & 15];
			*p = 0;
			say(line);
		}
	}
}

} // namespace climbs
