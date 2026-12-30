// A wizard as the map's things see it (doors.h, goals.h, hurts.h), and what a tick of them does to it.
#pragma once
#include <stdint.h>

#include "map.h"
#include "mover.h"
#include "pushers.h"
#include "triggers.h"

constexpr int nobody = -1; // no visitor

struct visitor {
	const int32_t * pos; // its box's centre
	uint8_t team; // 0: it isn't there, dead or flying
	uint8_t side = 0; // its team all the same
	uint8_t element = 0; // GameConsts.Element, its class
	int yaw = 0; // the way it faces, 1024 to a turn
	bool took = false; // a pickup, or a flag
	int32_t heal = 0, mana = 0, hurt = 0; // thousandths
	bool burnt = false; // by some of that
	int32_t points = 0;
	const char * told = nullptr; // the map's words for it, as the map has them (words.h)
	int told_of = nobody; // the visitor they are about
	bool sent_back = false; // to a spawn point, whole
	pushers::pushed moves = {}; // it, for what the map slides to move
	int32_t * put = nullptr; // where pos is kept, for that to write
};
constexpr int max_visitors = 8; // a bit each

// Slides brush entity b to off from where the map has it, with whoever stands on it or is in its way; below 0, or which of
// them couldn't be moved, and then nothing was.
template <int N> int slide(brushes::one & b, const int32_t off[3], visitor (&visitors)[N]) {
	pushers::pushed who[N];
	for (int i = 0; i < N; i++)
		who[i] = visitors[i].team ? visitors[i].moves : pushers::pushed {};
	const int in_way = pushers::push(b, off, who);
	for (int i = 0; i < N; i++)
		if (who[i].body && visitors[i].put)
			for (int k = 0; k < 3; k++)
				visitors[i].put[k] = who[i].body->origin[k].raw;
	return in_way;
}

// What slides one: a door, a train. Its mind is told of who is in its way, and has them hurt.
struct slider {
	brushes::one * b;
	visitor * in_way; // while its mind is told

	void hurt_blocker(int32_t damage) {
		if (in_way)
			in_way->hurt += damage;
	}
};
// s slid to off; or if someone is in its way who can't be moved, its clock put back to was, its mind told, and false.
template <class Slider, int N> bool slid(Slider & s, const int32_t off[3], int32_t & clock, int32_t was, visitor (&visitors)[N]) {
	const int at = slide(*s.b, off, visitors);
	if (at < 0)
		return true;
	clock = was;
	s.in_way = &visitors[at];
	s.mind.blocked();
	s.in_way = nullptr;
	return false;
}

// What a thing sets off, by its "target" (chains.h).
namespace chains {
enum how : uint8_t { off, on, toggle }; // TriggerSystem.Type
void fire(const char * target, int by);
} // namespace chains

// How far a wizard's box goes from its middle, along x, y and z: hull 1's.
constexpr int32_t half_size[3] = { 16 << 16, mover::body_feet, 16 << 16 };

// The middle of a piece of the map.
inline void middle_of(const int16_t mins[3], const int16_t maxs[3], int32_t out[3]) {
	for (int i = 0; i < 3; i++)
		out[i] = (mins[i] + maxs[i]) * 32768;
}

// A wizard's box, its middle at pos, and margin round it, for whether it touches a piece of the map: in whole units,
// since those are.
struct reach {
	int32_t lo[3], hi[3];

	reach() = default;
	explicit reach(const int32_t pos[3], int32_t margin = 0) {
		for (int i = 0; i < 3; i++) {
			lo[i] = (pos[i] - half_size[i] - margin + 0xFFFF) >> 16;
			hi[i] = (pos[i] + half_size[i] + margin) >> 16;
		}
	}
	bool touches(const int16_t mins[3], const int16_t maxs[3]) const {
		for (int i = 0; i < 3; i++)
			if (hi[i] < mins[i] || lo[i] > maxs[i])
				return false;
		return true;
	}
};

// The triggers visitor c is in. A tick asks several times, mostly of one who hasn't moved: the last answer is kept.
struct last_place {
	int32_t pos[3];
	uint32_t changes; // triggers.h's, then
	triggers::set in;
};
inline last_place last_places[max_visitors] EWRAM_INLINE(last_places);
inline const triggers::set & triggers_in(int c, const visitor & v) {
	last_place & last = last_places[c];
	if (last.changes != triggers::now.changes || memcmp(last.pos, v.pos, sizeof last.pos)) {
		memcpy(last.pos, v.pos, sizeof last.pos);
		last.changes = triggers::now.changes;
		last.in = {};
		const reach r(v.pos);
		triggers::touching(r.lo, r.hi, last.in);
	}
	return last.in;
}

// Where a thing of the map's is, if that isn't always a piece of it.
struct touch_box {
	int32_t lo[3], hi[3]; // Q16 map units

	void of(const map::brush & b) {
		for (int i = 0; i < 3; i++) {
			lo[i] = b.mins[i] * 65536;
			hi[i] = b.maxs[i] * 65536;
		}
	}
	void round(const int32_t at[3], int32_t far) {
		for (int i = 0; i < 3; i++) {
			lo[i] = at[i] - far;
			hi[i] = at[i] + far;
		}
	}
	void middle(int32_t out[3]) const {
		for (int i = 0; i < 3; i++)
			out[i] = lo[i] / 2 + hi[i] / 2;
	}
	// Whether a wizard, its box's centre at pos, touches it.
	bool touches(const int32_t pos[3]) const {
		for (int i = 0; i < 3; i++)
			if (pos[i] + half_size[i] < lo[i] || pos[i] - half_size[i] > hi[i])
				return false;
		return true;
	}
};
