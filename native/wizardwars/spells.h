// The spells the native builds have, of those the wizards carry (wizards_gen.h): what a trigger, a bot and the screen want of
// each. What a spell does is its script's (src/shared/), and weapons.h's. A slot whose spell isn't here is passed over.
#pragma once
#include <stdint.h>

#include "beanstalk_spell_gen.h"
#include "bear_gen.h"
#include "blow_gen.h"
#include "bolt_gen.h"
#include "burst_gen.h"
#include "caption.h"
#include "casting_gen.h"
#include "charge_gen.h"
#include "clone_spell_gen.h"
#include "comet_spell_gen.h"
#include "fireball_gen.h"
#include "fissure_gen.h"
#include "force_blast_gen.h"
#include "grimfeast_gen.h"
#include "lightning_bolt_gen.h"
#include "pellets_gen.h"
#include "ray_gen.h"
#include "rolling_stone_gen.h"
#include "sacrifice_gen.h"
#include "seeker_gen.h"
#include "thornplant_spell_gen.h"
#include "wizards_gen.h"

namespace spells {

struct spell {
	const char * name = nullptr; // on the screen, short enough for the HUD's line (fits); null: not here yet
	const char * sound = nullptr; // as it is cast; null: its own to say
	int32_t cooldown = 0, mana = 0; // thousandths
	uint32_t show_ms = 0; // how long casting it is to be seen
	bool repeats = false; // while the trigger is held (Weapon.auto_repeat)
	bool bursts = false; // and hurts its caster too
	uint32_t sung_ms = 0; // held, it is heard anew this often, and not each time it is cast
	int32_t drain = 0; // one that lasts for as long as it is held (hold.gd): the mana it drinks a second
};

namespace detail {
struct nothing;
using bolts = bolt::rules<nothing>;
using pellet = pellets::rules<nothing>;
using fire = fireball::rules<nothing>;
using rays = ray::rules<nothing>;
using bursts = burst::rules<nothing>;
using seeks = seeker::rules<nothing>;
using stones = rolling_stone::rules<nothing>;
using comets = comet_spell::rules<nothing>;
using holds = casting::rules<nothing>;
using sacrifices = sacrifice::rules<nothing>;
using feasts = grimfeast::rules<nothing>;
using zaps = lightning_bolt::rules<nothing>;
using forces = force_blast::rules<nothing>;
using bears = bear::rules<nothing>;
using rifts = fissure::rules<nothing>;
using charges = charge::rules<nothing>;
using clones = clone_spell::rules<nothing>;
using stalks = beanstalk_spell::rules<nothing>;
using thorns = thornplant_spell::rules<nothing>;
constexpr uint32_t once = 1u << 30; // heard as it begins, and no more
constexpr uint32_t pulse_ms = rays::COOLDOWN + 50; // a ray's hand stays out from one pulse to the next

struct table {
	spell of[wizards::spells];
	constexpr table() : of {} {
		of[wizards::STAFF] = { "STAFF", nullptr, blow::rules<nothing>::COOLDOWN, 0, 540, true, false };
		of[wizards::MISSILE] = { "MISSILE", "magicmissile", bolts::MAGIC_COOLDOWN, bolts::MAGIC_MANA, 480, true, false };
		of[wizards::DOUBLE_MISSILE] = { "DUAL MISSILE", "magicmissile", bolts::PAIR_COOLDOWN, bolts::MAGIC_MANA, 480, true, false };
		of[wizards::MIND_MISSILE] = { "MIND MISSILE", "mindmissile", bolts::MIND_COOLDOWN, bolts::MIND_MANA, 480, true, false };
		of[wizards::ICE_POKE] = { "ICE POKE", "icepoke", bolts::SHARD_COOLDOWN, bolts::SHARD_MANA, 850, false, false };
		of[wizards::THORNBLAST] = { "THORNBLAST", "thornblast", pellet::THORN_COOLDOWN, pellet::THORN_MANA, 780, false, false };
		of[wizards::PEBBLEBLAST] = { "PEBBLEBLAST", "thornblast", pellet::PEBBLE_COOLDOWN, pellet::PEBBLE_MANA, 970, false, false };
		of[wizards::FIREBALL] = { "FIREBALL", "fireball_cast", fire::COOLDOWN, fire::MANA_COST, 720, false, true };
		of[wizards::FREEZE_RAY] = { "FREEZE RAY", "rayspell_aqua", rays::COOLDOWN, rays::FREEZE_MANA, pulse_ms, true, false, 750, rays::DRAIN };
		of[wizards::LIFE_RAY] = { "LIFE RAY", "rayspell_life", rays::COOLDOWN, rays::LIFE_MANA, pulse_ms, true, false, 1000, rays::DRAIN };
		of[wizards::DEATH_RAY] = { "DEATH RAY", "rayspell_death", rays::COOLDOWN, rays::DEATH_MANA, pulse_ms, true, false, 500, rays::DRAIN };
		of[wizards::LIGHTNINGBOLT] = { "LIGHTNING", "lightningzap", zaps::COOLDOWN, zaps::MANA, 240, true, false };
		of[wizards::FLAMELICK] = { "FLAME LICK", "flamelick_cast", bursts::FLAME_COOLDOWN, bursts::FLAME_MANA, 480, true, true };
		of[wizards::UPDRAFT] = { "UPDRAFT", "updraft_cast", bursts::UPDRAFT_COOLDOWN, bursts::UPDRAFT_MANA, 480, true, true };
		of[wizards::FORCE_BLAST] = { "FORCE BLAST", "forceblast", forces::COOLDOWN, forces::MANA, 1000, false, false };
		of[wizards::COMET] = { "COMET", nullptr, comets::COOLDOWN, comets::MANA, 480, false, false };
		of[wizards::SKULL] = { "SKULL", "flyingskull", seeks::SKULL_COOLDOWN, seeks::SKULL_MANA, 720, false, false };
		of[wizards::BIRD] = { "BIRD", "birdspell", seeks::BIRD_COOLDOWN, seeks::BIRD_MANA, 720, false, false };
		of[wizards::ROLLING_STONE] = { "STONE", "stone_cast", stones::COOLDOWN, stones::MANA, 720, false, false };
		of[wizards::LEVITATE] = { "LEVITATE", "levitate", holds::COOLDOWN, holds::LEVITATE_MANA, pulse_ms, true, false, 1450, holds::LEVITATE_DRAIN };
		of[wizards::INVISIBILITY] = { "INVISIBILITY", "icepoke", holds::COOLDOWN, holds::INVISIBILITY_MANA, pulse_ms, true, false, once, holds::INVISIBILITY_DRAIN };
		of[wizards::SACRIFICE] = { "SACRIFICE", "sacrifice", sacrifices::COOLDOWN, sacrifices::MANA, 480, false, false };
		of[wizards::GRIMFEAST] = { "GRIMFEAST", nullptr, feasts::COOLDOWN, feasts::MANA, 540, false, false };
		of[wizards::BEAR_SPELL] = { "BEAR FORM", nullptr, bears::COOLDOWN, bears::MANA, 480, false, false };
		of[wizards::FISSURE] = { "FISSURE", "fissure_cast", rifts::COOLDOWN, rifts::MANA, 720, false, false };
		of[wizards::SPOTBOLT] = { "SPOT BOLT", "spotbolt", charges::COOLDOWN, charges::MANA, 600, false, false };
		of[wizards::CLONE] = { "CLONE", "updraft_cast", clones::COOLDOWN, clones::MANA, 480, false, false };
		of[wizards::BEANSTALK] = { "BEANSTALK", nullptr, stalks::COOLDOWN, stalks::MANA, pulse_ms, true, false };
		of[wizards::THORNPLANT] = { "THORNPLANT", nullptr, thorns::COOLDOWN, thorns::MANA, 480, false, false };
		of[wizards::BEAR_BITE] = { "BITE", nullptr, bears::BITE_COOLDOWN, 0, 540, false, false };
	}
};
inline constexpr table all;
} // namespace detail

constexpr const spell & of(const wizards::weapon & w) { return detail::all.of[w.is]; }
constexpr bool here(const wizards::weapon & w) { return of(w).name; }
// What the screen calls it: the necromancer's missile is a poison one.
constexpr const char * name_of(const wizards::weapon & w) { return w.missile == wizards::harm::DEATH ? "POISON" : of(w).name; }

// Whether the HUD's line, HP and MANA and it, is one the caption has room for, whatever the wizard holds.
constexpr bool fits(const wizards::wizard & w) {
	for (int i = 0; i < w.slots; i++) {
		int n = w.health >= 100000 ? 20 : 19; // "HP 100  MANA 100  "
		for (const char * c = here(w.carries[i]) ? name_of(w.carries[i]) : ""; *c; c++)
			n++;
		if (n - 2 > caption::cols)
			return false;
	}
	return true;
}
constexpr bool fit() {
	for (const wizards::wizard & w : wizards::all)
		if (!fits(w))
			return false;
	return fits(wizards::bear);
}
static_assert(fit());

} // namespace spells
