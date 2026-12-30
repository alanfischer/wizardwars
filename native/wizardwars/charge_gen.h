// Made by lite-godot's tools/gdsub.py from src/shared/charge.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// A spell that is held to charge and cast by letting go, the Spot Bolt: how long it has been, what that is worth, and what
// comes of too long. Metres and seconds.
#pragma once
#include <stdint.h>

namespace charge {

constexpr int32_t DAMAGE = 80; // of a whole charge

template <typename Host> struct Charge : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(1.5);
	static constexpr real MANA = Host::lit(5.0);
	static constexpr real RANGE = Host::lit(205.0); // 8192 GS * 0.025
	static constexpr real LEAST = Host::lit(0.1); // of that, for none at all
	static constexpr real WHOLE_AT = Host::lit(11.0);
	static constexpr real FLASHES_AT = Host::lit(14.0); // the light where it will strike
	static constexpr real CRACKLES_AT = Host::lit(12.0);
	static constexpr real BACKFIRES_AT = Host::lit(16.0);
	static constexpr real SELF_DAMAGE = Host::lit(40.0);

	bool charging = false;
	real time = Host::lit(0.0);

	void begin() {
		charging = true;
		time = Host::lit(0.0);
	}

	void clear() {
		charging = false;
		time = Host::lit(0.0);
	}

	// most: how long it can be held, 0 for as long as one likes.
	void think(real dt, real most) {
		if (!charging) {
			return;
		}
		time += dt;
		if (most > Host::lit(0.0) && time >= most) {
			clear();
			this->backfire();
		}
	}

	// Let go after so long, what share of its whole harm it does: from LEAST evenly up to 1.
	real share_at(real held) {
		if (held >= WHOLE_AT) {
			return Host::lit(1.0);
		}
		return LEAST + held * 9 / 110;
	}

	real harm_of(real share) {
		return ((share < LEAST ? LEAST : share)) * DAMAGE;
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
	void backfire() { body->backfire(); }
};

// The script on a body.
template <typename Body> using rules = Charge<host<Body>>;

} // namespace charge
