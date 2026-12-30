// Made by lite-godot's tools/gdsub.py from src/brains/ray_brain.gd, whose host is src/brains/ray_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The spells that are a beam, there at once: the three rays, held on someone, and the lightning bolt. How far each goes and what
// it does to whom it meets. One copy for every build: Godot runs this (src/weapons/ray_weapon.gd), and the native builds its C++
// (native/wizardwars/ray_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace ray {

enum Kind : uint8_t {
	FREEZE = 0,
	LIFE = 1,
	DEATH = 2,
	LIGHTNING = 3,
};
constexpr int Kind_size = 4;
constexpr const char * Kind_names[] = { "FREEZE", "LIFE", "DEATH", "LIGHTNING" };

template <typename Host> struct RayBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(0.25); // of each of them
	static constexpr real REACH = Host::lit(12.5); // 500 GS * 0.025
	static constexpr real DRAIN = Host::lit(1.0); // mana a second, for as long as a ray is held
	static constexpr real FREEZE_DAMAGE = Host::lit(5.0);
	static constexpr real FREEZE_MANA = Host::lit(4.0);
	static constexpr real LIFE_DAMAGE = Host::lit(10.0);
	static constexpr real LIFE_MENDS = Host::lit(5.0); // a friend
	static constexpr real LIFE_MANA = Host::lit(2.0);
	static constexpr real DEATH_DAMAGE = Host::lit(10.0);
	static constexpr real DEATH_FEEDS = Host::lit(5.0); // its caster
	static constexpr real DEATH_MANA = Host::lit(2.0);
	static constexpr real LIGHTNING_REACH = Host::lit(205.0); // 8192 GS * 0.025
	static constexpr real LIGHTNING_DAMAGE = Host::lit(10.0);
	static constexpr real LIGHTNING_MANA = Host::lit(2.0);

	// A pulse of the beam has met someone: a friend of the caster's or not, and in the head or not.
	void land(Kind kind, bool friend_, bool head) {
		switch (kind) {
		case Kind::FREEZE: {
			this->strike(_twice(FREEZE_DAMAGE, head));
			break;
		}
		case Kind::LIFE: {
			if (friend_) {
				this->mend(LIFE_MENDS);
			} else {
				this->strike(_twice(LIFE_DAMAGE, head));
			}
			break;
		}
		case Kind::DEATH: {
			if (!friend_) {
				this->strike(_twice(DEATH_DAMAGE, head));
				this->feed(_twice(DEATH_FEEDS, head));
			}
			break;
		}
		case Kind::LIGHTNING: {
			this->strike(_twice(LIGHTNING_DAMAGE, head));
			break;
		}
		default:
			break;
		}
	}

	// GameConsts.HEADSHOT_MULT.
	real _twice(real amount, bool so) {
		return (so ? amount + amount : amount);
	}
};

// The host, as src/brains/ray_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void strike(real damage) { body->strike(damage); }
	void mend(real health) { body->mend(health); }
	void feed(real health) { body->feed(health); }
};

// The script on a body: RayBrain<host<Body>>.
template <typename Body> using brain = RayBrain<host<Body>>;

} // namespace ray
