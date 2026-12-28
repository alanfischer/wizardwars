// Made by lite-godot's tools/gdsub.py from src/brains/fireball_brain.gd, whose host is src/brains/fireball_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What a fireball is: its numbers, how long it flies and what its burst does. One copy for every
// build: Godot runs this (src/projectiles/fireball.gd), and the native builds its C++
// (native/wizardwars/fireball_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace fireball {

template <typename Host> struct FireballBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(1.7);
	static constexpr real MANA_COST = Host::lit(20.0);
	static constexpr real SPEED = Host::lit(18.0);
	static constexpr real LIFETIME = Host::lit(5.0);
	static constexpr real DAMAGE = Host::lit(40.0);
	static constexpr real RADIUS = Host::lit(4.0); // 128 of GoldSrc's units
	static constexpr real KNOCKBACK = Host::lit(12.0); // 480 GS u/s at the blast centre — enough to rocket jump

	bool flying = true;
	real age = Host::lit(0.0);

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (age >= LIFETIME) {
			burst();
		} else if (this->fly(dt)) {
			burst();
		}
	}

	// The caster is pushed too, so a fireball at your own feet launches you. Before the damage, or
	// the push skips whoever the blast kills and their body never feels it.
	void burst() {
		if (!flying) {
			return;
		}
		flying = false;
		this->show_burst();
		this->push_out(KNOCKBACK, RADIUS);
		this->hurt_near(DAMAGE, RADIUS);
		this->gone();
	}
};

// The host, as src/brains/fireball_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool fly(real dt) { return body->fly(dt); }
	void show_burst() { body->show_burst(); }
	void push_out(real speed, real radius) { body->push_out(speed, radius); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
	void gone() { body->gone(); }
};

// The script on a body: FireballBrain<host<Body>>.
template <typename Body> using brain = FireballBrain<host<Body>>;

} // namespace fireball
