// Made by lite-godot's tools/gdsub.py from src/shared/clone.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// An aeromancer's likeness, on its way: clone_spell.gd sends it. Metres and seconds.
#pragma once
#include <stdint.h>

namespace clone {

template <typename Host> struct Clone : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real LIFETIME = Host::lit(3.0);
	static constexpr real WHOLE_FOR = Host::lit(1.5); // from then on it fades
	static constexpr real SOLIDITY = Host::lit(0.85); // till then

	real age = Host::lit(0.0);

	void think(real dt) {
		age += dt;
		this->drift(dt);
		if (age >= LIFETIME) {
			this->gone();
		}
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
	void drift(real dt) { body->drift(dt); }
	void gone() { body->gone(); }
};

// The script on a body.
template <typename Body> using rules = Clone<host<Body>>;

} // namespace clone
