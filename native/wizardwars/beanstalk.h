// The phytomancer's beanstalk. What it does is in beanstalk_impl.h.
#pragma once
#include <stdint.h>

#include "beanstalk_spell_gen.h"
#include "planter.h"
#include "vitals_gen.h"

namespace ww {

// A beanstalk, whose segments are each a node in Godot (godot/monsters/beanstalk.gd). A body of hop's can neither grow nor go, so there
// are five, of 1, 2, 4, 8 and 16 segments: those that add up to it stand one on another, and the rest are out of the way.
struct stalk : plant_root {
	static constexpr int most = 24, bodies = 5; // your mana is good for 20
	using rules = beanstalk_spell::rules<stalk>;
	rules hands;
	vitals::rules<stalk> parts[most];
	int tall = 0; // segments

	void add(walk_player::sim_t & sim);
	void clear(arena * in);
	void think(real ms);
	void fall(const char * said = nullptr);
	// What its spell asks for.
	void take_down() { fall(); }
	bool plant();
	void stand_still(bool still);
	bool top_stands() const { return there; }
	bool roof_within(real height);
	void grow();
	// And vitals.gd, of each part.
	void felled() { fall("Your beanstalk was destroyed!"); }
	real weakest() const;

private:
	solid body[bodies] {};
	void stack();
};

} // namespace ww
