// Made by native/tools/wizards.py from godot/wizards/*_wizard.gd: edit those, not this. Numbers are thousandths.
#pragma once
#include <stdint.h>

namespace wizards {

// GameConsts.Element, from 0.
enum element : uint8_t { ARCHMAGE, LIFE, DEATH, FIRE, ICE, LIGHTNING, NATURE, EARTH, WIND, elements };
// GameConsts.DamageType.
enum class harm : uint8_t { PHYSICAL, FIRE, ICE, LIGHTNING, DEATH, RAISING };
enum spell : uint8_t { STAFF, MISSILE, COMET, DOUBLE_MISSILE, LIFE_RAY, FORCE_BLAST, SACRIFICE, DEATH_RAY, SKULL, GRIMFEAST, FLAMELICK, FIREBALL, FISSURE, MIND_MISSILE, ICE_POKE, FREEZE_RAY, INVISIBILITY, LIGHTNINGBOLT, SPOTBOLT, THORNBLAST, BEANSTALK, THORNPLANT, ROLLING_STONE, PEBBLEBLAST, BIRD, BEAR_SPELL, UPDRAFT, LEVITATE, CLONE, BEAR_BITE, spells };
struct weapon {
	spell is;
	harm missile; // what it hurts with, if it is one: any other spell's is its own (weapons.h's cast)
	int32_t bot_range; // 0: the bots don't fight with it
};
struct wizard {
	const char * name; // for the screen
	const char * sheet; // its sprites' (render_sprites.gd); its hand's have a slot's number after it, from 1
	int32_t speed; // of a wizard's whole speed, 1000
	int32_t health;
	uint8_t slots;
	weapon carries[5];
};
inline constexpr wizard all[elements] = {
	{ "ARCHMAGE", "Archmage", 550, 60000, 3,
	  { { STAFF, harm::PHYSICAL, 0 }, { MISSILE, harm::PHYSICAL, 35000 }, { COMET, harm::PHYSICAL, 40000 } } },
	{ "SANOMANCER", "Life", 1000, 75000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { DOUBLE_MISSILE, harm::PHYSICAL, 35000 }, { LIFE_RAY, harm::PHYSICAL, 12500 }, { FORCE_BLAST, harm::PHYSICAL, 0 }, { SACRIFICE, harm::PHYSICAL, 0 } } },
	{ "NECROMANCER", "Death", 650, 120000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { MISSILE, harm::DEATH, 35000 }, { DEATH_RAY, harm::PHYSICAL, 12500 }, { SKULL, harm::PHYSICAL, 30000 }, { GRIMFEAST, harm::PHYSICAL, 0 } } },
	{ "PYROMANCER", "Fire", 650, 100000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { MISSILE, harm::PHYSICAL, 35000 }, { FLAMELICK, harm::PHYSICAL, 8000 }, { FIREBALL, harm::PHYSICAL, 30000 }, { FISSURE, harm::PHYSICAL, 0 } } },
	{ "CRYOMANCER", "Ice", 850, 90000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { MIND_MISSILE, harm::PHYSICAL, 30000 }, { ICE_POKE, harm::PHYSICAL, 6000 }, { FREEZE_RAY, harm::PHYSICAL, 12500 }, { INVISIBILITY, harm::PHYSICAL, 0 } } },
	{ "FULGOMANCER", "Lightning", 750, 80000, 3,
	  { { STAFF, harm::PHYSICAL, 0 }, { LIGHTNINGBOLT, harm::PHYSICAL, 30000 }, { SPOTBOLT, harm::PHYSICAL, 40000 } } },
	{ "PHYTOMANCER", "Nature", 850, 90000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { MISSILE, harm::PHYSICAL, 35000 }, { THORNBLAST, harm::PHYSICAL, 25000 }, { BEANSTALK, harm::PHYSICAL, 0 }, { THORNPLANT, harm::PHYSICAL, 0 } } },
	{ "GEOMANCER", "Earth", 650, 100000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { ROLLING_STONE, harm::PHYSICAL, 22000 }, { PEBBLEBLAST, harm::PHYSICAL, 12000 }, { BIRD, harm::PHYSICAL, 0 }, { BEAR_SPELL, harm::PHYSICAL, 0 } } },
	{ "AEROMANCER", "Wind", 1000, 80000, 5,
	  { { STAFF, harm::PHYSICAL, 0 }, { MIND_MISSILE, harm::PHYSICAL, 30000 }, { UPDRAFT, harm::PHYSICAL, 0 }, { LEVITATE, harm::PHYSICAL, 0 }, { CLONE, harm::PHYSICAL, 0 } } },
};
// What the geomancer turns into.
inline constexpr wizard bear = { "BEAR", "Bear", 500, 200000, 2,
	{ { BEAR_BITE, harm::PHYSICAL, 0 }, { BEAR_SPELL, harm::PHYSICAL, 0 } } };

} // namespace wizards
