// Wizard Wars on the native builds: a duel of two Fire Wizards (duel.h) on one of a few maps, chosen from
// a menu, on lite-godot's frame loop (loop.h) and platform.h alone.
#pragma once
#include <stdint.h>

#include "duel.h"
#include "loop.h"

namespace game {

struct place {
	const char * name; // upper case, for the HUD
	loop::level level;
};

// The builds' maps, in the menu's order.
enum {
#define MAP(name, title, file) name,
#include "maps.h"
	num_maps
};
inline constexpr const char * map_names[num_maps] = {
#define MAP(name, title, file) title,
#include "maps.h"
};

// The menu, over the first of the count maps, kept, not copied. False if its blob is rejected.
bool init(const place * maps, int count);
const duel::arena & arena();
// Whether the menu is up, and the map it shows, or that is played.
bool choosing();
int chosen();
// Called after each tick of the world, for a check to time it; null for none.
extern void (*after_tick)();

} // namespace game
