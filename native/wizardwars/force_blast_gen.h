// Made by lite-godot's tools/gdsub.py from src/shared/force_blast.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The force blast, which goes off round its caster. Metres and seconds.
#pragma once
#include <stdint.h>

namespace force_blast {

template <typename Host> struct ForceBlast : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real DAMAGE = Host::lit(5.0);
	static constexpr real RADIUS = Host::lit(12.8);
	static constexpr real SPEED = Host::lit(50.0);
	static constexpr real KICK = Host::lit(6.0);
	static constexpr real KICKS_FROM = Host::lit(0.1); // it does nothing to a caster who is going no faster than this
	static constexpr real COOLDOWN = Host::lit(1.5);
	static constexpr real MANA = Host::lit(5.0);

	void cast() {
		this->kick(KICK, KICKS_FROM);
		this->blow(SPEED, RADIUS, DAMAGE);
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
	void kick(real speed, real from) { body->kick(speed, from); }
	void blow(real speed, real radius, real damage) { body->blow(speed, radius, damage); }
};

// The script on a body.
template <typename Body> using rules = ForceBlast<host<Body>>;

} // namespace force_blast
