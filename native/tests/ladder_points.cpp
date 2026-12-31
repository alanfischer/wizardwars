// Where the native builds say a player is on one of a map's ladders, and which way its face looks, at
// points round each: a line each, "x,y,z,on,nx,nz", the player's feet in metres. gba/Makefile's `make
// ladder_points` keeps ww_wstland4's in godot/tests/fixtures, for the game to be asked the same
// (godot/tests/test_ladder_points.gd).
//
// The game's player is a round post 0.4 m in radius there, and a box 0.4 m to a side here, as pmove's
// is: they reach as far straight at a panel, but at one set across a corner the box reaches further.
// Points where that decides it are left out, and those where a player doesn't fit.
//
//   ladder_points MAP.bin HULLS.bin          (built with WALK_BODIES for two sets of ladders)
#include <math.h>
#include <stdio.h>

#include <vector>

#include "host_file.h"
#include "ladders.h"
#include "walk.h"

// Whether the round post, a hair thinner than it is, touches it: any of many points through it is inside.
static bool post_on(hopbsp::hull<ladders::F> hull, const map::brush & e, const double at[3]) {
	hull.root = e.heads[0];
	for (int up = 1; up < 72; up += 2)
		for (int out = 0; out < 16; out++)
			for (int turn = 0; turn < 64; turn++) {
				const double angle = turn * 6.283185307 / 64;
				const ladders::F q[3] = { pmove::lit(at[0] + out * cos(angle)), pmove::lit(at[1] + up), pmove::lit(at[2] + out * sin(angle)) };
				if (hopbsp::hull_point_contents(hull, hull.root, q) == hop_bsp::CONTENTS_SOLID)
					return true;
			}
	return false;
}

int main(int argc, char ** argv) {
	if (argc != 3)
		return 2;
	const std::vector<uint8_t> map = host::read_file(argv[1]), blob = host::read_file(argv[2]);
	hopbsp::hull<ladders::F> hulls[4];
	if (!walk::init(map.data(), blob.data()) || !hulls::load_hulls(blob.data(), hulls))
		return 1;
	walk_player::player_world & world = *walk::world();
	ladders::triggers ladders;
	ladders.find(map.data());
	ladders.add(world);

	int n;
	const map::entity * e = map::entities(map.data(), n);
	for (int i = 0; i < n; i++) {
		if (!e[i].shape() || !e[i].is("func_ladder"))
			continue;
		const map::brush & b = *e[i].shape();
		const double lo[3] = { double(b.mins[0]), double(b.mins[1]), double(b.mins[2]) };
		const double hi[3] = { double(b.maxs[0]), double(b.maxs[1]), double(b.maxs[2]) };
		for (int axis = 0; axis < 3; axis += 2)
			for (int side = -1; side <= 1; side += 2)
				for (double out : { 1.0, 8.0, 12.5, 15.5, 16.5, 30.0 }) // the player is 16 to a side
					for (double along : { -0.45, -0.25, -0.1, 0.0, 0.1, 0.25, 0.45 })
						for (double up : { -80.0, -70.0, 0.0, 0.5, 3.0, 4.0 }) { // the feet, off the foot, middle, or top
							double at[3];
							const int other = 2 - axis;
							at[axis] = side < 0 ? lo[axis] - out : hi[axis] + out;
							at[other] = (lo[other] + hi[other]) / 2 + along * (hi[other] - lo[other]);
							at[1] = up < 0 ? lo[1] + up : up == 0 ? lo[1] : up == 0.5 ? (lo[1] + hi[1]) / 2 : hi[1] + (up - 3.5) * 4;
							pmove::player p;
							for (int k = 0; k < 3; k++)
								p.origin[k] = pmove::lit(at[k] + (k == 1 ? pmove::feet_below_origin : 0));
							if (hopbsp::hull_point_contents(hulls[1], hulls[1].root, p.origin) == hop_bsp::CONTENTS_SOLID)
								continue;
							world.place(p);
							ladders::F normal[3] {};
							const bool on = ladders.on(world, p, hulls, normal);
							const bool straight = b.maxs[0] - b.mins[0] == 4 || b.maxs[2] - b.mins[2] == 4;
							if (!straight && on && !post_on(hulls[0], b, at))
								continue;
							printf("%.4f,%.4f,%.4f,%d,%.4f,%.4f\n", at[0] / 40, at[1] / 40, at[2] / 40, on, normal[0].raw / 65536.0, normal[2].raw / 65536.0);
						}
	}
	return 0;
}
