// The spells the native builds have, of those the wizards carry (wizards_gen.h): what a trigger, a bot and the screen want of
// each. What a spell does is its brain's, and its body in duel.h. A slot whose spell isn't here yet is passed over.
#pragma once
#include <stdint.h>

#include "bolt_gen.h"
#include "burst_gen.h"
#include "caption.h"
#include "fireball_gen.h"
#include "pellets_gen.h"
#include "ray_gen.h"
#include "staff_gen.h"
#include "wizards_gen.h"

namespace spells {

struct spell {
	const char * name = nullptr; // on the screen, short enough for the HUD's line (fits); null: not here yet
	const char * sound = nullptr; // as it is cast
	int32_t cooldown = 0, mana = 0; // thousandths
	uint32_t show_ms = 0; // how long casting it is to be seen
	bool repeats = false; // while the trigger is held (Weapon.auto_repeat)
	bool bursts = false; // and hurts its caster too
	uint32_t sung_ms = 0; // a ray's: held, it is heard anew this often, and not at each pulse
};

namespace detail {
struct nothing;
using bolts = bolt::brain<nothing>;
using pellet = pellets::brain<nothing>;
using fire = fireball::brain<nothing>;
using rays = ray::brain<nothing>;
using bursts = burst::brain<nothing>;
constexpr uint32_t pulse_ms = rays::COOLDOWN + 50; // a ray's hand stays out from one pulse to the next

struct table {
	spell of[wizards::spells];
	constexpr table() : of {} {
		of[wizards::STAFF] = { "STAFF", nullptr, staff::brain<nothing>::COOLDOWN, 0, 540, true, false };
		of[wizards::MISSILE] = { "MISSILE", "magicmissile", bolts::MAGIC_COOLDOWN, bolts::MAGIC_MANA, 480, true, false };
		of[wizards::DOUBLE_MISSILE] = { "DUAL MISSILE", "magicmissile", bolts::PAIR_COOLDOWN, bolts::MAGIC_MANA, 480, true, false };
		of[wizards::MIND_MISSILE] = { "MIND MISSILE", "mindmissile", bolts::MIND_COOLDOWN, bolts::MIND_MANA, 480, true, false };
		of[wizards::ICE_POKE] = { "ICE POKE", "icepoke", bolts::SHARD_COOLDOWN, bolts::SHARD_MANA, 850, false, false };
		of[wizards::THORNBLAST] = { "THORNBLAST", "thornblast", pellet::THORN_COOLDOWN, pellet::THORN_MANA, 780, false, false };
		of[wizards::PEBBLEBLAST] = { "PEBBLEBLAST", "thornblast", pellet::PEBBLE_COOLDOWN, pellet::PEBBLE_MANA, 970, false, false };
		of[wizards::FIREBALL] = { "FIREBALL", "fireball_cast", fire::COOLDOWN, fire::MANA_COST, 720, false, true };
		of[wizards::FREEZE_RAY] = { "FREEZE RAY", "rayspell_aqua", rays::COOLDOWN, rays::FREEZE_MANA, pulse_ms, true, false, 750 };
		of[wizards::LIFE_RAY] = { "LIFE RAY", "rayspell_life", rays::COOLDOWN, rays::LIFE_MANA, pulse_ms, true, false, 1000 };
		of[wizards::DEATH_RAY] = { "DEATH RAY", "rayspell_death", rays::COOLDOWN, rays::DEATH_MANA, pulse_ms, true, false, 500 };
		of[wizards::LIGHTNINGBOLT] = { "LIGHTNING", "lightningzap", rays::COOLDOWN, rays::LIGHTNING_MANA, 240, true, false };
		of[wizards::FLAMELICK] = { "FLAME LICK", "flamelick_cast", bursts::FLAME_COOLDOWN, bursts::FLAME_MANA, 480, true, true };
		of[wizards::UPDRAFT] = { "UPDRAFT", "updraft_cast", bursts::UPDRAFT_COOLDOWN, bursts::UPDRAFT_MANA, 480, true, true };
		of[wizards::FORCE_BLAST] = { "FORCE BLAST", "forceblast", bursts::FORCE_COOLDOWN, bursts::FORCE_MANA, 1000, false, false };
	}
};
inline constexpr table all;
} // namespace detail

constexpr const spell & of(const wizards::weapon & w) { return detail::all.of[w.is]; }
constexpr bool here(const wizards::weapon & w) { return of(w).name; }
// What the screen calls it: the necromancer's missile is a poison one.
constexpr const char * name_of(const wizards::weapon & w) { return w.does == wizards::harm::DEATH ? "POISON" : of(w).name; }

// Whether the HUD's line, HP and MANA and it, is one the caption has room for, whatever the wizard holds.
constexpr bool fits() {
	for (const wizards::wizard & w : wizards::all)
		for (int i = 0; i < w.slots; i++) {
			int n = w.health >= 100000 ? 20 : 19; // "HP 100  MANA 100  "
			for (const char * c = here(w.carries[i]) ? name_of(w.carries[i]) : ""; *c; c++)
				n++;
			if (n - 2 > caption::cols)
				return false;
		}
	return true;
}
static_assert(fits());

} // namespace spells
