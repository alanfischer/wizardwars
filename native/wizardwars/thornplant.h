// The phytomancer's thornplant. What it does is in thornplant_impl.h.
#pragma once
#include <stdint.h>

#include "anims.h"
#include "planter.h"
#include "thornplant_gen.h"
#include "thornplant_spell_gen.h"
#include "vitals_gen.h"

namespace ww {

// A thornplant, as godot/monsters/thornplant.gd is in Godot.
struct thorns : plant_root {
	using rules = thornplant_spell::rules<thorns>;
	using plants = thornplant::rules<thorns>;
	rules hands;
	plants mind;
	vitals::rules<thorns> health;
	int yaw = 0;
	int32_t shows_ms = 0, pricks_in = 0;

	void add(walk_player::sim_t & sim);
	void clear(arena * in);
	void think(real ms);
	void fall(const char * said = nullptr);
	anims::anim shows() const { return mind.growing ? anims::run : mind.shooting ? anims::cast : anims::idle; }
	// What its spell asks for.
	void take_down() { fall(); }
	bool plant();
	real how_far();
	real facing();
	bool wants_nothing() { return mind.wants_nothing(); }
	bool mendable() { return mind.mendable(); }
	real tend(real cost);
	// And thornplant.gd.
	bool find(real within);
	void shoot(real harm, real speed, bool spits);
	void grow();
	real missing() { return health.max_health - health.health; }
	void mend(real amount) { health.mend(amount); }
	// And vitals.gd.
	void felled() { fall("Your thornplant was destroyed!"); }

private:
	solid body {};
	void stand();
	void from(int32_t at[3]) const;
};

} // namespace ww
