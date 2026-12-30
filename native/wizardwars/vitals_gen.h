// Made by lite-godot's tools/gdsub.py from src/brains/vitals_brain.gd, whose host is src/brains/vitals_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The health of whatever can be felled and is no player: a plant, a beast, a thing. It may mend itself, so much every so often. One
// copy for every build: Godot runs this (src/behaviors/health_behavior.gd extends it), and the native builds its C++
// (native/wizardwars/vitals_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace vitals {

template <typename Host> struct VitalsBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	real health = Host::lit(100.0);
	real max_health = Host::lit(100.0);
	bool is_dead = false;
	real regen_amount = Host::lit(0.0); // each time; 0 for what doesn't mend
	real regen_interval = Host::lit(1.0);
	// How big the last blow was. What it is for is the death that reads it: a dragon comes apart over GameConsts.GIB_DAMAGE and leaves a
	// body under it. A kill() that isn't an injury CLEARS it: a body that took a hit and was later put down some other way must not read
	// that old hit as the one that killed it.
	real last_damage = Host::lit(0.0);
	real regen_wait = Host::lit(0.0);

	void begin(real whole) {
		health = whole;
		max_health = whole;
		is_dead = false;
		last_damage = Host::lit(0.0);
		regen_wait = Host::lit(0.0);
	}

	void hurt(real amount) {
		if (is_dead) {
			return;
		}
		health -= amount;
		last_damage = amount;
		if (health <= Host::lit(0.0)) {
			fell();
		}
	}

	void mend(real amount) {
		if (health >= max_health) {
			return;
		}
		health += amount;
		if (health > max_health) {
			health = max_health;
		}
	}

	void think(real dt) {
		if (is_dead || regen_amount <= Host::lit(0.0)) {
			return;
		}
		regen_wait -= dt;
		if (regen_wait <= Host::lit(0.0)) {
			regen_wait = regen_interval;
			mend(regen_amount);
		}
	}

	void fell() {
		if (is_dead) {
			return;
		}
		is_dead = true;
		this->felled();
	}
};

// The host, as src/brains/vitals_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void felled() { body->felled(); }
};

// The script on a body: VitalsBrain<host<Body>>.
template <typename Body> using brain = VitalsBrain<host<Body>>;

} // namespace vitals
