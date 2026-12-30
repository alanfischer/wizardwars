// Made by lite-godot's tools/gdsub.py from src/brains/rite_brain.gd, whose host is src/brains/rite_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The spells about a death: the sanomancer's Sacrifice, their own, and the necromancer's Grimfeast, on a body. One copy for every
// build: Godot runs this (src/weapons/sacrifice_weapon.gd, grimfeast_weapon.gd), and the native builds its C++
// (native/wizardwars/rite_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace rite {

enum Kind : uint8_t {
	SACRIFICE = 0,
	GRIMFEAST = 1,
};
constexpr int Kind_size = 2;
constexpr const char * Kind_names[] = { "SACRIFICE", "GRIMFEAST" };

template <typename Host> struct RiteBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real SACRIFICE_COOLDOWN = Host::lit(5.0);
	static constexpr real SACRIFICE_MANA = Host::lit(10.0);
	static constexpr real SACRIFICE_RADIUS = Host::lit(3.0);
	static constexpr real SACRIFICE_HEALS = Host::lit(300.0);
	static constexpr real GRIMFEAST_COOLDOWN = Host::lit(3.0);
	static constexpr real GRIMFEAST_MANA = Host::lit(25.0);
	static constexpr real GRIMFEAST_RADIUS = Host::lit(2.0);
	static constexpr real BURSTS_OVER = Host::lit(30.0); // a killing blow harder than this leaves no body (CBaseEntity::TakeDamage's gib rule)

	void cast(Kind kind) {
		switch (kind) {
		case Kind::SACRIFICE: {
			// Each foe near is healed past their most, which cures what ails them too, blinded, and left with half.
			this->show_ring();
			for (int32_t i = 0, i_end = this->foes_near(SACRIFICE_RADIUS); i < i_end; ++i) {
				this->bless(i, SACRIFICE_HEALS);
				this->blind(i);
				this->wound(i, this->life_of(i) / 2);
			}
			this->perish();
			break;
		}
		case Kind::GRIMFEAST: {
			if (this->eat(GRIMFEAST_RADIUS)) {
				this->feast();
			}
			break;
		}
		default:
			break;
		}
	}
};

// The host, as src/brains/rite_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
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
	bool eat(real radius) { return body->eat(radius); }
	void feast() { body->feast(); }
};

// The script on a body: RiteBrain<host<Body>>.
template <typename Body> using brain = RiteBrain<host<Body>>;

} // namespace rite
