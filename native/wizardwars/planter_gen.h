// Made by lite-godot's tools/gdsub.py from src/brains/planter_brain.gd, whose host is src/brains/planter_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The phytomancer's two plants, as they are planted: the beanstalk, which grows for as long as the trigger is held, and the
// thornplant, which can be tended. There is one of each at most: with one standing, a press only warns, and another soon after takes
// it down for the next. One copy for every build: Godot runs this (src/weapons/beanstalk_weapon.gd, thornplant_weapon.gd), and the
// native builds its C++ (native/wizardwars/planter_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace planter {

template <typename Host> struct PlanterBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real BEFORE = Host::lit(2.0); // 80 GS * 0.025: they are planted this far ahead,
	static constexpr real GROUND = Host::lit(1.125); // where there is ground no further than this above or below the caster's feet
	static constexpr real CONFIRM = Host::lit(2.0); // the second press comes within this
	static constexpr real STALK_COOLDOWN = Host::lit(0.5); // a segment each
	static constexpr real STALK_MANA = Host::lit(5.0);
	static constexpr real STALK_HEALTH = Host::lit(80.0); // a segment's: one gone is all of it
	static constexpr real STALK_MENDS = Host::lit(5.0);
	static constexpr real STALK_MENDS_EVERY = Host::lit(1.0);
	static constexpr real SEGMENT = Host::lit(1.125); // 45 GS * 0.025
	static constexpr real TRUNK = Host::lit(0.4); // as wide as it is, and as it can be climbed
	static constexpr real REACH = Host::lit(0.8);
	static constexpr real THORN_COOLDOWN = Host::lit(1.0);
	static constexpr real THORN_MANA = Host::lit(75.0);
	static constexpr real TENDS_FROM = Host::lit(3.0); // this near it, and more or less looking at it
	static constexpr real TENDS_FACING = Host::lit(0.5);
	static constexpr real MENDS_FROM = Host::lit(1.0); // to mend a hurt one a little mana does a little

	bool building = false; // a stalk, and the caster stands still for it
	real warned_at = -Host::lit(1.0);

	// Whether the press casts anything. Holding on always does.
	bool stalk_ready() {
		return building || !this->stands() || again();
	}

	void cast_stalk() {
		if (!building) {
			if (this->plant()) {
				building = true;
				this->stand_still(true);
			}
		} else if (!this->top_stands()) {
			let_go();
		} else if (!this->roof_within(SEGMENT)) {
			this->grow();
		}
	}

	// The trigger, or the caster.
	void let_go() {
		if (building) {
			building = false;
			this->stand_still(false);
		}
	}

	bool thorn_ready() {
		if (!this->stands()) {
			return true;
		}
		if (!tends()) {
			return again();
		}
		if (this->wants_nothing()) {
			this->warn();
			return false;
		}
		return true;
	}

	// The mana it takes to cast at all, though it may then cost less.
	real thorn_price() {
		return (this->stands() && tends() && this->mendable() ? MENDS_FROM : THORN_MANA);
	}

	// Returns what it cost.
	real cast_thorn() {
		if (this->stands() && tends()) {
			warned_at = -Host::lit(1.0);
			return this->tend(THORN_MANA);
		}
		if (this->plant()) {
			warned_at = -Host::lit(1.0);
		}
		return THORN_MANA;
	}

	// Whether the caster is at their plant.
	bool tends() {
		return this->how_far() <= TENDS_FROM && this->facing() >= TENDS_FACING;
	}

	bool again() {
		if (warned_at > Host::lit(0.0) && this->now() - warned_at < CONFIRM) {
			warned_at = -Host::lit(1.0);
			this->take_down();
			return true;
		}
		warned_at = this->now();
		this->warn();
		return false;
	}
};

// The host, as src/brains/planter_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	real now() { return body->now(); }
	bool stands() { return body->stands(); }
	void warn() { body->warn(); }
	void take_down() { body->take_down(); }
	bool plant() { return body->plant(); }
	void stand_still(bool still) { body->stand_still(still); }
	bool top_stands() { return body->top_stands(); }
	bool roof_within(real height) { return body->roof_within(height); }
	void grow() { body->grow(); }
	real how_far() { return body->how_far(); }
	real facing() { return body->facing(); }
	bool wants_nothing() { return body->wants_nothing(); }
	bool mendable() { return body->mendable(); }
	real tend(real cost) { return body->tend(cost); }
};

// The script on a body: PlanterBrain<host<Body>>.
template <typename Body> using brain = PlanterBrain<host<Body>>;

} // namespace planter
