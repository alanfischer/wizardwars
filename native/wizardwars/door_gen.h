// Made by lite-godot's tools/gdsub.py from src/shared/door.gd, on src/shared/gate.gd, whose host is src/entities/entity_base.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A door, or a button: when it opens, how long it waits, when it shuts, and what it does when someone is in its way. Metres and
// seconds.
#pragma once
#include <stdint.h>

namespace door {

enum State : uint8_t {
	AT_BOTTOM = 0,
	GOING_UP = 1,
	AT_TOP = 2,
	GOING_DOWN = 3,
};
constexpr int State_size = 4;
constexpr const char * State_names[] = { "AT_BOTTOM", "GOING_UP", "AT_TOP", "GOING_DOWN" };

constexpr int32_t ANY_SIDE = -1; // of someone no team gate asks about
constexpr int32_t SF_START_OPEN = 1;
constexpr int32_t SF_NO_AUTO_RETURN = 32;
constexpr int32_t SF_USE_ONLY = 256;

template <typename Host> struct Door : Host {
	using real = typename Host::real;
	using Host::Host;

	int32_t team_no = 0; // the map's key: whom it is for; 0, anyone
	State state = State::AT_BOTTOM;
	real wait = Host::lit(3.0); // at the top, till it shuts by itself; below 0, never
	real damage = Host::lit(0.0);
	bool named = false; // it has a targetname: something else opens it
	bool use_only = false;
	bool no_auto_return = false;
	bool always_returns = false; // a button: it comes back out after its wait, whatever no_auto_return says
	bool waiting = false;
	real wait_left = Host::lit(0.0);
	bool pending_flip = false; // a toggle that landed mid-move; applied once the door settles

	// --- src/shared/gate.gd's

	// Whether it is for a wizard of side_of.
	bool lets_in(int32_t side_of) {
		return team_no == 0 || side_of == ANY_SIDE || side_of == team_no;
	}

	// --- src/shared/door.gd's

	// Whether walking up to it opens it.
	bool opens_on_touch() {
		return !named && !use_only;
	}

	// dt on.
	void think(real dt) {
		if (!waiting) {
			return;
		}
		wait_left -= dt;
		if (wait_left <= Host::lit(0.0)) {
			waiting = false;
			if (state == State::AT_TOP) {
				close();
			}
		}
	}

	// Someone it lets in walked up to it or used it.
	void work() {
		if (state == State::AT_TOP && no_auto_return) {
			close();
		} else if (state == State::AT_BOTTOM) {
			open();
		}
	}

	// It was triggered. CBaseDoor::Use drops a toggle that lands mid-move, which is right for a player
	// leaning on +use but wrong for a mover whose position IS the parity of the toggles it was sent
	// (scripted: nobody can work it by hand). ww_monoliths' cap-point covers get one from each of two managers
	// in the same frame when a point is retaken the instant its lockout expires; swallowing one leaves
	// the cover inverted, raised over a point that is cappable, for the rest of the map. So the flip is
	// remembered, and applied on settling. Two mid-move toggles cancel, exactly as they would have.
	void toggle(bool scripted) {
		if (state == State::AT_BOTTOM) {
			open();
		} else if (state == State::AT_TOP && no_auto_return) {
			close();
		} else if (scripted) {
			pending_flip = !pending_flip;
		}
	}

	void open() {
		waiting = false;
		state = State::GOING_UP;
		this->rise();
	}

	void close() {
		waiting = false;
		state = State::GOING_DOWN;
		this->fall();
	}

	void hit_top() {
		state = State::AT_TOP;
		this->at_top();
		if (pending_flip) {
			pending_flip = false;
			close();
		} else if (wait >= Host::lit(0.0) && (always_returns || !no_auto_return)) {
			waiting = true;
			wait_left = wait;
		}
	}

	// GoldSrc's DoorHitBottom fires no target: being triggered again is up to whoever does it.
	void hit_bottom() {
		state = State::AT_BOTTOM;
		this->at_bottom();
		if (pending_flip) {
			pending_flip = false;
			open();
		}
	}

	// CBaseDoor::Blocked. Hurts whoever is in the way and turns back, with every other door of its targetname,
	// so that a gang stays in phase. With a wait below 0 it would never come back, so it stays a crusher.
	void blocked() {
		if (damage > Host::lit(0.0)) {
			this->hurt_blocker(damage);
		}
		if (wait < Host::lit(0.0)) {
			return;
		}
		reverse();
		this->reverse_gang();
	}

	void reverse() {
		if (state == State::GOING_DOWN) {
			open();
		} else {
			close();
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

protected:
	void rise() { body->rise(); }
	void fall() { body->fall(); }
	void at_top() { body->at_top(); }
	void at_bottom() { body->at_bottom(); }
	void hurt_blocker(real amount) { body->hurt_blocker(amount); }
	void reverse_gang() { body->reverse_gang(); }
};

// The script on a body.
template <typename Body> using rules = Door<host<Body>>;

} // namespace door
