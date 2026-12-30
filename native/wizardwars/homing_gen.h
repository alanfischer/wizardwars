// Made by lite-godot's tools/gdsub.py from src/brains/homing_brain.gd, whose host is src/brains/homing_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// How what seeks someone finds them and turns to them. It keeps to the one it found till they are dead or gone. One copy for
// every build: Godot runs this (src/behaviors/homing_behavior.gd), and the native builds its C++
// (native/wizardwars/homing_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres, seconds and degrees.
#pragma once
#include <stdint.h>

namespace homing {

template <typename Host> struct HomingBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	real sees = Host::lit(12.5); // this far
	real turns = Host::lit(360.0); // degrees a second
	real looks_every = Host::lit(0.1); // seconds from one look for someone to the next
	bool hunting = false;
	real look_wait = Host::lit(0.0);

	void steer(real dt) {
		look_wait -= dt;
		if (hunting && !this->prey_lives()) {
			hunting = false;
		}
		if (hunting) {
			this->turn(turns, dt);
		} else if (look_wait <= Host::lit(0.0)) {
			look_wait = looks_every;
			if (this->find(sees)) {
				hunting = true;
				this->found(); // it turns from the next tick on, not this one
			}
		}
	}
};

// The host, as src/brains/homing_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool prey_lives() { return body->prey_lives(); }
	bool find(real sees) { return body->find(sees); }
	void found() { body->found(); }
	void turn(real degrees, real dt) { body->turn(degrees, dt); }
};

// The script on a body: HomingBrain<host<Body>>.
template <typename Body> using brain = HomingBrain<host<Body>>;

} // namespace homing
