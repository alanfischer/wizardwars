// Made by lite-godot's tools/gdsub.py from src/shared/sacrifice.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The sanomancer's Sacrifice, their own: each foe near is healed past their most, which cures what ails them too, blinded, and left
// with half; and the caster dies of it. Metres and seconds.
#pragma once
#include <stdint.h>

namespace sacrifice {

template <typename Host> struct Sacrifice : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(5.0);
	static constexpr real MANA = Host::lit(10.0);
	static constexpr real RADIUS = Host::lit(3.0);
	static constexpr real HEALS = Host::lit(300.0);

	void cast() {
		this->show_ring();
		for (int32_t i = 0, i_end = this->foes_near(RADIUS); i < i_end; ++i) {
			this->bless(i, HEALS);
			this->blind(i);
			this->wound(i, this->life_of(i) / 2);
		}
		this->perish();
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
	void show_ring() { body->show_ring(); }
	int32_t foes_near(real radius) { return body->foes_near(radius); }
	void bless(int32_t i, real health) { body->bless(i, health); }
	void blind(int32_t i) { body->blind(i); }
	real life_of(int32_t i) { return body->life_of(i); }
	void wound(int32_t i, real damage) { body->wound(i, damage); }
	void perish() { body->perish(); }
};

// The script on a body.
template <typename Body> using rules = Sacrifice<host<Body>>;

} // namespace sacrifice
