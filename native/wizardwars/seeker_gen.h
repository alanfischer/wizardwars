// Made by lite-godot's tools/gdsub.py from src/brains/seeker_brain.gd, whose host is src/brains/seeker_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The spells that fly after someone: the necromancer's skull, which goes off, and the geomancer's bird, which strikes and leaves.
// Their numbers, how long they fly and what becomes of them; how they find someone is homing_brain.gd's. One copy for every
// build: Godot runs this (src/projectiles/skull.gd, bird.gd), and the native builds its C++ (native/wizardwars/seeker_gen.h, made
// by extern/lite-godot/tools/gdsub.py). Metres, seconds and degrees.
#pragma once
#include <stdint.h>

namespace seeker {

enum Kind : uint8_t {
	SKULL = 0,
	BIRD = 1,
};
constexpr int Kind_size = 2;
constexpr const char * Kind_names[] = { "SKULL", "BIRD" };

enum Met : uint8_t {
	NOTHING = 0,
	MAP = 1,
	SOMEONE = 2,
};
constexpr int Met_size = 3;
constexpr const char * Met_names[] = { "NOTHING", "MAP", "SOMEONE" };

template <typename Host> struct SeekerBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real SKULL_COOLDOWN = Host::lit(1.3);
	static constexpr real SKULL_MANA = Host::lit(5.0);
	static constexpr real SKULL_SPEED = Host::lit(10.0); // 400 GS * 0.025
	static constexpr real SKULL_TURNS = Host::lit(360.0);
	static constexpr real SKULL_SEES = Host::lit(12.5); // 500 GS * 0.025
	static constexpr real SKULL_LOOKS = Host::lit(0.1);
	static constexpr real SKULL_LIFE = Host::lit(1.0); // with nobody to go for
	static constexpr real SKULL_HUNTS = Host::lit(5.0); // from when it finds someone
	static constexpr real SKULL_DAMAGE = Host::lit(15.0);
	static constexpr real SKULL_RADIUS = Host::lit(1.6); // 64 GS * 0.025
	static constexpr real BIRD_COOLDOWN = Host::lit(1.5);
	static constexpr real BIRD_MANA = Host::lit(5.0);
	static constexpr real BIRD_SPEED = Host::lit(12.5); // 500 GS * 0.025
	static constexpr real BIRD_TURNS = Host::lit(150.0);
	static constexpr real BIRD_SEES = Host::lit(12.8); // 512 GS * 0.025
	static constexpr real BIRD_LOOKS = Host::lit(0.2);
	static constexpr real BIRD_LIFE = Host::lit(2.0); // with nobody to go for
	static constexpr real BIRD_HUNTS = Host::lit(7.0); // from its birth, if it has found someone
	static constexpr real BIRD_DAMAGE = Host::lit(20.0);
	static constexpr real BIRD_CLIMBS = Host::lit(17.5); // its speed as it leaves: 1.4 times as fast
	static constexpr real BIRD_CLIMB_TURNS = Host::lit(120.0); // toward straight up
	static constexpr real BIRD_LEAVES = Host::lit(1.6); // seconds that takes, fading
	static constexpr real GIRTH = Host::lit(0.8); // this near its path is hit

	Kind kind = Kind::SKULL;
	bool flying = true;
	bool leaving = false;
	real age = Host::lit(0.0);
	real life = SKULL_LIFE;

	void begin(Kind what) {
		kind = what;
		life = (kind == Kind::SKULL ? SKULL_LIFE : BIRD_LIFE);
	}

	real speed() {
		if (kind == Kind::SKULL) {
			return SKULL_SPEED;
		}
		return (leaving ? BIRD_CLIMBS : BIRD_SPEED);
	}

	// What its homing_brain.gd goes by: how far it finds someone, how fast it turns to them, a second, and how often it looks.
	real sees() {
		return (kind == Kind::SKULL ? SKULL_SEES : BIRD_SEES);
	}

	real turns() {
		return (kind == Kind::SKULL ? SKULL_TURNS : BIRD_TURNS);
	}

	real looks_every() {
		return (kind == Kind::SKULL ? SKULL_LOOKS : BIRD_LOOKS);
	}

	// It has found someone (homing_brain.gd).
	void found() {
		life = (kind == Kind::SKULL ? age + SKULL_HUNTS : BIRD_HUNTS);
	}

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (age >= life) {
			if (leaving) {
				flying = false;
				this->gone();
				return;
			}
			if (kind == Kind::SKULL) { // it never got to anyone: it runs out of flight, it doesn't go off
				flying = false;
				this->drop(false);
				return;
			}
			leave();
		}
		if (leaving) {
			this->climb(BIRD_CLIMB_TURNS, dt);
			return;
		}
		this->steer(dt);
		switch (this->fly(dt)) {
		case Met::MAP: { // a wall is no target: it falls dead
			flying = false;
			this->drop(true);
			break;
		}
		case Met::SOMEONE: {
			if (kind == Kind::SKULL) {
				burst();
			} else {
				this->strike(BIRD_DAMAGE);
				leave();
			}
			break;
		}
		default:
			break;
		}
	}

	// A skull's end.
	void burst() {
		if (!flying) {
			return;
		}
		flying = false;
		this->show_burst();
		this->hurt_near(SKULL_DAMAGE, SKULL_RADIUS);
		this->gone();
	}

	// A bird is done, for having struck or for want of anyone: it climbs away. From now on it touches nothing and nothing it.
	void leave() {
		if (leaving || !flying) {
			return;
		}
		leaving = true;
		life = age + BIRD_LEAVES;
		this->show_leaving(BIRD_LEAVES);
	}
};

// The host, as src/brains/seeker_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void steer(real dt) { body->steer(dt); }
	int32_t fly(real dt) { return body->fly(dt); }
	void strike(real damage) { body->strike(damage); }
	void show_burst() { body->show_burst(); }
	void hurt_near(real damage, real radius) { body->hurt_near(damage, radius); }
	void drop(bool struck) { body->drop(struck); }
	void show_leaving(real seconds) { body->show_leaving(seconds); }
	void climb(real degrees, real dt) { body->climb(degrees, dt); }
	void gone() { body->gone(); }
};

// The script on a body: SeekerBrain<host<Body>>.
template <typename Body> using brain = SeekerBrain<host<Body>>;

} // namespace seeker
