// Made by lite-godot's tools/gdsub.py from src/shared/burst.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The spells that go off at once where the caster aims: flame lick and updraft. Metres and seconds.
#pragma once
#include <stdint.h>

namespace burst {

enum Kind : uint8_t {
	FLAME = 0,
	UPDRAFT = 1,
};
constexpr int Kind_size = 2;
constexpr const char * Kind_names[] = { "FLAME", "UPDRAFT" };

template <typename Host> struct Burst : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real REACH = Host::lit(205.0); // 8192 GS * 0.025
	static constexpr real RADIUS = Host::lit(3.2); // 128 GS * 0.025
	static constexpr real FLAME_DAMAGE = Host::lit(15.0);
	static constexpr real FLAME_COOLDOWN = Host::lit(0.5);
	static constexpr real FLAME_MANA = Host::lit(5.0);
	static constexpr real UPDRAFT_DAMAGE = Host::lit(5.0);
	static constexpr real UPDRAFT_SPEED = Host::lit(20.0); // 800 GS * 0.025
	static constexpr real UPDRAFT_LIFT = Host::lit(1.0); // as much up as away: it launches rather than shoves
	static constexpr real UPDRAFT_COOLDOWN = Host::lit(0.8);
	static constexpr real UPDRAFT_MANA = Host::lit(5.0);

	void cast(Kind kind) {
		this->land(REACH);
		switch (kind) {
		case Kind::FLAME: {
			this->hurt_near(FLAME_DAMAGE, RADIUS);
			break;
		}
		case Kind::UPDRAFT: {
			this->hurt_near(UPDRAFT_DAMAGE, RADIUS);
			this->lift(UPDRAFT_SPEED, UPDRAFT_LIFT, RADIUS);
			break;
		}
		default:
			break;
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
	void land(real reach) { body->land(reach); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
	void lift(real speed, real up, real radius) { body->lift(speed, up, radius); }
};

// The script on a body.
template <typename Body> using rules = Burst<host<Body>>;

} // namespace burst
