// Made by lite-godot's tools/gdsub.py from src/brains/hold_brain.gd, whose host is src/brains/hold_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A spell that lasts for as long as it is held, the rays, Levitate and Invisibility: it is paid for once, as it begins, and then
// drinks a little mana all the while, till there is none. One copy for every build: Godot runs this (src/player.gd), and the
// native builds its C++ (native/wizardwars/hold_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace hold {

template <typename Host> struct HoldBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(0.1); // of Levitate and Invisibility: at once, all but
	static constexpr real LEVITATE_MANA = Host::lit(5.0);
	static constexpr real LEVITATE_DRAIN = Host::lit(2.0); // a second
	static constexpr real LEVITATE_GRAVITY = Host::lit(0.1); // of the whole
	static constexpr real LEVITATE_LIFT = Host::lit(5.0); // metres a second up, as it begins
	static constexpr real INVISIBILITY_MANA = Host::lit(8.0);
	static constexpr real INVISIBILITY_DRAIN = Host::lit(2.5);

	bool paid = false;

	// What casting costs now. drain: what the spell drinks a second, 0 for one that isn't held.
	real price(real mana_cost, real drain) {
		return (paid && drain > Host::lit(0.0) ? Host::lit(0.0) : mana_cost);
	}

	// It was cast.
	void cast(real drain) {
		if (drain > Host::lit(0.0)) {
			paid = true;
		}
	}

	void let_go() {
		paid = false;
	}

	void think(real dt, real drain) {
		if (!paid) {
			return;
		}
		this->drink(drain, dt);
		if (this->mana_left() <= Host::lit(0.0)) {
			paid = false;
			this->ran_dry();
		}
	}
};

// The host, as src/brains/hold_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	real mana_left() { return body->mana_left(); }
	void drink(real rate, real dt) { body->drink(rate, dt); }
	void ran_dry() { body->ran_dry(); }
};

// The script on a body: HoldBrain<host<Body>>.
template <typename Body> using brain = HoldBrain<host<Body>>;

} // namespace hold
