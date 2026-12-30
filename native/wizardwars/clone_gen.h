// Made by lite-godot's tools/gdsub.py from src/brains/clone_brain.gd, whose host is src/brains/clone_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The aeromancer's clone: the caster, running, turns an eighth of a turn to one side, and a likeness of them goes on to the other,
// as fast, for a while. One copy for every build: Godot runs this (src/weapons/clone_weapon.gd, src/effects/wizard_clone.gd), and the
// native builds its C++ (native/wizardwars/clone_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace clone {

template <typename Host> struct CloneBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(3.0);
	static constexpr real MANA = Host::lit(15.0);
	static constexpr real MIN_SPEED = Host::lit(5.0); // 200 GS * 0.025
	static constexpr real TURNS = Host::lit(45.0); // degrees, to the left
	static constexpr real LIFETIME = Host::lit(3.0);
	static constexpr real WHOLE_FOR = Host::lit(1.5); // from then on it fades
	static constexpr real SOLIDITY = Host::lit(0.85); // till then

	real age = Host::lit(0.0);

	// Whether it can be cast at all.
	bool ready() {
		return this->on_ground() && this->speed() >= MIN_SPEED;
	}

	// mirrored: the caster to the right, the likeness to the left.
	void cast(bool mirrored) {
		real by = (mirrored ? -TURNS : TURNS);
		this->send(-by);
		this->turn(by);
	}

	// The likeness, on its way.
	void think(real dt) {
		age += dt;
		this->drift(dt);
		if (age >= LIFETIME) {
			this->gone();
		}
	}
};

// The host, as src/brains/clone_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool on_ground() { return body->on_ground(); }
	real speed() { return body->speed(); }
	void send(real degrees) { body->send(degrees); }
	void turn(real degrees) { body->turn(degrees); }
	void drift(real dt) { body->drift(dt); }
	void gone() { body->gone(); }
};

// The script on a body: CloneBrain<host<Body>>.
template <typename Body> using brain = CloneBrain<host<Body>>;

} // namespace clone
