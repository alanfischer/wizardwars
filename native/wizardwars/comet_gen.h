// Made by lite-godot's tools/gdsub.py from src/shared/comet.gd, whose host is src/projectiles/projectile.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What a comet is, a spawn guard's (trigger_comet), the archmage's or a combo's: its numbers, when it bursts and what that
// does. Metres and seconds.
#pragma once
#include <stdint.h>

namespace comet {

template <typename Host> struct Comet : Host {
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

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool fly(real dt) { return body->fly(dt); }
	void gone() { body->gone(); }
	bool hunted_dead() { return body->hunted_dead(); }
	real distance() { return body->distance(); }
	void show_burst() { body->show_burst(); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
};

// The script on a body.
template <typename Body> using rules = Comet<host<Body>>;

} // namespace comet
