// Made by lite-godot's tools/gdsub.py from src/shared/living.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// A wizard's health, and their way back from death. Seconds.
#pragma once
#include <stdint.h>

namespace living {

constexpr int32_t OVERHEAL_DRAIN = 1; // a second, of what is over their own

template <typename Host> struct Living : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real RESPAWNS_IN = Host::lit(5.0); // after dying

	// Their health once they are healed by amount: up to their own, whole, or by some spells half as much over.
	real healed(real health, real whole, real amount, bool over) {
		real most = whole;
		if (over) {
			most = whole * 3 / 2;
		}
		if (health >= most) {
			return health;
		}
		if (health + amount > most) {
			return most;
		}
		return health + amount;
	}

	// And dt later: what is over their own goes again.
	real drained(real health, real whole, real dt) {
		if (health <= whole) {
			return health;
		}
		real left = health - OVERHEAL_DRAIN * dt;
		if (left < whole) {
			return whole;
		}
		return left;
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
};

// The script on a body.
template <typename Body> using rules = Living<host<Body>>;

} // namespace living
