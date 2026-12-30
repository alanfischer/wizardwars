// Made by lite-godot's tools/gdsub.py from src/brains/pellets_brain.gd, whose host is src/brains/pellets_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The spells that are shotguns, thornblast and pebble blast: how many pellets, how far apart and how hard. One copy for every
// build: Godot runs this (src/weapons/pellet_weapon.gd), and the native builds its C++
// (native/wizardwars/pellets_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace pellets {

enum Kind : uint8_t {
	THORNS = 0,
	PEBBLES = 1,
};
constexpr int Kind_size = 2;
constexpr const char * Kind_names[] = { "THORNS", "PEBBLES" };

constexpr int32_t THORN_COUNT = 4;
constexpr int32_t PEBBLE_COUNT = 8;

template <typename Host> struct PelletsBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real THORN_DAMAGE = Host::lit(10.0);
	static constexpr real THORN_SPREAD = Host::lit(0.08); // to each side at most, a metre out: radians, near enough
	static constexpr real THORN_COOLDOWN = Host::lit(0.8);
	static constexpr real THORN_MANA = Host::lit(5.0);
	static constexpr real PEBBLE_DAMAGE = Host::lit(6.0);
	static constexpr real PEBBLE_SPREAD = Host::lit(0.1);
	static constexpr real PEBBLE_COOLDOWN = Host::lit(1.0);
	static constexpr real PEBBLE_MANA = Host::lit(10.0);
	static constexpr real REACH = Host::lit(51.2); // 2048 GS * 0.025
	static constexpr real SPLASH = Host::lit(0.8); // a pellet that hits a wall still hurts a body this near

	void cast(Kind kind) {
		bool thorns = kind == Kind::THORNS;
		real spread = (thorns ? THORN_SPREAD : PEBBLE_SPREAD);
		for (int32_t i = 0, i_end = (thorns ? THORN_COUNT : PEBBLE_COUNT); i < i_end; ++i) {
			real right = this->stray(spread);
			real up = this->stray(spread);
			if (!this->pellet(right, up, REACH, (thorns ? THORN_DAMAGE : PEBBLE_DAMAGE))) {
				this->splash(SPLASH, (thorns ? THORN_DAMAGE : PEBBLE_DAMAGE));
			}
		}
	}
};

// The host, as src/brains/pellets_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	real stray(real most) { return body->stray(most); }
	bool pellet(real right, real up, real reach, real damage) { return body->pellet(right, up, reach, damage); }
	void splash(real radius, real damage) { body->splash(radius, damage); }
};

// The script on a body: PelletsBrain<host<Body>>.
template <typename Body> using brain = PelletsBrain<host<Body>>;

} // namespace pellets
