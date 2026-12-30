// Made by lite-godot's tools/gdsub.py from src/shared/beanstalk_spell.gd, on src/shared/planter.gd, whose host is src/weapons/planting_weapon.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The beanstalk, as it is planted: it grows for as long as the trigger is held. Metres and seconds.
#pragma once
#include <stdint.h>

namespace beanstalk_spell {

template <typename Host> struct BeanstalkSpell : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real BEFORE = Host::lit(2.0); // 80 GS * 0.025: they are planted this far ahead,
	static constexpr real GROUND = Host::lit(1.125); // where there is ground no further than this above or below the caster's feet
	static constexpr real CONFIRM = Host::lit(2.0); // the second press comes within this
	static constexpr real COOLDOWN = Host::lit(0.5); // a segment each
	static constexpr real MANA = Host::lit(5.0);
	static constexpr real HEALTH = Host::lit(80.0); // a segment's: one gone is all of it
	static constexpr real MENDS = Host::lit(5.0);
	static constexpr real MENDS_EVERY = Host::lit(1.0);
	static constexpr real SEGMENT = Host::lit(1.125); // 45 GS * 0.025
	static constexpr real TRUNK = Host::lit(0.4); // as wide as it is, and as it can be climbed
	static constexpr real REACH = Host::lit(0.8);

	real warned_at = -Host::lit(1.0);
	bool building = false; // the caster stands still for it

	// --- src/shared/planter.gd's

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

	// --- src/shared/beanstalk_spell.gd's

	// Whether the press casts anything. Holding on always does.
	bool ready() {
		return building || !this->stands() || again();
	}

	void cast() {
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
};

// The host: what the script asks for and doesn't define, each handed on to the body's
// of the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	real now() { return body->now(); }
	void warn() { body->warn(); }
	bool stands() { return body->stands(); }
	void take_down() { body->take_down(); }
	bool plant() { return body->plant(); }
	void stand_still(bool still) { body->stand_still(still); }
	bool top_stands() { return body->top_stands(); }
	bool roof_within(real height) { return body->roof_within(height); }
	void grow() { body->grow(); }
};

// The script on a body.
template <typename Body> using rules = BeanstalkSpell<host<Body>>;

} // namespace beanstalk_spell
