// Made by lite-godot's tools/gdsub.py from src/brains/spawns_brain.gd, whose host is src/brains/spawns_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The map's spawn points: which are in use as a round begins, and which a wizard starts from. One copy for every
// build: Godot runs this (src/systems/spawn_system.gd), and the native builds its C++
// (native/wizardwars/spawns_gen.h, made by extern/lite-godot/tools/gdsub.py).
#pragma once
#include <stdint.h>

namespace spawns {

template <typename Host> struct SpawnsBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	// TFC's game code started with only the home spawns in use, and nothing in a map says which those are: by its
	// convention a base's have the lowest group_no of their team's, and the forward ones, for points taken, higher.
	void begin() {
		for (int32_t i = 0, i_end = this->count(); i < i_end; ++i) {
			if (!is_home(i)) {
				this->remove_group(this->group(i));
			}
		}
	}

	bool is_home(int32_t spawn) {
		if (this->side(spawn) == 0 || this->group(spawn) == 0) {
			return true;
		}
		for (int32_t i = 0, i_end = this->count(); i < i_end; ++i) {
			if (this->side(i) == this->side(spawn) && this->group(i) != 0 && this->group(i) < this->group(spawn)) {
				return false;
			}
		}
		return true;
	}

	// One for a wizard of team, any of those in use but the last it gave the team, unless that is the only one; -1 if
	// there is none. A map without the team's own has them for everyone.
	int32_t pick(int32_t team, int32_t last) {
		int32_t whose = (many(team, -1) > 0 ? team : 0);
		int32_t but = (many(whose, -1) > 1 ? last : -1);
		int32_t left = many(whose, but);
		if (left == 0) {
			return -1;
		}
		left = this->roll(left);
		for (int32_t i = 0, i_end = this->count(); i < i_end; ++i) {
			if (fits(i, whose, but)) {
				if (left == 0) {
					return i;
				}
				left -= 1;
			}
		}
		return -1;
	}

	int32_t many(int32_t whose, int32_t but) {
		int32_t n = 0;
		for (int32_t i = 0, i_end = this->count(); i < i_end; ++i) {
			if (fits(i, whose, but)) {
				n += 1;
			}
		}
		return n;
	}

	bool fits(int32_t spawn, int32_t whose, int32_t but) {
		return spawn != but && this->side(spawn) == whose && this->active(spawn);
	}
};

// The host, as src/brains/spawns_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t count() { return body->count(); }
	int32_t side(int32_t spawn) { return body->side(spawn); }
	int32_t group(int32_t spawn) { return body->group(spawn); }
	bool active(int32_t spawn) { return body->active(spawn); }
	void remove_group(int32_t of) { body->remove_group(of); }
	int32_t roll(int32_t n) { return body->roll(n); }
};

// The script on a body: SpawnsBrain<host<Body>>.
template <typename Body> using brain = SpawnsBrain<host<Body>>;

} // namespace spawns
