// Made by lite-godot's tools/gdsub.py from src/shared/thornplant_spell.gd, on src/shared/planter.gd, whose host is src/weapons/planting_weapon.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The thornplant, as it is planted, and tended after that. What it does itself is thornplant.gd's. Metres and seconds.
#pragma once
#include <stdint.h>

namespace thornplant_spell {

template <typename Host> struct ThornplantSpell : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real BEFORE = Host::lit(2.0); // 80 GS * 0.025: they are planted this far ahead,
	static constexpr real GROUND = Host::lit(1.125); // where there is ground no further than this above or below the caster's feet
	static constexpr real CONFIRM = Host::lit(2.0); // the second press comes within this
	static constexpr real COOLDOWN = Host::lit(1.0);
	static constexpr real MANA = Host::lit(75.0);
	static constexpr real TENDS_FROM = Host::lit(3.0); // this near it, and more or less looking at it
	static constexpr real TENDS_FACING = Host::lit(0.5);
	static constexpr real MENDS_FROM = Host::lit(1.0); // to mend a hurt one a little mana does a little

	real warned_at = -Host::lit(1.0);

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

	// --- src/shared/thornplant_spell.gd's

	// Whether the press casts anything.
	bool ready() {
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
	real price() {
		return (this->stands() && tends() && this->mendable() ? MENDS_FROM : MANA);
	}

	// Returns what it cost.
	real cast() {
		if (this->stands() && tends()) {
			warned_at = -Host::lit(1.0);
			return this->tend(MANA);
		}
		if (this->plant()) {
			warned_at = -Host::lit(1.0);
		}
		return MANA;
	}

	// Whether the caster is at their plant.
	bool tends() {
		return this->how_far() <= TENDS_FROM && this->facing() >= TENDS_FACING;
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
	real how_far() { return body->how_far(); }
	real facing() { return body->facing(); }
	bool wants_nothing() { return body->wants_nothing(); }
	bool mendable() { return body->mendable(); }
	real tend(real cost) { return body->tend(cost); }
};

// The script on a body.
template <typename Body> using rules = ThornplantSpell<host<Body>>;

} // namespace thornplant_spell
