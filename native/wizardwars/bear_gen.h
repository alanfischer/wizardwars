// Made by lite-godot's tools/gdsub.py from src/brains/bear_brain.gd, whose host is src/brains/bear_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The geomancer as a bear: slower, harder to kill, with a bite for a staff, for as long as the mana lasts. One copy for every
// build: Godot runs this (src/player.gd), and the native builds its C++ (native/wizardwars/bear_gen.h, made by
// extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace bear {

template <typename Host> struct BearBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real MANA = Host::lit(20.0); // to become one; back is free
	static constexpr real COOLDOWN = Host::lit(0.5);
	static constexpr real SPEED = Host::lit(0.5); // of a wizard's whole speed
	static constexpr real HEALTH = Host::lit(200.0); // at most
	static constexpr real DRINKS = Host::lit(5.0); // mana
	static constexpr real DRINKS_EVERY = Host::lit(2.5);
	static constexpr real BITE_DAMAGE = Host::lit(150.0);
	static constexpr real BITE_REACH = Host::lit(1.2); // 48 GS * 0.025
	static constexpr real BITE_COOLDOWN = Host::lit(1.0);

	bool is_bear = false;
	real wait = Host::lit(0.0);

	// The spell: a bear, or a wizard again.
	void turn() {
		become(!is_bear);
	}

	void become(bool bear) {
		is_bear = bear;
		wait = Host::lit(0.0);
		this->change(bear);
	}

	// Over, by something else's doing: death's, or another class's.
	void clear() {
		is_bear = false;
		wait = Host::lit(0.0);
	}

	void think(real dt) {
		if (!is_bear) {
			return;
		}
		wait += dt;
		if (wait < DRINKS_EVERY) {
			return;
		}
		wait -= DRINKS_EVERY;
		this->drink_at_once(DRINKS);
		if (this->mana_left() <= Host::lit(0.0)) {
			become(false);
		}
	}
};

// The host, as src/brains/bear_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	real mana_left() { return body->mana_left(); }
	void drink_at_once(real amount) { body->drink_at_once(amount); }
	void change(bool bear) { body->change(bear); }
};

// The script on a body: BearBrain<host<Body>>.
template <typename Body> using brain = BearBrain<host<Body>>;

} // namespace bear
