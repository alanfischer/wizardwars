// Made by lite-godot's tools/gdsub.py from src/brains/burst_brain.gd, whose host is src/brains/burst_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The spells that go off at once in one place: flame lick and updraft where the caster aims, force blast round the caster. One
// copy for every build: Godot runs this (src/weapons/flamelick_weapon.gd, updraft_weapon.gd, forceblast_weapon.gd), and the
// native builds its C++ (native/wizardwars/burst_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace burst {

enum Kind : uint8_t {
	FLAME = 0,
	UPDRAFT = 1,
	FORCE = 2,
};
constexpr int Kind_size = 3;
constexpr const char * Kind_names[] = { "FLAME", "UPDRAFT", "FORCE" };

template <typename Host> struct BurstBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real REACH = Host::lit(205.0); // 8192 GS * 0.025
	static constexpr real RADIUS = Host::lit(3.2); // 128 GS * 0.025
	static constexpr real FLAME_DAMAGE = Host::lit(15.0);
	static constexpr real FLAME_COOLDOWN = Host::lit(0.5);
	static constexpr real FLAME_MANA = Host::lit(5.0);
	static constexpr real UPDRAFT_DAMAGE = Host::lit(5.0);
	static constexpr real UPDRAFT_SPEED = Host::lit(20.0); // 800 GS * 0.025
	static constexpr real UPDRAFT_COOLDOWN = Host::lit(0.8);
	static constexpr real UPDRAFT_MANA = Host::lit(5.0);
	static constexpr real FORCE_DAMAGE = Host::lit(5.0);
	static constexpr real FORCE_RADIUS = Host::lit(12.8);
	static constexpr real FORCE_SPEED = Host::lit(50.0);
	static constexpr real FORCE_KICK = Host::lit(6.0);
	static constexpr real FORCE_COOLDOWN = Host::lit(1.5);
	static constexpr real FORCE_MANA = Host::lit(5.0);

	void cast(Kind kind) {
		switch (kind) {
		case Kind::FLAME: {
			this->land(REACH);
			this->hurt_near(FLAME_DAMAGE, RADIUS);
			break;
		}
		case Kind::UPDRAFT: {
			this->land(REACH);
			this->hurt_near(UPDRAFT_DAMAGE, RADIUS);
			this->lift(UPDRAFT_SPEED, RADIUS);
			break;
		}
		case Kind::FORCE: {
			this->kick(FORCE_KICK);
			this->blow(FORCE_SPEED, FORCE_RADIUS, FORCE_DAMAGE);
			break;
		}
		default:
			break;
		}
	}
};

// The host, as src/brains/burst_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void land(real reach) { body->land(reach); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
	void lift(real speed, real radius) { body->lift(speed, radius); }
	void kick(real speed) { body->kick(speed); }
	void blow(real speed, real radius, real damage) { body->blow(speed, radius, damage); }
};

// The script on a body: BurstBrain<host<Body>>.
template <typename Body> using brain = BurstBrain<host<Body>>;

} // namespace burst
