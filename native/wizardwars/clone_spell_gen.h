// Made by lite-godot's tools/gdsub.py from src/shared/clone_spell.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The aeromancer's clone, as it is cast: the caster, running, turns an eighth of a turn to one side, and a likeness of them
// (clone.gd) goes on to the other, as fast, for a while. Metres and seconds.
#pragma once
#include <stdint.h>

namespace clone_spell {

template <typename Host> struct CloneSpell : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(3.0);
	static constexpr real MANA = Host::lit(15.0);
	static constexpr real MIN_SPEED = Host::lit(5.0); // 200 GS * 0.025
	static constexpr real TURNS = Host::lit(45.0); // degrees, to the left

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
};

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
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
};

// The script on a body.
template <typename Body> using rules = CloneSpell<host<Body>>;

} // namespace clone_spell
