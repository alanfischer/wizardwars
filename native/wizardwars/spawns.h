// The map's spawn points. Which are in use as a round begins, and which one a wizard gets, is the game's own
// GDScript, src/brains/spawns_brain.gd, as the C++ lite-godot's gdsub.py makes of it (spawns_gen.h). This is its
// body, as spawn_system.gd is in Godot.
#pragma once
#include <stdint.h>

#include "map.h"
#include "space.h"
#include "spawns_gen.h"

namespace spawns {

class all {
public:
	static constexpr int max = 64;

	void find(const uint8_t * map) {
		count_ = left_out_ = 0;
		dice_ = space::dice {};
		for (int8_t & l : last_)
			l = -1;
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++) {
			// Not the dragonriders': there are no dragons here.
			if (!e[i].is("info_player_teamspawn") && !e[i].is("i_p_t") && !e[i].is("info_player_start") && !e[i].is("info_player_deathmatch"))
				continue;
			if (count_ == max)
				left_out_++;
			else
				point_[count_++] = { &e[i], static_cast<int16_t>(e[i].number("goal_no")), static_cast<int16_t>(e[i].number("group_no")),
					                 static_cast<uint8_t>(e[i].number("team_no")), true };
		}
		mind_.body = this;
		mind_.begin();
	}

	// One for a wizard of team, facing its yaw; null if none is in use.
	const map::entity * pick(uint8_t team) {
		const int at = mind_.pick(team, last_[team % teams]);
		if (at < 0)
			return nullptr;
		last_[team % teams] = static_cast<int8_t>(at);
		return point_[at].is;
	}
	// Whether team has any of its own, in use or not.
	bool has(uint8_t team) const {
		for (int i = 0; i < count_; i++)
			if (point_[i].team == team)
				return true;
		return false;
	}

	// Into use, or out of it.
	void set(int32_t goal, bool on) {
		for (int i = 0; goal && i < count_; i++)
			if (point_[i].goal == goal)
				point_[i].on = on;
	}
	void set_group(int32_t of, bool on) {
		for (int i = 0; of && i < count_; i++)
			if (point_[i].group == of)
				point_[i].on = on;
	}
	int index_of(const map::entity * e) const {
		for (int i = 0; i < count_; i++)
			if (point_[i].is == e)
				return i;
		return -1;
	}
	void turn(int i, bool on) { point_[i].on = on; }
	bool active(int32_t i) const { return point_[i].on; }

	// The brain's (spawns_brain_host.gd), with active().
	int32_t count() const { return count_; }
	int32_t side(int32_t i) const { return point_[i].team; }
	int32_t group(int32_t i) const { return point_[i].group; }
	int left_out() const { return left_out_; } // there was no room for
	void remove_group(int32_t of) { set_group(of, false); }
	int32_t roll(int32_t n) { return dice_.roll(0, n - 1); }

private:
	static constexpr int teams = 5; // and none
	struct point {
		const map::entity * is;
		int16_t goal, group;
		uint8_t team;
		bool on;
	};
	point point_[max] {};
	int count_ = 0, left_out_ = 0;
	int8_t last_[teams] {}; // the one each team got last
	space::dice dice_;
	::spawns::brain<all> mind_;
};

} // namespace spawns
