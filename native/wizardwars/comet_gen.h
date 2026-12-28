// Made by lite-godot's tools/gdsub.py from src/brains/comet_brain.gd, whose host is src/brains/comet_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What a comet is, a spawn guard's (trigger_comet) or a combo's: its numbers, when it bursts and what that does. One
// copy for every build: Godot runs this (src/projectiles/comet.gd), and the native builds its C++
// (native/wizardwars/comet_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace comet {

template <typename Host> struct CometBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real SKY = Host::lit(25.6); // how far over whom it is after it starts: 1024 of GoldSrc's units
	static constexpr real SPEED = Host::lit(16.0);
	static constexpr real LIFETIME = Host::lit(8.0); // in case it never gets there
	static constexpr real CLOSE = Host::lit(1.25); // this near them it bursts
	static constexpr real DAMAGE = Host::lit(200.0);
	static constexpr real RADIUS = Host::lit(5.0);

	bool flying = true;
	real age = Host::lit(0.0);

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (age >= LIFETIME || this->hunted_dead() || this->distance() < CLOSE || this->fly(dt)) {
			burst();
		}
	}

	void burst() {
		if (!flying) {
			return;
		}
		flying = false;
		this->show_burst();
		this->hurt_near(DAMAGE, RADIUS);
		this->gone();
	}
};

// The host, as src/brains/comet_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool hunted_dead() { return body->hunted_dead(); }
	real distance() { return body->distance(); }
	bool fly(real dt) { return body->fly(dt); }
	void show_burst() { body->show_burst(); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
	void gone() { body->gone(); }
};

// The script on a body: CometBrain<host<Body>>.
template <typename Body> using brain = CometBrain<host<Body>>;

} // namespace comet
