// Made by lite-godot's tools/gdsub.py from src/shared/casting.gd, whose host is src/shared/shot.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// Casting: what a spell asks of a wizard's mana, and takes. One that lasts for as long as it is held, the rays, Levitate and
// Invisibility, is paid for once, as it begins, and then drinks a little all the while, till there is none. Seconds.
#pragma once
#include <stdint.h>

namespace casting {

enum Shot : uint8_t {
	FIRED = 0,
	REFUSED = 1,
	DENIED = 2,
	WARNED = 3,
};
constexpr int Shot_size = 4;
constexpr const char * Shot_names[] = { "FIRED", "REFUSED", "DENIED", "WARNED" };

template <typename Host> struct Casting : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(0.1); // of Levitate and Invisibility: at once, all but
	static constexpr real LEVITATE_MANA = Host::lit(5.0);
	static constexpr real LEVITATE_DRAIN = Host::lit(2.0); // a second
	static constexpr real LEVITATE_GRAVITY = Host::lit(0.1); // of the whole
	static constexpr real LEVITATE_LIFT = Host::lit(5.0); // metres a second up, as it begins
	static constexpr real INVISIBILITY_MANA = Host::lit(8.0);
	static constexpr real INVISIBILITY_DRAIN = Host::lit(2.5);

	bool paid = false;

	// Casts what the wizard holds, if they have the mana for it and it can be cast.
	int32_t cast() {
		if (!affords()) {
			return Shot::DENIED;
		}
		if (!this->ready()) {
			return Shot::WARNED;
		}
		real drinks = this->drain(); // the cast may leave them holding something else
		if (!this->perform()) {
			return Shot::REFUSED;
		}
		real cost = price(this->spent(), drinks);
		if (cost > Host::lit(0.0)) {
			this->spend(cost);
		}
		if (drinks > Host::lit(0.0)) {
			paid = true;
		}
		return Shot::FIRED;
	}

	bool affords() {
		return this->mana_left() >= price(this->asks(), this->drain());
	}

	// What is left to pay of a cost. drinks: what the spell drinks a second, 0 for one that isn't held.
	real price(real cost, real drinks) {
		return (paid && drinks > Host::lit(0.0) ? Host::lit(0.0) : cost);
	}

	void let_go() {
		paid = false;
	}

	void think(real dt, real drinks) {
		if (!paid) {
			return;
		}
		this->drink(drinks, dt);
		if (this->mana_left() <= Host::lit(0.0)) {
			paid = false;
			this->ran_dry();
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
	real mana_left() { return body->mana_left(); }
	real asks() { return body->asks(); }
	real drain() { return body->drain(); }
	bool ready() { return body->ready(); }
	bool perform() { return body->perform(); }
	real spent() { return body->spent(); }
	void spend(real amount) { body->spend(amount); }
	void drink(real rate, real dt) { body->drink(rate, dt); }
	void ran_dry() { body->ran_dry(); }
};

// The script on a body.
template <typename Body> using rules = Casting<host<Body>>;

} // namespace casting
