// Made by lite-godot's tools/gdsub.py from src/brains/stone_brain.gd, whose host is src/brains/stone_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The geomancer's rolling stone: it falls, bounces and rolls, and hurts a foe by how fast it is as it hits them. One copy for
// every build: Godot runs this (src/projectiles/rolling_stone.gd), whose physics move it, and the native builds its C++
// (native/wizardwars/stone_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace stone {

template <typename Host> struct StoneBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(1.0);
	static constexpr real MANA = Host::lit(5.0);
	static constexpr real SPEED = Host::lit(17.5); // 700 GS * 0.025, as it is thrown
	static constexpr real GRAVITY = Host::lit(20.0);
	static constexpr real GIRTH = Host::lit(0.2); // its radius
	static constexpr real BOUNCE = Host::lit(0.75); // of its speed into what it hits, back off it
	static constexpr real DAMAGE = Host::lit(80.0); // at the speed it is thrown at, and less by as much as it is slower
	static constexpr real LEAST_BOUNCE = Host::lit(2.1875); // an eighth of that: slower, it isn't heard
	static constexpr real LIFETIME = Host::lit(2.0);
	static constexpr real FADE = Host::lit(0.6); // and then it fades

	bool flying = true;
	bool fading = false;
	real age = Host::lit(0.0);

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (fading) {
			if (age >= LIFETIME + FADE) {
				end();
			}
		} else if (age >= LIFETIME) {
			fading = true;
			this->show_fading(FADE);
		}
	}

	// It has come up against something, at impact: a foe, or anything else.
	void knock(real impact, bool foe) {
		if (!flying) {
			return;
		}
		if (impact > LEAST_BOUNCE) {
			this->show_bounce();
		}
		if (foe) {
			this->smash(DAMAGE, impact, SPEED);
			end();
		}
	}

	void end() {
		flying = false;
		this->gone();
	}
};

// The host, as src/brains/stone_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void show_bounce() { body->show_bounce(); }
	void smash(real whole, real impact, real full) { body->smash(whole, impact, full); }
	void show_fading(real seconds) { body->show_fading(seconds); }
	void gone() { body->gone(); }
};

// The script on a body: StoneBrain<host<Body>>.
template <typename Body> using brain = StoneBrain<host<Body>>;

} // namespace stone
