// Made by lite-godot's tools/gdsub.py from src/brains/trigger_brain.gd, whose host is src/brains/trigger_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The trigger: when a weapon fires, from the buttons held and the time that passed. One copy for
// every build: Godot runs this (FireControl extends it), and the native builds its C++
// (native/wizardwars/trigger_gen.h, made by extern/lite-godot/tools/gdsub.py).
#pragma once
#include <stdint.h>

namespace trigger {

enum Shot : uint8_t {
	FIRED = 0,
	REFUSED = 1,
	DENIED = 2,
	WARNED = 3,
};
constexpr int Shot_size = 4;
constexpr const char * Shot_names[] = { "FIRED", "REFUSED", "DENIED", "WARNED" };

template <typename Host> struct TriggerBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	bool fire_down = false; // the buttons, as think() last had them
	bool alt_down = false;
	int32_t cooldown_ms = 0;
	bool auto_firing = false;
	bool charging = false;
	// The server makes a secondary wait out the cooldown as well, so a client can't spam a secondary
	// with authoritative effects (clone). The shooter's view doesn't: a zoom toggle mid-cooldown works.
	bool secondary_waits = false;

	// ms on, with these buttons held.
	void think(bool fire, bool alt, int32_t ms) {
		bool fire_was = fire_down;
		bool alt_was = alt_down;
		fire_down = fire;
		alt_down = alt;
		cooldown_ms -= ms;
		if (cooldown_ms < 0) {
			cooldown_ms = 0;
		}
		if (!this->armed()) {
			return;
		}
		if (fire && !fire_was) {
			if (this->charges()) {
				charging = cooldown_ms == 0 && this->charge_up();
			} else {
				auto_firing = this->repeats();
				try_shot(false, Host::lit(0.0), false);
			}
		} else if (fire && auto_firing) {
			try_shot(false, Host::lit(0.0), false);
		} else if (fire_was && !fire) {
			if (auto_firing) {
				let_go();
			} else if (charging) {
				charging = false;
				real charge = this->charge_down();
				if (charge >= Host::lit(0.0)) {
					try_shot(false, charge, true);
				}
			}
		}
		if (alt && !alt_was) {
			try_shot(true, Host::lit(0.0), false);
		}
	}

	// Ends what the trigger was doing. A button still down has to come up and go down again.
	void reset() {
		cooldown_ms = 0;
		auto_firing = false;
		charging = false;
	}

	// As reset(), for a shooter whose commands stop (death): a button down in the first command after
	// counts as a fresh press, on both ends.
	void clear() {
		reset();
		fire_down = false;
		alt_down = false;
	}

	// A repeating weapon's hold ends: out of mana, a warning, or the button let go.
	void let_go() {
		if (auto_firing) {
			auto_firing = false;
			this->hold_over();
		}
	}

	void try_shot(bool secondary, real charge, bool released) {
		if (cooldown_ms > 0 && !released && (secondary_waits || !secondary)) {
			return;
		}
		switch (this->pull(secondary, charge)) {
		case Shot::FIRED: {
			cooldown_ms = this->rest_ms();
			break;
		}
		case Shot::DENIED: {
			let_go();
			break;
		}
		case Shot::WARNED: {
			cooldown_ms = 0;
			let_go();
			break;
		}
		default:
			break;
		}
	}
};

// The host, as src/brains/trigger_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool armed() { return body->armed(); }
	bool charges() { return body->charges(); }
	bool repeats() { return body->repeats(); }
	int32_t rest_ms() { return body->rest_ms(); }
	int32_t pull(bool secondary, real charge) { return body->pull(secondary, charge); }
	bool charge_up() { return body->charge_up(); }
	real charge_down() { return body->charge_down(); }
	void hold_over() { body->hold_over(); }
};

// The script on a body: TriggerBrain<host<Body>>.
template <typename Body> using brain = TriggerBrain<host<Body>>;

} // namespace trigger
