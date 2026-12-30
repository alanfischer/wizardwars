// Made by lite-godot's tools/gdsub.py from src/shared/touch.gd, on src/shared/gate.gd, whose host is src/entities/entity_base.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A trigger_multiple or trigger_once: whose touch fires it, and when again. Seconds.
#pragma once
#include <stdint.h>

namespace touch {

constexpr int32_t ANY_SIDE = -1; // of someone no team gate asks about

template <typename Host> struct Touch : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real DEFAULT_WAIT = Host::lit(0.2); // CTriggerMultiple::Spawn rewrites an absent or zero wait to this

	int32_t team_no = 0; // the map's key: whom it is for; 0, anyone
	real wait = DEFAULT_WAIT; // from one firing to the next, for everyone alike
	bool once = false;
	bool fired = false;
	real rest_left = Host::lit(0.0);

	// --- src/shared/gate.gd's

	// Whether it is for a wizard of side_of.
	bool lets_in(int32_t side_of) {
		return team_no == 0 || side_of == ANY_SIDE || side_of == team_no;
	}

	// --- src/shared/touch.gd's

	void set_wait(real seconds) {
		wait = (seconds > Host::lit(0.0) ? seconds : DEFAULT_WAIT);
	}

	// Whether a touch would fire it, by anyone it is for. Asked every frame someone is inside, not once on the way
	// in (CBaseTrigger::MultiTouch): what it fires can refuse the visit, as ww_chasm's points do while they are
	// disarmed, and standing still has to try again.
	bool ready_again() {
		return rest_left <= Host::lit(0.0) && !(once && fired);
	}

	// dt on.
	void think(real dt) {
		if (rest_left > Host::lit(0.0)) {
			rest_left -= dt;
		}
	}

	// Someone of side is in it, or it was triggered itself. The team comes first, as in ActivateMultiTrigger: a touch
	// by the wrong one costs nothing. True if it fired.
	bool work(int32_t side_of) {
		if (!ready_again() || !lets_in(side_of)) {
			return false;
		}
		fired = true;
		rest_left = wait;
		this->fire();
		return true;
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
	void fire() { body->fire(); }
};

// The script on a body.
template <typename Body> using rules = Touch<host<Body>>;

} // namespace touch
