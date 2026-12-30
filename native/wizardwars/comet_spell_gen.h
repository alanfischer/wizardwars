// Made by lite-godot's tools/gdsub.py from src/shared/comet_spell.gd, which is its own host: edit
// that, not this. gdsub.py --check says whether it is up to date.
//
// The archmage's comet, as it is cast: whom it is for. What the comet does is comet.gd's. Metres and seconds.
#pragma once
#include <stdint.h>

namespace comet_spell {

template <typename Host> struct CometSpell : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real COOLDOWN = Host::lit(3.0);
	static constexpr real MANA = Host::lit(45.0);
	static constexpr real REACH = Host::lit(102.4); // 4096 GS * 0.025
	static constexpr real FACING = Host::lit(0.25); // they have to be this well before the caster: the cosine of how far to a side

	// Whom it is for, of all there are, or -1. The one most nearly in the middle of the caster's view, not the nearest.
	int32_t pick() {
		int32_t best = -1;
		real most = FACING;
		for (int32_t i = 0, i_end = this->foes(); i < i_end; ++i) {
			if (this->how_far(i) <= REACH && this->facing(i) > most && this->in_sight(i)) {
				most = this->facing(i);
				best = i;
			}
		}
		return best;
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
	int32_t foes() { return body->foes(); }
	real how_far(int32_t i) { return body->how_far(i); }
	real facing(int32_t i) { return body->facing(i); }
	bool in_sight(int32_t i) { return body->in_sight(i); }
};

// The script on a body.
template <typename Body> using rules = CometSpell<host<Body>>;

} // namespace comet_spell
