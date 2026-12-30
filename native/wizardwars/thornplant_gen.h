// Made by lite-godot's tools/gdsub.py from src/brains/thornplant_brain.gd, whose host is src/brains/thornplant_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// The phytomancer's thornplant: it grows, then shoots at whoever it sees, harder and further the more has been made of it; the
// biggest spits a spore after that. One copy for every build: Godot runs this (src/monsters/thornplant.gd), and the native builds its
// C++ (native/wizardwars/thornplant_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace thornplant {

constexpr int32_t LEVELS = 3;

template <typename Host> struct ThornplantBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real MENDS = Host::lit(3.0);
	static constexpr real MENDS_EVERY = Host::lit(2.0);
	static constexpr real TOUCH_EVERY = Host::lit(1.0); // it pricks whoever touches it
	static constexpr real TOUCH_WIDE = Host::lit(1.2); // or its foot, so far across and up
	static constexpr real TOUCH_HIGH = Host::lit(1.4);
	static constexpr real GROWS_FOR = Host::lit(10.0); // its animations, where there is none to say so
	static constexpr real SHOOTS_FOR = Host::lit(0.8);
	static constexpr real FROM = Host::lit(0.6); // over its foot: it sees and shoots from there
	static constexpr real LIFT = Host::lit(0.4); // its push is up this much as it is away
	static constexpr real SIZE = Host::lit(0.8); // its box, across and up
	static constexpr real HEIGHT = Host::lit(1.2);

	int32_t level = 0;
	bool growing = true;
	bool shooting = false;
	real wait = Host::lit(0.0);

	real whole() {
		switch (level) {
		case 0: {
			return Host::lit(100.0);
			break;
		}
		case 1: {
			return Host::lit(200.0);
			break;
		}
		default:
			break;
		}
		return Host::lit(300.0);
	}

	real damage() {
		switch (level) {
		case 0: {
			return Host::lit(13.0);
			break;
		}
		case 1: {
			return Host::lit(15.0);
			break;
		}
		default:
			break;
		}
		return Host::lit(20.0);
	}

	real rests() {
		switch (level) {
		case 0: {
			return Host::lit(0.5);
			break;
		}
		case 1: {
			return Host::lit(0.375);
			break;
		}
		default:
			break;
		}
		return Host::lit(0.25);
	}

	real reach() {
		switch (level) {
		case 0: {
			return Host::lit(12.8);
			break;
		}
		case 1: {
			return Host::lit(19.2);
			break;
		}
		default:
			break;
		}
		return Host::lit(22.4);
	}

	real prick() {
		switch (level) {
		case 0: {
			return Host::lit(10.0);
			break;
		}
		case 1: {
			return Host::lit(11.0);
			break;
		}
		default:
			break;
		}
		return Host::lit(13.0);
	}

	real push() {
		switch (level) {
		case 0: {
			return Host::lit(0.0);
			break;
		}
		case 1: {
			return Host::lit(3.0);
			break;
		}
		default:
			break;
		}
		return Host::lit(7.0);
	}

	void think(real dt) {
		wait -= dt;
		if (wait > Host::lit(0.0) || shooting || growing) {
			return;
		}
		wait = rests();
		if (this->find(reach())) {
			shooting = true;
			this->shoot(damage(), push(), level == LEVELS - 1);
		}
	}

	// Its animations' ends.
	void grown() {
		growing = false;
	}

	void shot() {
		shooting = false;
	}

	// As big as it gets, and whole; or not to be touched yet.
	bool wants_nothing() {
		return growing || (level == LEVELS - 1 && this->missing() <= Host::lit(0.0));
	}

	bool mendable() {
		return !growing && this->missing() > Host::lit(0.0);
	}

	// For a caster with so much mana: the next level, if that is cost or more; else what is missing of its health, a point of mana for
	// a point. Returns what it took.
	real tend(real cost, real mana) {
		if (growing) {
			return Host::lit(0.0);
		}
		if (level < LEVELS - 1 && mana >= cost) {
			level += 1;
			growing = true;
			shooting = false;
			this->grow();
			return cost;
		}
		real by = this->missing();
		if (by > mana) {
			by = mana;
		}
		if (by <= Host::lit(0.0)) {
			return Host::lit(0.0);
		}
		this->mend(by);
		return by;
	}
};

// The host, as src/brains/thornplant_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool find(real within) { return body->find(within); }
	void shoot(real harm, real speed, bool spits) { body->shoot(harm, speed, spits); }
	void grow() { body->grow(); }
	real missing() { return body->missing(); }
	void mend(real amount) { body->mend(amount); }
};

// The script on a body: ThornplantBrain<host<Body>>.
template <typename Body> using brain = ThornplantBrain<host<Body>>;

} // namespace thornplant
