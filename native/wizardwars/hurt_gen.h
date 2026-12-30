// Made by lite-godot's tools/gdsub.py from src/brains/hurt_brain.gd, whose host is src/brains/hurt_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A trigger_hurt: whom it hurts, and when. One copy for every build: Godot runs this
// (src/entities/trigger_hurt.gd), and the native builds its C++ (native/wizardwars/hurt_gen.h, made by
// extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace hurt {

constexpr int32_t NO_SIDE = -1; // of what has no team: it is hurt whoever it is for

template <typename Host> struct HurtBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	bool on = true;
	int32_t team_no = 0; // whom it hurts; 0, everyone
	real delay = Host::lit(0.5); // from one time to the next
	real left = Host::lit(0.0); // till the next
	bool occupied = false; // someone was inside at the last, or has come in since: else there is nothing to do
	bool fired = false;

	bool hurts(int32_t side_of) {
		return on && (team_no == 0 || side_of == NO_SIDE || side_of == team_no);
	}

	// who has just come in: hurt at once.
	void enter(int32_t who) {
		if (!on) {
			return;
		}
		occupied = true;
		if (this->alive(who) && hurts(this->side(who))) {
			this->harm(who, true);
			left = delay; // so that it isn't again right after
		}
	}

	// The last of them has gone.
	void empty() {
		fired = false;
	}

	// dt on.
	void think(real dt) {
		if (!on || !occupied) {
			return;
		}
		left -= dt;
		if (left > Host::lit(0.0)) {
			return;
		}
		left = delay;
		occupied = false;
		bool hit = false;
		int32_t many = this->inside();
		for (int32_t i = 0, i_end = many; i < i_end; ++i) {
			occupied = true;
			if (this->alive(i) && hurts(this->side(i)) && this->harm(i, false)) {
				hit = true;
			}
		}
		if (hit && !fired) {
			fired = true;
			this->fire();
		}
	}

	// Turned on or off by its trigger.
	void toggle() {
		on = !on;
		occupied = on; // there may be: the next think looks
	}
};

// The host, as src/brains/hurt_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t inside() { return body->inside(); }
	bool alive(int32_t who) { return body->alive(who); }
	int32_t side(int32_t who) { return body->side(who); }
	bool harm(int32_t who, bool entering) { return body->harm(who, entering); }
	void fire() { body->fire(); }
};

// The script on a body: HurtBrain<host<Body>>.
template <typename Body> using brain = HurtBrain<host<Body>>;

} // namespace hurt
