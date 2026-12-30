// Made by lite-godot's tools/gdsub.py from src/shared/grimfeast.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The necromancer's Grimfeast, on a body. Metres and seconds.
#pragma once
#include <stdint.h>

namespace grimfeast {

template <typename Host> struct Grimfeast : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(3.0);
	static constexpr real MANA = Host::lit(25.0);
	static constexpr real RADIUS = Host::lit(2.0);

	// True if there was one to eat.
	bool cast() {
		if (!this->eat(RADIUS)) {
			return false;
		}
		this->feast();
		return true;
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
	bool eat(real radius) { return body->eat(radius); }
	void feast() { body->feast(); }
};

// The script on a body.
template <typename Body> using rules = Grimfeast<host<Body>>;

} // namespace grimfeast
