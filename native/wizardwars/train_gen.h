// Made by lite-godot's tools/gdsub.py from src/brains/train_brain.gd, whose host is src/brains/train_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A func_train: where it goes next along its corners, how fast, when it waits, and what setting it off does
// (GoldSrc's CFuncTrain). One copy for every build: Godot runs this (src/entities/func_train.gd), and the native
// builds its C++ (native/wizardwars/train_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace train {

enum Order : uint8_t {
	OFF = 0,
	ON = 1,
	TOGGLE = 2,
};
constexpr int Order_size = 3;
constexpr const char * Order_names[] = { "OFF", "ON", "TOGGLE" };

constexpr int32_t NOWHERE = -1; // of a corner: there is none

template <typename Host> struct TrainBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real HURT_EVERY = Host::lit(0.5);

	bool holding = false; // it waits to be set off
	real speed = Host::lit(0.0);
	real damage = Host::lit(0.0);
	int32_t corner = NOWHERE; // the one it is at, or is heading for
	bool rolling = false;
	bool cut_short = false; // stopped on its way to corner, so that is where it goes next
	bool waiting = false;
	real wait_left = Host::lit(0.0);
	real hurt_left = Host::lit(0.0); // till it hurts who is in its way again

	// Onto its first corner, as the map begins.
	void begin(int32_t first) {
		corner = first;
		if (first != NOWHERE) {
			this->put(first);
		}
	}

	// Off from there, if nothing has to set it off.
	void start() {
		if (corner != NOWHERE) {
			advance();
		}
	}

	// dt on.
	void think(real dt) {
		if (hurt_left > Host::lit(0.0)) {
			hurt_left -= dt;
		}
		if (!waiting) {
			return;
		}
		wait_left -= dt;
		if (wait_left <= Host::lit(0.0)) {
			advance();
		}
	}

	// CFuncTrain::Next: heads for the next corner. How fast is up to the one it leaves.
	void advance() {
		waiting = false;
		if (holding) {
			return;
		}
		int32_t to = (cut_short ? corner : this->after(corner));
		cut_short = false;
		if (to == NOWHERE) {
			return;
		}
		real leg = this->speed_from(corner);
		if (leg != Host::lit(0.0)) {
			speed = leg;
		}
		corner = to;
		if (this->teleports_to(to)) {
			this->put(to);
			arrive(false);
		} else {
			rolling = true;
			this->slide_to(to, speed);
		}
	}

	// CFuncTrain::Wait: it is at its corner, having slid there or not. It says so, then waits or goes on.
	void arrive(bool slid) {
		rolling = false;
		this->reached(corner);
		if (this->holds_at(corner) || holding) {
			holding = true;
			if (slid) {
				this->settle();
			}
			return;
		}
		real left = this->wait_at(corner);
		if (left <= Host::lit(0.0)) {
			advance();
			return;
		}
		if (slid) {
			this->settle();
		}
		waiting = true;
		wait_left = left;
	}

	// CFuncTrain::Use.
	void set_off(int32_t how) {
		bool go = holding;
		if (how == Order::ON) {
			go = true;
		} else if (how == Order::OFF) {
			go = false;
		}
		if (!go) {
			holding = true;
			waiting = false;
			if (rolling) {
				rolling = false;
				cut_short = true;
				this->halt();
				this->settle();
			}
		} else if (!rolling) {
			holding = false;
			advance();
		}
	}

	// Someone is in its way. It isn't a door: it never turns back.
	void blocked() {
		if (damage <= Host::lit(0.0) || hurt_left > Host::lit(0.0)) {
			return;
		}
		hurt_left = HURT_EVERY;
		this->hurt_blocker(damage);
	}
};

// The host, as src/brains/train_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t after(int32_t corner) { return body->after(corner); }
	real speed_from(int32_t corner) { return body->speed_from(corner); }
	real wait_at(int32_t corner) { return body->wait_at(corner); }
	bool holds_at(int32_t corner) { return body->holds_at(corner); }
	bool teleports_to(int32_t corner) { return body->teleports_to(corner); }
	void put(int32_t corner) { body->put(corner); }
	void slide_to(int32_t corner, real speed) { body->slide_to(corner, speed); }
	void halt() { body->halt(); }
	void settle() { body->settle(); }
	void reached(int32_t corner) { body->reached(corner); }
	void hurt_blocker(real damage) { body->hurt_blocker(damage); }
};

// The script on a body: TrainBrain<host<Body>>.
template <typename Body> using brain = TrainBrain<host<Body>>;

} // namespace train
