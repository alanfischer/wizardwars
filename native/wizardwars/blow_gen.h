// Made by lite-godot's tools/gdsub.py from src/shared/blow.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// A staff's blow.
#pragma once
#include <stdint.h>

namespace blow {

template <typename Host> struct Blow : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(0.5);
	static constexpr real DAMAGE = Host::lit(30.0);
	static constexpr real REACH = Host::lit(1.6); // metres: 64 of GoldSrc's units

	// True if it hit something.
	bool swing(real reach, real damage) {
		if (!this->meets(reach)) {
			return false;
		}
		this->strike(damage);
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
	bool meets(real reach) { return body->meets(reach); }
	void strike(real damage) { body->strike(damage); }
};

// The script on a body.
template <typename Body> using rules = Blow<host<Body>>;

} // namespace blow
