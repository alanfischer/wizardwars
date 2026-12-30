// Made by lite-godot's tools/gdsub.py from src/shared/fireball.gd, whose host is src/projectiles/projectile.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What a fireball is: its numbers, how long it flies and what its burst does. Metres and seconds.
#pragma once
#include <stdint.h>

namespace fireball {

template <typename Host> struct Fireball : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(1.7);
	static constexpr real MANA_COST = Host::lit(20.0);
	static constexpr real SPEED = Host::lit(18.0);
	static constexpr real LIFETIME = Host::lit(5.0);
	static constexpr real DAMAGE = Host::lit(40.0);
	static constexpr real RADIUS = Host::lit(4.0); // 128 of GoldSrc's units
	static constexpr real KNOCKBACK = Host::lit(12.0); // 480 GS u/s at the blast centre — enough to rocket jump

	bool flying = true;
	real age = Host::lit(0.0);

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (age >= LIFETIME || this->fly(dt)) {
			burst();
		}
	}

	// The caster is pushed too, so a fireball at your own feet launches you. Before the damage, or
	// the push skips whoever the blast kills and their body never feels it.
	void burst() {
		if (!flying) {
			return;
		}
		flying = false;
		this->show_burst();
		this->push_out(KNOCKBACK, RADIUS);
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
	void show_burst() { body->show_burst(); }
	void push_out(real pace, real radius) { body->push_out(pace, radius); }
	void hurt_near(real harm, real radius) { body->hurt_near(harm, radius); }
};

// The script on a body.
template <typename Body> using rules = Fireball<host<Body>>;

} // namespace fireball
