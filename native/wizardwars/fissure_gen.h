// Made by lite-godot's tools/gdsub.py from src/brains/fissure_brain.gd, whose host is src/brains/fissure_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The pyromancer's fissure: it opens before the caster, who can't move for a while, first long, then wide, and then goes off. One
// copy for every build: Godot runs this (src/weapons/fissure_weapon.gd, src/monsters/fissure.gd), and the native builds its C++
// (native/wizardwars/fissure_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace fissure {

enum Phase : uint8_t {
	LENGTHENS = 0,
	WIDENS = 1,
	OVER = 2,
};
constexpr int Phase_size = 3;
constexpr const char * Phase_names[] = { "LENGTHENS", "WIDENS", "OVER" };

template <typename Host> struct FissureBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(3.0);
	static constexpr real MANA = Host::lit(90.0);
	static constexpr real STOPS_FOR = Host::lit(3.0); // its caster
	static constexpr real BEFORE = Host::lit(1.5); // it opens this far along their aim, from their middle
	static constexpr real LENGTHENS_FOR = Host::lit(1.0);
	static constexpr real WIDENS_FOR = Host::lit(1.0);
	static constexpr real DAMAGE = Host::lit(500.0);
	static constexpr real RADIUS = Host::lit(3.0);

	Phase phase = Phase::LENGTHENS;
	real age = Host::lit(0.0); // in that

	void think(real dt) {
		age += dt;
		switch (phase) {
		case Phase::LENGTHENS: {
			if (age >= LENGTHENS_FOR) {
				phase = Phase::WIDENS;
				age -= LENGTHENS_FOR;
				this->show_widening();
			}
			break;
		}
		case Phase::WIDENS: {
			if (age >= WIDENS_FOR) {
				phase = Phase::OVER;
				this->go_off(DAMAGE, RADIUS);
			}
			break;
		}
		default:
			break;
		}
	}
};

// The host, as src/brains/fissure_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void show_widening() { body->show_widening(); }
	void go_off(real damage, real radius) { body->go_off(damage, radius); }
};

// The script on a body: FissureBrain<host<Body>>.
template <typename Body> using brain = FissureBrain<host<Body>>;

} // namespace fissure
