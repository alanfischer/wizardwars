// Made by lite-godot's tools/gdsub.py from src/shared/lightning_bolt.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The lightning bolt, a beam that is there at once, again and again for as long as the trigger is held. Metres and seconds.
#pragma once
#include <stdint.h>

namespace lightning_bolt {

template <typename Host> struct LightningBolt : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(0.25);
	static constexpr real MANA = Host::lit(2.0);
	static constexpr real REACH = Host::lit(205.0); // 8192 GS * 0.025
	static constexpr real DAMAGE = Host::lit(10.0);

	// It has met something: someone's head, or not.
	void land(bool head) {
		this->strike((head ? DAMAGE + DAMAGE : DAMAGE));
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
	void strike(real damage) { body->strike(damage); }
};

// The script on a body.
template <typename Body> using rules = LightningBolt<host<Body>>;

} // namespace lightning_bolt
