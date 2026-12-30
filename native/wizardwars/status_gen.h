// Made by lite-godot's tools/gdsub.py from src/brains/status_brain.gd, whose host is src/brains/status_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What fire, poison and frost leave behind on one wizard: how long, how hard, and when it is over. One copy for every build:
// Godot runs this (src/systems/status_logic.gd), and the native builds its C++ (native/wizardwars/status_gen.h, made by
// extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace status {

enum Status : uint8_t {
	NONE = 0,
	POISON = 1,
	BURNING = 2,
	FROSTED = 3,
};
constexpr int Status_size = 4;
constexpr const char * Status_names[] = { "NONE", "POISON", "BURNING", "FROSTED" };

template <typename Host> struct StatusBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real DOT_INTERVAL = Host::lit(0.5);
	static constexpr real DOT_DAMAGE = Host::lit(1.0); // each interval, of the burn and of the poison: 2 a second
	static constexpr real BURN_TIME = Host::lit(5.0);
	static constexpr real POISON_LEAVES = Host::lit(1.0); // it never kills: it is over with this much health left
	static constexpr real FROST_TIME = Host::lit(1.0); // a hit's, on top of what is left of the last
	static constexpr real FROST_MOST = Host::lit(4.0);
	static constexpr real FROST_GRIP = Host::lit(0.15); // of the ground's friction, and of what the feet can do on it

	bool poisoned = false; // till it is healed
	real burn_left = Host::lit(0.0);
	real frost_left = Host::lit(0.0);
	real dot_wait = Host::lit(0.0);

	// Each of these: true if it is new.
	bool poison() {
		bool fresh = !poisoned;
		poisoned = true;
		return fresh;
	}

	bool burn() {
		bool fresh = burn_left <= Host::lit(0.0);
		burn_left = BURN_TIME;
		return fresh;
	}

	bool frost(real seconds) {
		bool fresh = frost_left <= Host::lit(0.0);
		frost_left += seconds;
		if (frost_left > FROST_MOST) {
			frost_left = FROST_MOST;
		}
		return fresh;
	}

	bool has(int32_t status) {
		switch (status) {
		case Status::POISON: {
			return poisoned;
			break;
		}
		case Status::BURNING: {
			return burn_left > Host::lit(0.0);
			break;
		}
		case Status::FROSTED: {
			return frost_left > Host::lit(0.0);
			break;
		}
		default:
			break;
		}
		return false;
	}

	bool well() {
		return !poisoned && burn_left <= Host::lit(0.0) && frost_left <= Host::lit(0.0);
	}

	real grip() {
		return (frost_left > Host::lit(0.0) ? FROST_GRIP : Host::lit(1.0));
	}

	// Over, by something else's doing. True if there was any.
	bool clear(int32_t status) {
		if (!has(status)) {
			return false;
		}
		switch (status) {
		case Status::POISON: {
			poisoned = false;
			break;
		}
		case Status::BURNING: {
			burn_left = Host::lit(0.0);
			break;
		}
		case Status::FROSTED: {
			frost_left = Host::lit(0.0);
			break;
		}
		default:
			break;
		}
		return true;
	}

	// A heal's, or death's.
	void clear_all() {
		poisoned = false;
		burn_left = Host::lit(0.0);
		frost_left = Host::lit(0.0);
		dot_wait = Host::lit(0.0);
	}

	// dt on. rules: whether this is where it is decided, and not a client's own guess at its frost.
	void think(real dt, bool rules) {
		if (rules && burn_left > Host::lit(0.0)) {
			burn_left -= dt;
			if (burn_left <= Host::lit(0.0)) {
				burn_left = Host::lit(0.0);
				this->ended(Status::BURNING);
			}
		}
		if (frost_left > Host::lit(0.0)) {
			frost_left -= dt;
			if (frost_left <= Host::lit(0.0)) {
				frost_left = Host::lit(0.0);
				if (rules) {
					this->ended(Status::FROSTED);
				}
			}
		}
		if (!rules || (!poisoned && burn_left <= Host::lit(0.0))) {
			if (frost_left <= Host::lit(0.0)) {
				dot_wait = Host::lit(0.0);
			}
			return;
		}
		dot_wait += dt;
		if (dot_wait < DOT_INTERVAL) {
			return;
		}
		dot_wait -= DOT_INTERVAL;
		if (burn_left > Host::lit(0.0)) {
			this->hurt(DOT_DAMAGE);
		}
		if (!poisoned || !this->living()) {
			return;
		}
		real spare = this->life() - POISON_LEAVES;
		if (spare > DOT_DAMAGE) {
			this->hurt(DOT_DAMAGE);
			return;
		}
		if (spare > Host::lit(0.0)) {
			this->hurt(spare);
		}
		poisoned = false;
		this->ended(Status::POISON);
	}
};

// The host, as src/brains/status_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	void hurt(real damage) { body->hurt(damage); }
	real life() { return body->life(); }
	bool living() { return body->living(); }
	void ended(int32_t status) { body->ended(status); }
};

// The script on a body: StatusBrain<host<Body>>.
template <typename Body> using brain = StatusBrain<host<Body>>;

} // namespace status
