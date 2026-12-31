// Lengths and ways, as godot/geom_util.gd is in Godot: Q16 map units, 40 to the metre, and ways of a length of 1 in Q14.
#pragma once
#include <stdint.h>
#include <string.h>

#include "angle.h"
#include "space.h"

namespace ww {

// v thousandths of a metre (of a metre a second) in map units: metre / 1000 is 65536 / 25, and this divides no 64 bits.
constexpr int32_t units(int32_t v) { return v / 25 * 65536 + v % 25 * 65536 / 25; }
// v of them along dir (Q14): dir * v * metre / 1000 >> 14, a part at a time for the same reason.
constexpr int32_t along(int32_t dir, int32_t v) {
	const int32_t rest = dir * (v % 25);
	return dir * (v / 25) * 4 + rest / 25 * 4 + (rest % 25 * 65536 / 25 >> 14);
}
constexpr int32_t straight_up[3] = { 0, 1 << 14, 0 }; // Q14
// Whether a and b are r thousandths of a metre apart at most.
inline bool near(const int32_t a[3], const int32_t b[3], int32_t r) { return space::distance(a, b, false) <= units(r); }

// A direction, Q14, to a length of 1: what that was. One of none stays.
inline int32_t to_unit(int32_t v[3]) {
	const int32_t len = static_cast<int32_t>(space::isqrt(int64_t(v[0]) * v[0] + int64_t(v[1]) * v[1] + int64_t(v[2]) * v[2]));
	for (int i = 0; len && i < 3; i++)
		v[i] = v[i] * (1 << 14) / len;
	return len;
}
// The way x, y, z goes, Q14, into dir, and its length. One of none leaves dir as it is.
inline int64_t way_of(int64_t x, int64_t y, int64_t z, int32_t dir[3]) {
	const int64_t far = space::length(x, y, z);
	if (far)
		dir[0] = static_cast<int32_t>((x << 14) / far), dir[1] = static_cast<int32_t>((y << 14) / far), dir[2] = static_cast<int32_t>((z << 14) / far);
	return far;
}
inline int64_t way_to(const int32_t from[3], const int32_t to[3], int32_t dir[3]) { return way_of(int64_t(to[0]) - from[0], int64_t(to[1]) - from[1], int64_t(to[2]) - from[2], dir); }
// How nearly at is where dir (Q14) goes from from: the cosine, thousandths.
inline int32_t cosine(const int32_t from[3], const int32_t dir[3], const int32_t at[3]) {
	const int64_t far = space::distance(from, at, false);
	int64_t so = 0;
	for (int i = 0; i < 3; i++)
		so += (int64_t(at[i]) - from[i]) * dir[i];
	return far ? static_cast<int32_t>((so / far * 1000) >> 14) : 0;
}

// dir, Q14, turned toward to by so many degrees at most (HomingBehavior.turned): thousandths a second, for ms.
inline void turn_to(int32_t dir[3], const int32_t to[3], int32_t degrees, int32_t ms) {
	const int by = static_cast<int>((int64_t(degrees) * ms * 1024 + 180000000) / 360000000); // of 1024 to a turn
	const int32_t c = space::cos1024(by), s = space::sin1024(by);
	const auto dot = [](const int32_t a[3], const int32_t b[3]) { return static_cast<int32_t>((int64_t(a[0]) * b[0] + int64_t(a[1]) * b[1] + int64_t(a[2]) * b[2]) >> 14); };
	const int32_t so = dot(dir, to);
	if (so >= c) {
		memcpy(dir, to, 3 * sizeof *dir);
		return;
	}
	int32_t aside[3]; // the way to it from dir, square to that
	for (int i = 0; i < 3; i++)
		aside[i] = to[i] - space::mul(dir[i], so);
	if (to_unit(aside) < 1 << 6) // right behind it: any way will do
		aside[0] = -dir[2], aside[1] = 1 << 10, aside[2] = dir[0], to_unit(aside);
	for (int i = 0; i < 3; i++)
		dir[i] = space::mul(dir[i], c) + space::mul(aside[i], s);
	to_unit(dir);
}

} // namespace ww
