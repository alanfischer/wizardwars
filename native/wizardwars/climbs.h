// The checks' walks, before the game: on each map the engine's scripted walk (walk::script_hash), then the
// climbs, up each of its ladders from in front of each side of it, looking level and walking into it, and its
// doors, walked at from each side by a wizard it opens to and by one it doesn't. A line each, the same on every machine (gba/Makefile's check).
#pragma once
#include <stdint.h>

#include "doors.h"
#include "game.h"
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

inline doors::all tried EWRAM_INLINE; // the doors walked at

// How far a wizard of team gets, whole map units, from in front of door i of the map's and walking at it, yaw a
// quarter turn or more of them; or -1, there is no room to stand there. hash: of the way, and the door's. The door is shut
// again after, or shut is false.
inline int32_t through(int i, int yaw, uint8_t team, uint64_t & hash, bool & shut) {
	const map::brush & e = *tried.at(i).shape;
	const int32_t half = (yaw & 256 ? e.maxs[0] - e.mins[0] : e.maxs[2] - e.mins[2]) / 2 + 17; // a unit clear of it
	const int32_t eye[3] = { (e.mins[0] + e.maxs[0]) * 32768 - space::mul(half << 16, space::way_x(yaw)), (e.mins[1] + 65) * 65536,
		                     (e.mins[2] + e.maxs[2]) * 32768 - space::mul(half << 16, space::way_z(yaw)) };
	if (!walk::place_eye(eye))
		return -1;
	int32_t from[3], at[3];
	walk::origin(from);
	walk::origin(at);
	for (int t = 0; t < 60; t++) {
		visitor there[] = { { at, team } };
		tried.tick(50, there);
		walk::tick(yaw, 0, t < 20 ? 0 : 1, 0, false, false); // it waits for it to open
		walk::origin(at);
		for (int32_t v : at)
			hulls::mix(hash, v);
		hulls::mix(hash, tried.opened(i));
	}
	const int32_t gone = static_cast<int32_t>(space::distance(at, from, true) >> 16);
	visitor nobody[] = { { at, 0 } };
	for (int t = 0; t < 100; t++) // and is gone
		tried.tick(50, nobody);
	shut = tried.opened(i) == 0;
	return gone;
}

// Whether door i of the map's, open and shutting, opens again for a wizard of team in its way, and shuts once
// the way is clear.
inline bool turns_back(int i, uint8_t team) {
	const map::brush & e = *tried.at(i).shape;
	const int32_t in_it[3] = { (e.mins[0] + e.maxs[0]) * 32768, (e.mins[1] + e.maxs[1]) * 32768, (e.mins[2] + e.maxs[2]) * 32768 };
	const int thin = e.maxs[0] - e.mins[0] < e.maxs[2] - e.mins[2] ? 0 : 2;
	int32_t by_it[3] = { in_it[0], in_it[1], in_it[2] };
	by_it[thin] = (e.maxs[thin] + 17) * 65536;
	visitor at_it[] = { { by_it, team } }, in_way[] = { { in_it, team } }, nobody[] = { { in_it, 0 } };
	tried.tick(50, at_it);
	int t = 0;
	for (; t < 200 && tried.opened(i) < 1000; t++)
		tried.tick(50, nobody);
	for (; t < 200 && tried.opened(i) == 1000; t++) // it waits
		tried.tick(50, nobody);
	int32_t least = 1000;
	bool back = false;
	for (; t < 300 && !back; t++) {
		tried.tick(50, in_way);
		const int32_t now = tried.opened(i);
		back = now > least;
		least = now < least ? now : least;
	}
	for (t = 0; t < 100; t++)
		tried.tick(50, nobody);
	return back && least > 0 && tried.opened(i) == 0;
}

// The map's doors in turn, a line of each side with room to stand, to say.
template <class Say> void doorways(Say say) {
	tried.find();
	for (int i = 0; i < tried.count(); i++)
		for (int yaw = 0; yaw < 1024; yaw += 256) {
			const uint8_t team = tried.team(i) == 2 ? 2 : 1;
			uint64_t hash = 0xcbf29ce484222325ull;
			bool shut = true, still = true;
			const int32_t in = through(i, yaw, team, hash, shut);
			if (in < 0)
				continue;
			const int32_t kept = through(i, yaw, static_cast<uint8_t>(3 - team), hash, still);
			char line[120], num[12];
			char * p = hud::cat(hud::cat(line, "DOOR "), hud::utoa(static_cast<uint32_t>(i + 1), num));
			p = hud::cat(hud::cat(p, " YAW "), hud::utoa(static_cast<uint32_t>(yaw), num));
			p = hud::cat(hud::cat(p, " ITS TEAM GOES "), hud::utoa(static_cast<uint32_t>(in), num));
			p = hud::cat(hud::cat(p, " THE OTHER "), hud::utoa(static_cast<uint32_t>(kept < 0 ? 0 : kept), num));
			p = hud::cat(p, shut && still ? " SHUT " : " LEFT OPEN ");
			p = hud::cat(p, turns_back(i, team) ? "TURNS BACK " : "CRUSHES ");
			for (int k = 60; k >= 0; k -= 4)
				*p++ = "0123456789abcdef"[(hash >> k) & 15];
			*p = 0;
			say(line);
		}
}

// All of them on each of the count maps, a line of each to say. False if one's hulls are rejected, or it has
// more brush entities than brushes::max.
template <class Say> bool on_each(const game::place * maps, int count, Say say) {
	for (int i = 0; i < count; i++) {
		if (!walk::init(maps[i].level.map, maps[i].level.hulls))
			return false;
		const uint64_t h = walk::script_hash(1200);
		char line[80], * p = hud::cat(hud::cat(hud::cat(line, "WALK_HASH "), maps[i].name), " ");
		for (int k = 60; k >= 0; k -= 4)
			*p++ = "0123456789abcdef"[(h >> k) & 15];
		*p = 0;
		say(line);
		if (brushes::now.left_out) // more brush entities than there is room for
			return false;
		all(maps[i].level.map, say);
		doorways(say);
	}
	return true;
}

} // namespace climbs
