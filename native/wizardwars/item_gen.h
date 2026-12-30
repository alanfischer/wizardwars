// Made by lite-godot's tools/gdsub.py from src/shared/item.gd, on src/shared/set_off.gd, whose host is src/entities/tf_goal_base.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// Something of the map's that is carried, item_tfgoal: a flag, a key, a ball. Who can take it, and how it goes home. Seconds.
#pragma once
#include <stdint.h>

namespace item {

enum GoalState : uint8_t {
	INACTIVE = 0,
	ACTIVE = 1,
	REMOVED = 2,
};
constexpr int GoalState_size = 3;
constexpr const char * GoalState_names[] = { "INACTIVE", "ACTIVE", "REMOVED" };

template <typename Host> struct Item : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real NO_TOUCH = Host::lit(1.5); // from being dropped to when it can be taken again

	bool by_touch = true; // the map's: walking into it sets it off
	bool pending = false; // set off, and hasn't done it yet
	bool resetting = false;
	real delay_left = Host::lit(0.0);
	real reset_left = Host::lit(0.0);
	real rest_left = Host::lit(0.0);
	bool fixed = false; // a brush: it does what it is for where it is, and isn't carried
	real pause = Host::lit(0.0); // from being dropped to going home
	bool home_when_dropped = false; // at once
	bool remove_after_pause = false; // taken away then, rather than sent home
	bool home_after_pause = false; // and sent home after all
	bool home_when_removed = false; // whatever takes it away
	bool held = false;
	bool moved = false; // not where it started
	real untouched_left = Host::lit(0.0);
	bool lying = false; // dropped, till pause is over
	real lie_left = Host::lit(0.0);
	bool going_home = false; // the next time it thinks
	bool quietly = false;

	// --- src/shared/set_off.gd's

	// Sets it off, by touch or by another goal; false if it can't be now.
	bool activate() {
		if (this->goal_state == GoalState::ACTIVE || rest_left > Host::lit(0.0) || pending || !this->allowed()) {
			return false;
		}
		this->goal_state = GoalState::ACTIVE;
		rest_left = this->rest;
		if (this->delay != Host::lit(0.0)) {
			pending = true;
			delay_left = this->delay;
		} else {
			set_off();
		}
		return true;
	}

	// --- src/shared/item.gd's

	// Whether walking into it would take it.
	bool touchable() {
		return by_touch && this->goal_state == GoalState::INACTIVE && untouched_left <= Host::lit(0.0);
	}

	// dt on.
	void think(real dt) {
		if (rest_left > Host::lit(0.0)) {
			rest_left -= dt;
		}
		if (untouched_left > Host::lit(0.0)) {
			untouched_left -= dt;
		}
		if (resetting) {
			reset_left -= dt;
			if (reset_left <= Host::lit(0.0)) {
				resetting = false;
				if (this->goal_state == GoalState::ACTIVE) { // one its own ops removed stays so till something restores it
					put_back();
				}
			}
		}
		if (pending) {
			delay_left -= dt;
			if (delay_left <= Host::lit(0.0)) {
				pending = false;
				if (this->there()) {
					set_off();
				} else {
					this->goal_state = GoalState::INACTIVE; // whoever it was has gone
				}
			}
		}
		if (going_home) {
			go_home(quietly);
		}
		if (lying) {
			lie_left -= dt;
			if (lie_left <= Host::lit(0.0)) {
				lying = false;
				if (remove_after_pause) {
					remove(false);
					if (home_after_pause) {
						go_home(false);
					}
				} else {
					go_home(false);
				}
			}
		}
	}

	void set_off() {
		if (fixed) {
			resetting = this->wait > Host::lit(0.0);
			reset_left = this->wait;
			this->give();
			this->set_open(false);
			return;
		}
		this->give();
		if (this->there()) { // else the map set it off with nobody to carry it
			this->goal_state = GoalState::ACTIVE;
			held = true;
			moved = true;
			lying = false;
			going_home = false;
			this->set_open(false);
			this->set_shown(true);
			this->attach();
		}
	}

	// Let go of, by whoever carried it dying or by the map: it lies where it is.
	void drop() {
		held = false;
		this->goal_state = GoalState::INACTIVE;
		lying = true;
		lie_left = (home_when_dropped ? Host::lit(0.0) : pause);
		untouched_left = NO_TOUCH;
		this->lay();
		this->set_open(true);
	}

	// Back where it started. quiet: nobody is told.
	void go_home(bool quiet) {
		let_go();
		moved = false;
		this->goal_state = GoalState::INACTIVE;
		lying = false;
		going_home = false;
		untouched_left = Host::lit(0.0);
		this->place_home();
		this->set_shown(true);
		this->set_open(true);
		this->came_home(quiet);
	}

	// There to be taken again, where it is.
	void put_back() {
		let_go();
		this->goal_state = GoalState::INACTIVE;
		this->set_shown(true);
		this->set_open(true);
	}

	// Taken away. by_wizard: by what one did, bringing it where it is wanted, say.
	void remove(bool by_wizard) {
		let_go();
		this->goal_state = GoalState::REMOVED;
		this->set_shown(false);
		this->set_open(false);
		this->gone();
		if (home_when_removed) {
			going_home = true;
			quietly = by_wizard;
		}
	}

	void restore() {
		if (held) {
			drop();
		}
		this->goal_state = GoalState::INACTIVE;
		this->set_shown(true);
		this->set_open(true);
	}

	void let_go() {
		if (held) {
			held = false;
			this->detach();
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
	GoalState goal_state = GoalState::INACTIVE;
	real delay = lit(0.0); // from being set off to doing what it is for
	real wait = lit(0.0); // till it is back; below 0, never (but for something carried, 0)
	real rest = lit(0.0); // from being set off to when it can be again

protected:
	bool allowed() { return body->allowed(); }
	void give() { body->give(); }
	void set_open(bool on) { body->set_open(on); }
	void set_shown(bool on) { body->set_shown(on); }
	bool there() { return body->there(); }
	void attach() { body->attach(); }
	void detach() { body->detach(); }
	void lay() { body->lay(); }
	void gone() { body->gone(); }
	void place_home() { body->place_home(); }
	void came_home(bool quiet) { body->came_home(quiet); }
};

// The script on a body.
template <typename Body> using rules = Item<host<Body>>;

} // namespace item
