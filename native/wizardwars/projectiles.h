// What flies or rolls, as godot/projectiles/ is in Godot. What they do is in projectiles_impl.h.
#pragma once
#include <stdint.h>

#include "bolt_gen.h"
#include "comet_gen.h"
#include "fireball_gen.h"
#include "game_consts.h"
#include "geom_util.h"
#include "homing_gen.h"
#include "rolling_stone_gen.h"
#include "seeker_gen.h"
#include "shots.h"

namespace ww {

constexpr int32_t contact_radius = metre * 3 / 5; // Projectile.contact_radius

// What a fireball, a bolt and a comet are: a shot that hurts.
struct missile : shots::shot {
	using real = int32_t;
	int8_t owner = nobody; // whose the harm is
	int8_t met = nobody; // the wizard its last flight ended at, or the plant, if it did at one
	bool met_wizard() const { return met != nobody && met < wizards; }
	arena * world = nullptr;

	bool advance(real dt); // Projectile._sweep_and_advance
	void show_burst();
	void hurt_near(real damage, real radius);
	void gone() { flying = false; }
};

// A fireball, as godot/projectiles/fireball.gd is in Godot.
struct ball : missile {
	static constexpr uint32_t burst_for = 500; // ms it shows
	fireball::rules<ball> mind;

	bool fly(real dt);
	void push_out(real speed, real radius);
};
constexpr int max_balls = 6; // a caster's 1.7 s apart, and none flies longer than 5 s

// A bolt, as godot/projectiles/bolt.gd is in Godot: a missile, a shard of ice or a thornplant's spore. And a pellet, which has hit already as it is cast:
// only the light of it is still on its way.
struct dart : missile {
	static constexpr uint32_t burst_for = 300;
	enum look : uint8_t { plain, poison, violet, ice, thorn, pebble, spore, flame, gust, halo, gore, dust };
	bolt::rules<dart> mind;
	look as = plain;
	harm does = harm::PHYSICAL;
	int32_t hand[3] {}; // a pellet's: where it came from

	bool pellet() const { return as == thorn || as == pebble; }
	bool puff() const { return as >= flame; } // a burst's: it never flew
	bool fly(real dt) { return advance(dt); }
	void strike(real damage);
	void rock() {} // there is no roll of the view here
	void press();
	void show_hit();
};
constexpr int max_darts = 24; // two casters' shards, and more; past that the oldest goes

// A comet, a spawn guard's or an archmage's, as godot/projectiles/comet.gd is in Godot: after one wizard, through walls. Whose it
// is it doesn't touch.
struct meteor : missile {
	static constexpr uint32_t burst_for = 500;
	int hunted = you;
	comet::rules<meteor> mind;

	bool hunted_dead();
	real distance();
	bool fly(real dt);
	void hurt_near(real damage, real radius);
};
constexpr int max_comets = 4; // a guard's on each, and an archmage's a wizard: 3 s apart, and there in 2

// A skull or a bird, as godot/projectiles/skull.gd and bird.gd are in Godot: after whoever it finds, by homing.gd.
struct hunter : missile {
	static constexpr uint32_t burst_for = 500;
	seeker::rules<hunter> mind;
	homing::rules<hunter> nose;
	int32_t way[3] {}; // Q14

	void set_out(seeker::Kind kind);
	int prey() const { return 1 - owner; } // the one other wizard there is
	void turned_aside(); // by a blast: vel is another's doing
	// What seeker.gd asks for.
	void steer(real dt) { nose.steer(dt); }
	bool fly(real dt);
	bool met_someone() const { return met_wizard(); }
	void strike(real damage);
	void hurt_near(real damage, real radius);
	void drop(bool struck);
	void show_leaving(real) {}
	void climb(real degrees, real dt);
	// And homing.gd.
	bool prey_lives();
	bool find(real sees);
	void found() { mind.found(); }
	void turn(real degrees, real dt);
};
constexpr int max_hunters = 6; // a caster's 1.3 s apart, and few fly longer than two

// A rolling stone, as godot/projectiles/rolling_stone.gd is in Godot, whose physics this does without its engine: pos is where
// it touches the ground.
struct boulder : missile {
	static constexpr uint32_t burst_for = 0;
	// What Godot's physics leaves a stone of its speed along what it bounces off: all but this much of it, or of the speed into
	// that if it is less; the first time it isn't rolling yet, and that is no limit then. Thousandths.
	static constexpr int32_t grip = 400;
	rolling_stone::rules<boulder> mind;
	bool rolls = false;

	void roll(real dt);
	void show_bounce();
	void smash(real whole, real impact, real full);
	void show_fading(real) {}
};
constexpr int max_boulders = 6; // a caster's a second apart, for 2.6

constexpr int32_t skulls_middle = metre / 5, birds_middle = metre * 9 / 10, stones_middle = metre * 13 / 40; // over the bottom of their sprites (render_sprites.gd)

} // namespace ww
