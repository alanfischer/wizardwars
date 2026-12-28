// Made by lite-godot's tools/gdsub.py from src/brains/goal_brain.gd, whose host is src/brains/goal_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A goal, info_tfgoal or i_t_g: who can set it off, when it does what it is for, and when it is back. A
// pickup is one. One copy for every build: Godot runs this (src/entities/info_tfgoal.gd), and the native
// builds its C++ (native/wizardwars/goal_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace goal {

enum GoalState : uint8_t {
	INACTIVE = 0,
	ACTIVE = 1,
	REMOVED = 2,
};
constexpr int GoalState_size = 3;
constexpr const char * GoalState_names[] = { "INACTIVE", "ACTIVE", "REMOVED" };

template <typename Host> struct GoalBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	GoalState state = GoalState::INACTIVE;
	int32_t team_no = 0; // whom it is for; 0, anyone
	bool by_touch = true; // walking into it sets it off
	real delay = Host::lit(0.0); // from being set off to doing what it is for
	real wait = Host::lit(0.0); // till it is back; below 0, never
	real rest = Host::lit(0.0); // from being set off to when it can be again
	bool pending = false; // set off, and hasn't done it yet
	real delay_left = Host::lit(0.0);
	bool resetting = false;
	real reset_left = Host::lit(0.0);
	real rest_left = Host::lit(0.0);

	// Whether it is for a wizard of side.
	bool is_for(int32_t side) {
		return team_no == 0 || side == team_no;
	}

	// Whether walking into it would set it off.
	bool touchable() {
		return by_touch && state == GoalState::INACTIVE;
	}

	// dt on.
	void think(real dt) {
		if (rest_left > Host::lit(0.0)) {
			rest_left -= dt;
		}
		if (pending) {
			delay_left -= dt;
			if (delay_left <= Host::lit(0.0)) {
				pending = false;
				arm_reset();
				this->give();
				this->set_open(false);
				return;
			}
		}
		if (resetting) {
			reset_left -= dt;
			if (reset_left <= Host::lit(0.0)) {
				resetting = false;
				// Only an ACTIVE goal resets. One whose own ops removed it (a flag pickup that removes its own group)
				// must stay REMOVED until something restores it, or this hands it straight back: a stand with no flag
				// model that still gives you the flag.
				if (state == GoalState::ACTIVE) {
					put_back();
				}
			}
		}
	}

	// Sets it off, by touch or by another goal; false if it can't be now.
	bool activate() {
		if (state == GoalState::ACTIVE || rest_left > Host::lit(0.0) || pending || !this->allowed()) {
			return false;
		}
		state = GoalState::ACTIVE;
		rest_left = rest;
		if (delay != Host::lit(0.0)) {
			pending = true;
			delay_left = delay;
		} else {
			arm_reset();
			this->give();
			this->set_shown(false); // C++: EF_NODRAW after activation
			this->set_open(false);
		}
		return true;
	}

	// GoldSrc reads a negative `wait` as "never reactivates": ww_december's flag pickups are wait -1 and rely on
	// their group restore, not a timer, to come back.
	void arm_reset() {
		resetting = wait >= Host::lit(0.0);
		reset_left = wait;
	}

	// There to be taken again.
	void put_back() {
		state = GoalState::INACTIVE;
		resetting = false;
		this->set_shown(true);
		this->set_open(true);
	}

	void remove() {
		state = GoalState::REMOVED;
		pending = false;
		resetting = false;
		this->set_shown(false);
		this->set_open(false);
	}
};

// The host, as src/brains/goal_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool allowed() { return body->allowed(); }
	void give() { body->give(); }
	void set_open(bool on) { body->set_open(on); }
	void set_shown(bool on) { body->set_shown(on); }
};

// The script on a body: GoalBrain<host<Body>>.
template <typename Body> using brain = GoalBrain<host<Body>>;

} // namespace goal
