// Made by lite-godot's tools/gdsub.py from src/shared/spell_choice.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// Which of what it carries a bot fights with. Metres.
#pragma once
#include <stdint.h>

namespace spell_choice {

template <typename Host> struct SpellChoice : Host {
	using real = typename Host::real;
	using Host::Host;

	// The spell for a foe so far off: of those it has the mana for, the one for the least range that will do, or else for the
	// longest. 0, its staff, if there is none.
	int32_t choose(real distance) {
		int32_t best = 0;
		real best_range = Host::lit(0.0);
		for (int32_t i = 0, i_end = this->count(); i < i_end; ++i) {
			real reach = this->range_of(i);
			if (reach <= Host::lit(0.0) || !this->affordable(i)) {
				continue;
			}
			if (best_range <= Host::lit(0.0) || ((best_range < distance ? reach > best_range : reach >= distance && reach < best_range))) {
				best = i;
				best_range = reach;
			}
		}
		return best;
	}
};

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t count() { return body->count(); }
	real range_of(int32_t i) { return body->range_of(i); }
	bool affordable(int32_t i) { return body->affordable(i); }
};

// The script on a body.
template <typename Body> using rules = SpellChoice<host<Body>>;

} // namespace spell_choice
