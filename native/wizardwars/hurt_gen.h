// Made by lite-godot's tools/gdsub.py from src/shared/hurt.gd, on src/shared/gate.gd, whose host is src/entities/entity_base.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A trigger_hurt: whom it hurts, and when. Seconds.
#pragma once
#include <stdint.h>

namespace hurt {

constexpr int32_t ANY_SIDE = -1; // of someone no team gate asks about
constexpr int32_t SF_START_OFF = 1; // of the map's spawnflags

template <typename Host> struct Hurt : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real DEFAULT_DAMAGE = Host::lit(10.0);
	static constexpr real DEFAULT_DELAY = Host::lit(0.5);

	int32_t team_no = 0; // the map's key: whom it is for; 0, anyone
	bool on = true;
	real delay = DEFAULT_DELAY; // from one time to the next
	real left = Host::lit(0.0); // till the next
	bool occupied = false; // someone was inside at the last, or has come in since: else there is nothing to do
	bool fired = false;

	// --- src/shared/gate.gd's

	// Whether it is for a wizard of side_of.
	bool lets_in(int32_t side_of) {
		return team_no == 0 || side_of == ANY_SIDE || side_of == team_no;
	}

	// --- src/shared/hurt.gd's

	void set_delay(real seconds) {
		delay = (seconds > Host::lit(0.0) ? seconds : DEFAULT_DELAY);
	}

	bool hurts(int32_t side_of) {
		return on && lets_in(side_of);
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

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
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

// The script on a body.
template <typename Body> using rules = Hurt<host<Body>>;

} // namespace hurt
