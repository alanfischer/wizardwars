// Made by lite-godot's tools/gdsub.py from src/brains/duel_bot_brain.gd, whose host is src/brains/duel_bot_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A simple bot for the native builds: a wizard who duels one foe, a spell from a distance and
// the staff up close, or the staff alone if its class has no spell. The game's own bots (src/bot/bot_brain.gd) know the maps
// and every spell; this one only goes at whoever it sees. In GDScript all the same, so that it can be tested against its
// C++ (native/wizardwars/duel_bot_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace duel_bot {

enum Hold : uint8_t {
	STAFF = 0,
	SPELL = 1,
};
constexpr int Hold_size = 2;
constexpr const char * Hold_names[] = { "STAFF", "SPELL" };

template <typename Host> struct DuelBotBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real SWING_FROM = Host::lit(1.4); // inside the staff's reach
	static constexpr real TOO_NEAR = Host::lit(5.0); // nearer, the burst of a spell that has one would catch the caster too: run in with the staff
	static constexpr real FAR = Host::lit(14.0); // further, or further than its spell is good for, it closes in as it casts
	static constexpr real SIDESTEP = Host::lit(1.25); // seconds one way before it may turn
	static constexpr real REACTION = Host::lit(0.75); // seconds in sight before it first casts
	static constexpr real PATIENCE = Host::lit(2.5); // seconds of running in with the staff before it casts even so: it can't get there
	static constexpr real NOTICES = Host::lit(2.0); // as near as this it sees even who has made themselves invisible
	static constexpr real LOST = Host::lit(1.5); // seconds out of sight before it feels its way round what is between

	int32_t side = 1;
	real step_left = Host::lit(0.0);
	real seen_for = Host::lit(0.0);
	real lost_for = Host::lit(0.0);
	real near_for = Host::lit(0.0); // near, but not yet in the staff's reach

	void think(real dt) {
		this->face(dt);
		step_left -= dt;
		if (step_left <= Host::lit(0.0)) {
			step_left = SIDESTEP;
			side = (this->roll(2) == 0 ? 1 : -1);
		}
		if ((this->foe_hidden() && this->foe_distance() > NOTICES) || !this->foe_seen()) {
			seen_for = Host::lit(0.0);
			lost_for += dt;
			this->hold(Hold::STAFF, false);
			this->go(1, (lost_for >= LOST ? side : 0));
			return;
		}
		seen_for += dt;
		lost_for = Host::lit(0.0);
		real gap = this->foe_distance();
		near_for = (gap > SWING_FROM && gap < TOO_NEAR ? near_for + dt : Host::lit(0.0));
		if (gap <= SWING_FROM) {
			this->hold(Hold::STAFF, this->faced());
			this->go(0, 0);
		} else if (!this->can_cast() || (this->bursts() && gap < TOO_NEAR && near_for < PATIENCE)) {
			this->hold(Hold::STAFF, false);
			this->go(1, 0);
		} else {
			this->hold(Hold::SPELL, this->faced() && seen_for >= REACTION);
			this->go((gap > FAR || gap > this->spell_range() ? 1 : (gap < TOO_NEAR ? -1 : 0)), side);
		}
	}
};

// The host, as src/brains/duel_bot_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool foe_seen() { return body->foe_seen(); }
	bool foe_hidden() { return body->foe_hidden(); }
	real foe_distance() { return body->foe_distance(); }
	bool can_cast() { return body->can_cast(); }
	bool bursts() { return body->bursts(); }
	real spell_range() { return body->spell_range(); }
	void face(real dt) { body->face(dt); }
	bool faced() { return body->faced(); }
	void go(int32_t ahead, int32_t side) { body->go(ahead, side); }
	void hold(int32_t weapon, bool down) { body->hold(weapon, down); }
	int32_t roll(int32_t n) { return body->roll(n); }
};

// The script on a body: DuelBotBrain<host<Body>>.
template <typename Body> using brain = DuelBotBrain<host<Body>>;

} // namespace duel_bot
