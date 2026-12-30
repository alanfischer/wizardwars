// Two wizards of any class, the player and a bot, with the staff and the spells there are (spells.h); or the player alone, to look
// round. What they do is the game's own GDScript, src/shared/, as the C++ lite-godot's gdsub.py makes of it (*_gen.h): when
// the trigger fires, what a staff's blow, a fireball and a bolt do, how the bot plays. This is their bodies:
// what each script asks for, and what comes of what it says, on the engine's map and movement.
//
// Lengths are Q16 map units, 40 to the metre; health, mana and the scripts' numbers thousandths.
// Integer only: the same keys tick by tick give the same duel on every machine.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ailments_gen.h"
#include "anims.h"
#include "beanstalk_spell_gen.h"
#include "bear_gen.h"
#include "blow_gen.h"
#include "bolt_gen.h"
#include "brushes.h"
#include "burst_gen.h"
#include "caption.h"
#include "chains.h"
#include "charge_gen.h"
#include "clone_gen.h"
#include "clone_spell_gen.h"
#include "comet_gen.h"
#include "comet_spell_gen.h"
#include "doors.h"
#include "draw_list.h"
#include "duel_bot_gen.h"
#include "fireball_gen.h"
#include "fissure_gen.h"
#include "force_blast_gen.h"
#include "goals.h"
#include "grimfeast_gen.h"
#include "hold_gen.h"
#include "homing_gen.h"
#include "hud.h"
#include "hurts.h"
#include "lightning_bolt_gen.h"
#include "living_gen.h"
#include "loop.h"
#include "mover.h"
#include "pellets_gen.h"
#include "platform.h"
#include "ray_gen.h"
#include "rolling_stone_gen.h"
#include "sacrifice_gen.h"
#include "seeker_gen.h"
#include "shots.h"
#include "spawns.h"
#include "spells.h"
#include "thornplant_gen.h"
#include "thornplant_spell_gen.h"
#include "trains.h"
#include "trigger_gen.h"
#include "vitals_gen.h"
#include "walk.h"
#include "wizards_gen.h"
#include "words.h"

namespace duel {

using space::metre;

class arena;
struct wizard;

constexpr int32_t full = 100000; // mana (wizard.gd); health is each class's
using lives = living::rules<arena>; // a wizard's health, and their way back
constexpr uint32_t respawn_ms = lives::RESPAWNS_IN;
constexpr int32_t eye_height = pmove::eye_above_origin << 16; // over the centre of a wizard's box
constexpr int32_t unit = 1 << 16; // a map unit
enum { you = 0, bot = 1, wizards = 2 };
// What else a line can meet (arena::trace): your thornplant, and the segments of your beanstalk from the lowest up.
enum { the_thorns = wizards, the_stalk };
enum team : uint8_t { none = 0, blue = 1, red = 2 }; // GameConsts.Team, the map's team_no

// v thousandths of a metre (of a metre a second) in map units: metre / 1000 is 65536 / 25, and this divides no 64 bits.
constexpr int32_t units(int32_t v) { return v / 25 * 65536 + v % 25 * 65536 / 25; }
// v of them along dir (Q14): dir * v * metre / 1000 >> 14, a part at a time for the same reason.
constexpr int32_t along(int32_t dir, int32_t v) {
	const int32_t rest = dir * (v % 25);
	return dir * (v / 25) * 4 + rest / 25 * 4 + (rest % 25 * 65536 / 25 >> 14);
}
constexpr int32_t straight_up[3] = { 0, 1 << 14, 0 }; // Q14
// Whether a and b are r thousandths of a metre apart at most.

// A script on a body for as long as it takes to ask it something.
template <template <typename> class Rules, typename Body> Rules<Body> on(Body & b) {
	Rules<Body> script;
	script.body = &b;
	return script;
}

inline bool near(const int32_t a[3], const int32_t b[3], int32_t r) { return space::distance(a, b, false) <= units(r); }

// A direction, Q14, to a length of 1: what that was. One of none stays.
inline int32_t to_unit(int32_t v[3]) {
	const int32_t len = static_cast<int32_t>(space::isqrt(int64_t(v[0]) * v[0] + int64_t(v[1]) * v[1] + int64_t(v[2]) * v[2]));
	for (int i = 0; len && i < 3; i++)
		v[i] = v[i] * (1 << 14) / len;
	return len;
}
// The way x, y, z goes, Q14, into dir, and its length. One of none leaves dir as it is.
inline int64_t way_of(int64_t x, int64_t y, int64_t z, int32_t dir[3]) {
	const int64_t far = space::length(x, y, z);
	if (far)
		dir[0] = static_cast<int32_t>((x << 14) / far), dir[1] = static_cast<int32_t>((y << 14) / far), dir[2] = static_cast<int32_t>((z << 14) / far);
	return far;
}
inline int64_t way_to(const int32_t from[3], const int32_t to[3], int32_t dir[3]) { return way_of(int64_t(to[0]) - from[0], int64_t(to[1]) - from[1], int64_t(to[2]) - from[2], dir); }
// How nearly at is where dir (Q14) goes from from: the cosine, thousandths.
inline int32_t cosine(const int32_t from[3], const int32_t dir[3], const int32_t at[3]) {
	const int64_t far = space::distance(from, at, false);
	int64_t so = 0;
	for (int i = 0; i < 3; i++)
		so += (int64_t(at[i]) - from[i]) * dir[i];
	return far ? static_cast<int32_t>((so / far * 1000) >> 14) : 0;
}

using wizards::harm;

// How a class of wizard moves: pmove's numbers, at its share of the whole speed; and with less of a grip on the ground than
// 1000, less of its friction, and by that again less of a push from the feet (movement.gd's friction_scale and accel_scale).
// weight: how much of the whole gravity there is for it, of 1000.
inline pmove::config gait_of(const wizards::wizard & w, int32_t grip = 1000, int32_t weight = 1000) {
	const auto share = [](pmove::F v, int32_t of, int32_t all = 1000) { return of == all ? v : pmove::F::from_raw(static_cast<int32_t>(int64_t(v.raw) * of / all)); };
	pmove::config k = player_config();
	k.gravity = share(k.gravity, weight);
	k.friction = share(k.friction, grip);
	k.accelerate = share(k.accelerate, grip * grip, 1000000);
	k.max_speed = share(pmove::F::from_int(320), w.speed);
	k.walk_speed = pmove::F::from_raw(k.max_speed.raw / 2);
	return k;
}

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

// A fireball, as src/projectiles/fireball.gd is in Godot.
struct ball : missile {
	static constexpr uint32_t burst_for = 500; // ms it shows
	fireball::rules<ball> mind;

	bool fly(real dt);
	void push_out(real speed, real radius);
};
constexpr int max_balls = 6; // a caster's 1.7 s apart, and none flies longer than 5 s

// A bolt, as src/projectiles/bolt.gd is in Godot: a missile, a shard of ice or a thornplant's spore. And a pellet, which has hit already as it is cast:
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

// What shows of a beam: one of a wizard's, from their hand. A ray's end goes where they aim for as long as they hold it.
struct beam {
	static constexpr uint32_t zap_for = 200; // LightningboltWeapon.BEAM_FADE_TIME
	static constexpr uint32_t strike_for = 500; // SpotBoltStrike.FADE_TIME
	wizards::spell of = wizards::STAFF;
	bool met = false; // something, at its end
	uint32_t left_ms = 0; // that it has still to show
	int32_t end[3] {}, was[3] {};
};
constexpr int32_t contact_radius = metre * 3 / 5; // Projectile.contact_radius
constexpr uint32_t told_for = 4000; // the map's words stay up, ms
constexpr uint32_t quiet_for = 8000; // the bot out of the fight this long, ms, is put back in it

// A comet, a spawn guard's or an archmage's, as src/projectiles/comet.gd is in Godot: after one wizard, through walls. Whose it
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

// dir, Q14, turned toward to by so many degrees at most (HomingBehavior.turned): thousandths a second, for ms.
void turn_to(int32_t dir[3], const int32_t to[3], int32_t degrees, int32_t ms);

// A skull or a bird, as src/projectiles/skull.gd and bird.gd are in Godot: after whoever it finds, by homing.gd.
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

// A rolling stone, as src/projectiles/rolling_stone.gd is in Godot, whose physics this does without its engine: pos is where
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

// A fissure, as src/monsters/fissure.gd is in Godot: a crack in the air along its caster's aim.
struct rift : missile {
	static constexpr uint32_t burst_for = 0;
	fissure::rules<rift> mind;
	int32_t way[3] {}; // Q14

	void show_widening() {}
	void go_off(real damage, real radius);
};

// The likeness of an aeromancer that runs on as they turn aside: yours, as the bots don't cast it. It casts the spell too.
struct likeness {
	using real = int32_t;
	arena * world = nullptr;
	bool there = false;
	int32_t pos[3] {}, was[3] {}, vel[3] {};
	int yaw = 0;
	clone::rules<likeness> mind;
	clone_spell::rules<likeness> spell;

	bool on_ground();
	real speed();
	void send(real degrees);
	void turn(real degrees);
	void drift(real dt);
	void gone() { there = false; }

private:
	void turned(real degrees, int32_t out[3]); // your way, level, turned to the left
};

// What the two plants have in common, yours both, as the bots plant none: where one stands, and what of planting it is the same
// (planter.gd).
struct plant_root {
	using real = int32_t;
	arena * world = nullptr;
	bool there = false;
	int32_t foot[3] {};

	real now() const;
	bool stands() const { return there; }
	void warn() { platform::play_voice("talk"); }

protected:
	bool root(); // before you, if there is ground
	bool ride(); // on with what it stands on: whether that has moved
	void end(const char * said); // and tells you, if it wasn't your doing

private:
	const brushes::one * on = nullptr; // the map's brush it stands on, and where that was
	int32_t on_at[3] {};
};
using solid = walk_player::sim_t::solid_ptr;

// A beanstalk, whose segments are each a node in Godot (src/monsters/beanstalk.gd). A body of hop's can neither grow nor go, so there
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

// A thornplant, as src/monsters/thornplant.gd is in Godot.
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
constexpr int32_t use_range = 64 << 16; // local_player.gd's USE_RANGE

struct wizard {
	using real = int32_t;
	using blows = ::blow::rules<wizard>;
	using sickness = ailments::rules<wizard>;

	arena * world = nullptr;
	const wizards::wizard * is = &wizards::all[wizards::FIRE];
	const wizards::wizard * born = is; // and as a bear, what it was
	int id = you;
	team side = blue;
	bool dead = false;
	uint32_t dead_ms = 0;
	int32_t health = 0, mana = full;
	int kills = 0;
	int32_t pos[3] {}, was[3] {}; // the centre of its box, now and at the tick before
	int yaw8 = 0, pitch8 = 0; // where it looks, Q8, 1024 to a turn
	int held = 0; // which of what it carries it holds: 0 is the staff
	bool right_hand = false; // the next of a pair of missiles comes from it
	bool trigger_down = false;
	trigger::rules<wizard> trig;
	blows blow;
	sickness ails;
	beam ray;
	charge::rules<wizard> power; // of what it holds, if that is charged
	bool still = false; // it plants, and stands where it is
	uint32_t rooted_ms = 0; // and by a fissure of its own
	bool rooted() const { return still || rooted_ms; }
	bool holds_ray() const { return !dead && trigger_down && ray.left_ms && ray.of == weapon().is && spell().drain; }
	hold::rules<wizard> lasting; // the spell it holds, if that is one that lasts
	uint32_t sung_ms = 0; // that that is still to be heard
	bear::rules<wizard> beast;
	bool begins = false; // it is that spell's first cast since the trigger went down
	bool remains = false; // dead, there is a body of it: it didn't burst, and nobody ate it
	int32_t rests = 0; // after its last shot
	bool levitates() const { return !dead && lasting.paid && weapon().is == wizards::LEVITATE; }
	bool hidden() const { return !dead && lasting.paid && weapon().is == wizards::INVISIBILITY; }
	// What casting what it holds costs now. The bots pay for each pulse, and drink nothing besides (bot_brain.gd).
	int32_t price();
	int32_t spends = 0; // on this cast: what it costs, unless that turns out less
	anims::anim anim = anims::idle; // its body's, and for you the hand's
	uint32_t anim_ms = 0;

	void eye(int32_t out[3]) const {
		memcpy(out, pos, sizeof pos);
		out[1] += eye_height;
	}
	const wizards::weapon & weapon() const { return is->carries[held]; }
	const spells::spell & spell() const { return spells::of(weapon()); }
	// The way it looks, Q14.
	void look(int32_t dir[3]) const { space::way(yaw8 >> 8, pitch8 >> 8, dir); }
	// Its aim, Q14, as it was taken when it last fired: the way it looks; but yours, on a machine where looking up and down is
	// slow, finds the other wizard if you more or less face them, however high or low they are.
	void aim(int32_t dir[3]) const { space::way(aim_yaw, aim_pitch, dir); }
	bool take_aim(int32_t range); // at someone in that range: whether it found them
	void lob(int32_t speed, int32_t gravity); // higher, for what falls to come down on the other wizard
	int aim_yaw = 0, aim_pitch = 0;
	bool aimed = false; // at the other wizard
	void across(int32_t right[3], int32_t up[3]) const;
	void show(anims::anim a) {
		anim = a;
		anim_ms = 0;
	}
	// A one-off animation of a, till it is over.
	bool acting() const { return anim == (held ? anims::cast : anims::staff) && anim_ms < spell().show_ms; }
	void pick_next(int step) { // the next of those it has, or the one before (-1)
		int to = held;
		do
			to = (to + step + is->slots) % is->slots;
		while (!spells::here(is->carries[to]));
		pick(to);
	}
	void pick(int what) { // another spell: the trigger starts afresh, as LocalPlayer.set_weapon's does
		if (what == held)
			return;
		held = what;
		trig.reset();
		over();
		show(anims::idle);
	}
	void over(); // the spell it held
	void born_again() { // as it was before anything became of it
		is = born;
		beast.clear();
		over();
		remains = false;
	}

	// More health, and with it an end to all that ails it (player.gd's heal).
	void heal(int32_t by, bool over = false) {
		if (by <= 0 || dead)
			return;
		health = lives().healed(health, is->health, by, over);
		ails.clear_all();
	}

	// What ails it, or whether anything does. (gdsub.py's methods are none of them const.)
	bool ailing(int status) const { return const_cast<sickness &>(ails).has(status); }
	bool ailing() const { return !const_cast<sickness &>(ails).well(); }

	// What ailments.gd asks for.
	void hurt(real damage);
	real life() const { return health; }
	bool living() const { return !dead; }
	void ended(int32_t) {}
	// What trigger.gd asks for.
	bool armed() const { return !dead; }
	bool charges() const { return id == you && weapon().is == wizards::SPOTBOLT; } // the bots let go at once (bot_brain.gd)
	bool repeats() const { return spell().repeats; }
	int32_t rest_ms() const { return rests; }
	int32_t pull(bool secondary, real charge);
	bool charge_up() {
		if (mana < price())
			return false;
		power.begin();
		return true;
	}
	real charge_down() {
		const real share = power.charging ? power.share_at(power.time) : -1;
		power.clear();
		return share;
	}
	void backfire(); // what charge.gd asks for
	real charged = 0; // the share this cast has
	void hold_over() {
		right_hand = false;
		over();
	}
	bool swing();
	// What hold.gd and bear.gd ask for.
	real mana_left() const { return mana; }
	void drink(real rate, real dt) { drink_at_once(rate * dt / 1000); }
	void drink_at_once(real amount) { mana = mana > amount ? mana - amount : 0; }
	void ran_dry() { trig.let_go(); }
	void change(bool to_bear);
	// What blow.gd asks for.
	bool meets(real reach);
	void strike(real damage);
	int struck = nobody; // whom the staff met, or it was the map
};

// The bot: a wizard with a mind, walking by pmove as the player does.
struct rival : wizard {
	mover::body body;
	duel_bot::rules<rival> mind;
	pmove::command step {};
	pmove::config gait = player_config();
	int32_t foe_at[3] {}; // where it last saw them
	int casts = 0; // the spell it fights with now; 0: its class has none
	space::dice luck;

	const wizard & foe() const;
	bool fooled = false; // it goes for your likeness, for as long as there is one, or till you hurt it
	const int32_t * foe_pos() const;
	bool foe_seen();
	bool foe_hidden() { return foe().hidden(); }
	real foe_distance();
	void choose();
	bool can_cast();
	bool bursts() { return spells::of(is->carries[casts]).bursts; }
	real spell_range() { return is->carries[casts].bot_range; }
	void face(real dt);
	bool faced();
	void go(int32_t ahead, int32_t side);
	void hold(int32_t weapon, bool down) {
		pick(weapon == duel_bot::SPELL ? casts : 0);
		trigger_down = down;
	}
	int32_t roll(int32_t n) { return luck.roll(0, n - 1); }
};

constexpr int32_t skulls_middle = metre / 5, birds_middle = metre * 9 / 10, stones_middle = metre * 13 / 40; // over the bottom of their sprites (render_sprites.gd)

using rift_rules = fissure::rules<rift>;
using likeness_rules = clone::rules<likeness>;

class arena : public chains::game {
public:
	static constexpr int max_lights = 24; // of the pickups that are models
	static constexpr int max_visible = 100; // the hand is the last of them: of bolts, those there is room for

	// The duel from its start on map, begun, its sheets loaded: you as yours and the bot as theirs, both alive, on their marks;
	// or without the bot, if theirs is wizards::elements.
	void enter(const uint8_t * map, wizards::element yours, wizards::element theirs) {
		spawns_.find(map);
		goals_.spawns = &spawns_;
		goals_.find(map);
		hurts_.find(map);
		brushes::find(map);
		doors_.find();
		trains_.find(map);
		chains_.goals = &goals_, chains_.doors = &doors_, chains_.hurts = &hurts_, chains_.trains = &trains_, chains_.spawns = &spawns_;
		chains_.world = this;
		chains_.find(map);
		luck_ = space::dice {};
		player_ = wizard {};
		rival_ = rival {};
		stalk_ = stalk {}; // their bodies were in the last duel's world
		thorns_ = thorns {};
		clear();
		respawn_all_ = false;
		starts_ = 0;
		clock_ms_ = said_ms_ = quiet_ms_ = told_ms_ = 0;
		player_.id = you;
		rival_.id = bot;
		player_.side = blue;
		rival_.side = red;
		player_.is = &wizards::all[yours];
		rival_.is = &wizards::all[theirs < wizards::elements ? theirs : wizards::FIRE];
		for (wizard * w : { &player_, static_cast<wizard *>(&rival_) }) {
			w->world = this;
			w->trig.body = w->blow.body = w->ails.body = w->lasting.body = w->beast.body = w->power.body = w;
			w->born = w->is;
		}
		rival_.mind.body = &rival_;
		sheet_ = sprites::sheet_of(rival_.is->sheet);
		grail_ = sprites::sheet_of("Grail");
		skull_ = sprites::sheet_of("Skull");
		bird_ = sprites::sheet_of("Bird");
		stone_ = sprites::sheet_of("Stone");
		bears_hand_ = sprites::sheet_of("Bear1");
		double_ = sprites::sheet_of(player_.is->sheet);
		stalks_ = sprites::sheet_of("Stalk");
		for (int i = 0; i < thornplant::LEVELS; i++) {
			char name[] = "Thorn1";
			name[5] = static_cast<char>(name[5] + i);
			thorns_sheet_[i] = sprites::sheet_of(name);
		}
		for (int i = 0; i < player_.is->slots; i++) {
			char name[16], num[12];
			hud::cat(hud::cat(name, player_.is->sheet), hud::itoa(i + 1, num));
			hand_[i] = sprites::sheet_of(name);
		}
		started_ = alone_ = false;
		openest_ = openest();
		// The bodies, into the world loop::begin made: for as long as the duel lasts, moved wherever they are wanted.
		mover::add(rival_.body, *walk::world(), rival_.pos);
		if (player_.born->sheet == wizards::all[wizards::NATURE].sheet) {
			stalk_.add(*walk::world()->sim);
			thorns_.add(*walk::world()->sim);
		}
		spawn(player_);
		spawn(rival_);
		face_you();
		alone_ = theirs == wizards::elements;
		if (alone_) {
			rival_.dead = true;
			mover::park(rival_.body);
		}
	}

	void tick(uint32_t ms) {
		clock_ms_ += ms;
		said_ms_ = said_ms_ > ms ? said_ms_ - ms : 0;
		told_ms_ = told_ms_ > ms ? told_ms_ - ms : 0;
		// You: where the engine walked you, and the keys.
		memcpy(player_.was, player_.pos, sizeof player_.pos);
		memcpy(rival_.was, rival_.pos, sizeof rival_.pos);
		loop::player(player_.pos);
		player_.yaw8 = loop::aim().yaw8;
		player_.pitch8 = loop::aim().pitch8;
		if (loop::pressed() & (platform::act_item_next | platform::act_item_prev))
			player_.pick_next(loop::pressed() & platform::act_item_next ? 1 : -1);
		player_.trigger_down = !loop::flying() && (loop::held() & platform::act_attack);
		touch_map([&](visitor(&at)[wizards]) {
			chains_.tick(static_cast<int32_t>(ms), at);
			doors_.tick(static_cast<int32_t>(ms), at);
			trains_.tick(static_cast<int32_t>(ms), at);
			if (loop::pressed() & platform::act_use && at[you].team)
				use();
		});
		if (const int sound = doors_.heard(player_.pos))
			platform::play_voice(sound == 1 ? "door1" : "door2");

		if (!rival_.dead) {
			rival_.mind.think(static_cast<int32_t>(ms));
			if (!player_.dead && !player_.hidden() && (quiet_ms_ += ms) >= quiet_for) { // it can't find its way to you: it comes back facing you
				quiet_ms_ = 0;
				if (const int at = mark_facing(player_, rival_.side); at >= 0)
					stand(rival_, at);
			}
			walk_rival();
		}
		touch_map([&](visitor(&at)[wizards]) {
			goals_.tick(static_cast<int32_t>(ms), at);
			hurts_.tick(static_cast<int32_t>(ms), at);
		});
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			if (!w.dead) {
				if (i == you ? walk::body().in_water : rival_.body.mover.in_water) // water, on all the maps there are
					w.ails.clear(ailments::BURNING);
				w.ails.think(static_cast<int32_t>(ms), true);
			}
			w.anim_ms += ms;
			w.health = lives().drained(w.health, w.is->health, static_cast<int32_t>(ms));
			w.sung_ms = w.sung_ms > ms ? w.sung_ms - ms : 0;
			w.rooted_ms = w.rooted_ms > ms ? w.rooted_ms - ms : 0;
			w.trig.think(w.trigger_down, false, static_cast<int32_t>(ms));
			hold_ray(w, ms);
			w.lasting.think(static_cast<int32_t>(ms), w.spell().drain);
			charge_on(w, ms);
			if (!w.dead)
				w.beast.think(static_cast<int32_t>(ms));
			if (w.dead && (w.dead_ms += ms) >= respawn_ms)
				spawn(w);
		}
		fly(balls_, ms);
		fly(darts_, ms);
		fly(comets_, ms);
		fly(hunters_, ms);
		fly(boulders_, ms);
		fly(rifts_, ms);
		if (double_of_you_.there)
			double_of_you_.mind.think(static_cast<int32_t>(ms));
		stalk_.think(static_cast<int32_t>(ms));
		thorns_.think(static_cast<int32_t>(ms));
		walk::how() = gait_of(*player_.is, player_.ails.grip(), player_.levitates() ? hold::rules<wizard>::LEVITATE_GRAVITY : 1000);
		if (player_.rooted())
			walk::how().max_speed = walk::how().walk_speed = pmove::F {};
		rival_.gait = gait_of(*rival_.is, rival_.ails.grip());
	}

	// Where a wizard may start: the map's sample cameras after its first, which are the eye heights of
	// places a player can reach (convert.py's --waypoints, the game's own bots').
	static void mark(int i, int32_t out[3]) {
		memcpy(out, renderer::get_camera(i).pos, 3 * sizeof *out);
		out[1] -= eye_height;
	}
	static int marks() { return renderer::num_cameras(); }
	// Whether two places are a fair way apart for a duel, 9 to 22 metres, on about the same level, and
	// in sight of each other.
	static bool facing(const int32_t a[3], const int32_t b[3]) {
		const int64_t d = space::distance(a, b, false), up = int64_t(a[1]) - b[1];
		return up < 3 * metre / 2 && up > -3 * metre / 2 && d >= 9 * metre && d <= 22 * metre && mover::clear_line(*walk::world(), a, b);
	}
	// The mark that faces the most others: the duel starts there.
	static int openest() {
		int best = 1, most = -1;
		for (int i = 1; i < marks(); i++) {
			int32_t a[3], b[3];
			mark(i, a);
			int n = 0;
			for (int k = 1; k < marks(); k++) {
				mark(k, b);
				n += k != i && facing(a, b);
			}
			if (n > most)
				most = n, best = i;
		}
		return best;
	}

	bool is_grail(const goals::item & t) const { return grail_ >= 0 && t.flag_model; }

	wizard & who(int i) { return i == you ? player_ : rival_; }
	const wizard & who(int i) const { return i == you ? player_ : rival_; }
	const ball * balls() const { return balls_; }
	const goals::all & goals() const { return goals_; }
	const hurts::all & hurts() const { return hurts_; }
	const doors::all & doors() const { return doors_; }
	const trains::all & trains() const { return trains_; }
	const chains::all & chains() const { return chains_; }
	const stalk & beanstalk() const { return stalk_; }
	const thorns & thornplant() const { return thorns_; }
	const likeness & clone() const { return double_of_you_; }
	const rift & fissure() const { return rifts_[0]; }
	int starts() const { return starts_; } // how often you have been put somewhere to start
	// Whether the map has each side start from its own base.
	bool bases() const { return spawns_.has(blue) && spawns_.has(red); }
	uint32_t clock() const { return clock_ms_; }
	int open_mark() const { return openest_; } // the mark that faces the most others

	// The world as wizard i's traces see it: with everyone but i.
	// The line of wizard i's from a toward b, one trace of hop's through the map and the bodies alike: whether it met something,
	// where, into b, and whom, or nobody for the map: the other wizard, or a plant of yours. The dead are in nobody's way.
	bool trace(int i, const int32_t a[3], int32_t b[3], int & whom, int32_t * normal = nullptr) { // and the way out of it, Q14
		bool body = false;
		const bool planted = i == you && (stalk_.there || thorns_.there); // the bot's body is out of the way as it is, dead
		const bool met = who(1 - i).dead && !planted ? mover::probe_level(seen_by(i), a, b, normal) : mover::probe(seen_by(i), a, b, &body, normal);
		whom = body ? body_at(b, 1 - i) : nobody;
		return met;
	}
	// The line from w's eye the way it aims, dir, and reach off at most.
	bool trace_aim(const wizard & w, int32_t reach, int32_t dir[3], int32_t end[3], int & whom) {
		int32_t from[3];
		w.eye(from);
		w.aim(dir);
		for (int i = 0; i < 3; i++)
			end[i] = from[i] + along(dir[i], reach);
		return trace(w.id, from, end, whom);
	}
	// Whose body a line has just met at at: hop doesn't say, but it stops a line a hair off what it meets. A plant's, or other.
	int body_at(const int32_t at[3], int other) const {
		const auto in = [&](const plant_root & p, int32_t wide, int32_t tall) {
			const int32_t half = units(wide) / 2 + unit / 8, up = at[1] - p.foot[1];
			return p.there && abs(at[0] - p.foot[0]) <= half && abs(at[2] - p.foot[2]) <= half && up >= -unit / 8 && up <= units(tall) + unit / 8;
		};
		if (in(thorns_, thorns::plants::SIZE, thorns::plants::HEIGHT))
			return the_thorns;
		if (in(stalk_, stalk::rules::TRUNK, stalk_.tall * stalk::rules::SEGMENT)) {
			const int part = (at[1] - stalk_.foot[1]) / units(stalk::rules::SEGMENT);
			return the_stalk + (part < stalk_.tall ? part : stalk_.tall - 1);
		}
		return other;
	}
	// What a line met, hurt: a wizard, unless they are by's friend; a plant, whosever.
	void wound(int whom, int32_t damage, wizard & by, harm does = harm::PHYSICAL) {
		if (whom < wizards)
			hurt(who(whom), damage, by, does);
		else if (whom == the_thorns)
			thorns_.health.hurt(damage);
		else
			stalk_.parts[whom - the_stalk].hurt(damage);
	}
	// Whether what w holds can be cast now (Weapon.can_fire). If not it has said so.
	bool ready(const wizard & w) {
		switch (w.weapon().is) {
		case wizards::CLONE:
			return double_of_you_.spell.ready();
		case wizards::BEANSTALK:
			return stalk_.hands.ready();
		case wizards::THORNPLANT:
			return thorns_.hands.ready();
		default:
			return true;
		}
	}
	int32_t thorn_price() { return thorns_.hands.price(); }
	void let_go() { stalk_.hands.let_go(); }
	void tell(const char * said) { say(said, you); }
	// A spore of a thornplant's.
	void spit(const int32_t from[3], const int32_t dir[3]) {
		dart & d = shots::free_of(darts_);
		d.world = this;
		d.owner = you;
		d.mind.body = &d;
		d.mind.kind = bolt::SPORE;
		d.as = dart::spore;
		d.does = harm::DEATH;
		for (int i = 0; i < 3; i++) {
			d.was[i] = d.pos[i] = from[i] + along(dir[i], 900); // clear of the plant
			d.vel[i] = along(dir[i], d.mind.pace());
		}
	}
	// How fast w goes along dir (Q14), thousandths of a metre a second.
	int32_t so_fast(wizard & w, const int32_t dir[3]) {
		int64_t so = 0;
		for (int k = 0; k < 3; k++)
			so += int64_t(moving(w).velocity[k].raw) * dir[k] >> 14;
		return static_cast<int32_t>(so * 1000 / metre);
	}
	void fool(bool now) { rival_.fooled = now && !rival_.dead && !alone_; }
	walk_player::player_world & seen_by(int i) { return i == you ? *walk::world() : rival_.body.world; }

	// w casts what it holds, which it has paid for.
	void cast(wizard & w) {
		using bolts = bolt::rules<dart>;
		int32_t from[3], dir[3], right[3], up[3];
		const auto muzzle = [&](int32_t below = 0) { // Combat.get_spawn_pos
			w.eye(from);
			w.aim(dir);
			from[1] -= 8 * unit + below;
			for (int i = 0; i < 3; i++)
				from[i] += space::mul(48 * unit, dir[i]);
		};
		muzzle();
		w.across(right, up);
		if (w.id == bot)
			quiet_ms_ = 0;
		const auto aside = [&](int32_t to_right, int32_t to_up) { // thousandths of a metre
			for (int i = 0; i < 3; i++)
				from[i] += along(right[i], to_right) + along(up[i], to_up);
		};
		switch (w.weapon().is) {
		case wizards::FIREBALL:
			loose(shots::free_of(balls_), w, from, dir, fireball::rules<ball>::SPEED);
			break;
		case wizards::MISSILE:
		case wizards::DOUBLE_MISSILE:
			aside(w.right_hand ? bolts::SIDE : -bolts::SIDE, 0);
			w.right_hand = !w.right_hand && w.weapon().is == wizards::DOUBLE_MISSILE;
			throw_dart(w, bolt::MAGIC, w.weapon().missile == harm::DEATH ? dart::poison : dart::plain, w.weapon().missile, from, dir);
			break;
		case wizards::MIND_MISSILE:
			aside(-bolts::SIDE, 0);
			throw_dart(w, bolt::MIND, dart::violet, harm::PHYSICAL, from, dir);
			break;
		case wizards::ICE_POKE: {
			const int32_t middle[3] = { from[0], from[1], from[2] };
			for (int k = 0; k < bolt::SHARDS; k++) {
				const int turn = k * 1024 / bolt::SHARDS;
				memcpy(from, middle, sizeof from);
				aside(space::mul(bolts::SHARD_RING, space::cos1024(turn)), space::mul(bolts::SHARD_RING, space::sin1024(turn)));
				throw_dart(w, bolt::SHARD, dart::ice, harm::ICE, from, dir);
			}
			break;
		}
		case wizards::THORNBLAST:
			pellets_of(w, pellets::THORNS, dir, right, up);
			break;
		case wizards::PEBBLEBLAST:
			pellets_of(w, pellets::PEBBLES, dir, right, up);
			break;
		case wizards::FREEZE_RAY:
			pulse(w, ray::FREEZE, harm::ICE);
			break;
		case wizards::LIFE_RAY:
			pulse(w, ray::LIFE, harm::PHYSICAL);
			break;
		case wizards::DEATH_RAY:
			pulse(w, ray::DEATH, harm::DEATH);
			break;
		case wizards::LIGHTNINGBOLT:
			zap(w);
			break;
		case wizards::FLAMELICK:
			burst_of(w, burst::FLAME, harm::FIRE);
			break;
		case wizards::UPDRAFT:
			burst_of(w, burst::UPDRAFT, harm::PHYSICAL);
			break;
		case wizards::FORCE_BLAST:
			force_of(w);
			break;
		case wizards::COMET:
			call_comet(w);
			break;
		case wizards::SKULL:
		case wizards::BIRD: {
			hunter & h = shots::free_of(hunters_);
			loose(h, w, from, dir, 0);
			memcpy(h.way, dir, sizeof h.way);
			h.set_out(w.weapon().is == wizards::SKULL ? seeker::SKULL : seeker::BIRD);
			break;
		}
		case wizards::ROLLING_STONE: {
			using stones = rolling_stone::rules<boulder>;
			w.lob(stones::SPEED, stones::GRAVITY);
			muzzle(units(stones::GIRTH));
			loose(shots::free_of(boulders_), w, from, dir, stones::SPEED);
			break;
		}
		case wizards::LEVITATE:
			if (w.begins)
				push(w, straight_up, hold::rules<wizard>::LEVITATE_LIFT);
			break;
		case wizards::SACRIFICE:
			sacrifice(w);
			break;
		case wizards::GRIMFEAST:
			grimfeast(w);
			break;
		case wizards::BEAR_SPELL:
			w.beast.turn();
			break;
		case wizards::FISSURE: {
			rift & r = shots::free_of(rifts_);
			r.world = this;
			r.owner = static_cast<int8_t>(w.id);
			r.mind.body = &r;
			memcpy(r.way, dir, sizeof r.way);
			for (int i = 0; i < 3; i++)
				r.was[i] = r.pos[i] = w.pos[i] + along(dir[i], rift_rules::BEFORE);
			w.rooted_ms = rift_rules::STOPS_FOR;
			break;
		}
		case wizards::SPOTBOLT: {
			using charges = charge::rules<wizard>;
			const int met = aim_beam(w, charges::RANGE);
			w.ray.of = wizards::SPOTBOLT;
			w.ray.left_ms = beam::strike_for;
			if (met != nobody)
				wound(met, w.power.harm_of(w.charged), w, harm::LIGHTNING);
			for (int i = 0; i < 3; i++)
				w.ray.end[i] -= along(dir[i], 800); // it shows this side of what it struck, crooked as it is
			platform::play_voice("thunder");
			break;
		}
		case wizards::CLONE:
			double_of_you_.spell.cast(false);
			break;
		case wizards::BEANSTALK:
			stalk_.hands.cast();
			break;
		case wizards::THORNPLANT:
			w.spends = thorns_.hands.cast();
			break;
		default: // not here (spells.h), so not held
			break;
		}
	}

	// A shotgun spell of w's, who aims along dir.
	void pellets_of(wizard & w, pellets::Kind kind, const int32_t dir[3], const int32_t right[3], const int32_t up[3]) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by;
			dart::look as;
			const int32_t *dir, *right, *up;
			int32_t from[3], hand[3]; // the eye, and where the light of them is from
			int32_t hole[3]; // where the last met something, just off it
			bool holed;
			real stray(real most) { return world.luck(-most, most); }
			bool pellet(real to_right, real to_up, real reach, real damage) {
				int32_t way[3], to[3];
				for (int i = 0; i < 3; i++) {
					way[i] = dir[i] + (right[i] * to_right + up[i] * to_up) / 1000;
					to[i] = from[i] + along(way[i], reach);
				}
				int on;
				holed = world.trace(by.id, from, to, on);
				if (!holed)
					return false;
				world.show_shot(hand, to, as);
				if (on != nobody)
					world.wound(on, damage, by);
				for (int i = 0; i < 3; i++)
					hole[i] = to[i] - along(way[i], 50);
				return on != nobody;
			}
			void splash(real radius, real damage) {
				wizard & other = world.who(1 - by.id);
				if (holed && !other.dead && near(hole, other.pos, radius) && world.open(hole, other))
					world.hurt(other, damage, by);
			}
		};
		body gun { *this, w, kind == pellets::THORNS ? dart::thorn : dart::pebble, dir, right, up, {}, {}, {}, false };
		w.eye(gun.from);
		for (int i = 0; i < 3; i++)
			gun.hand[i] = gun.from[i] + along(dir[i], 1000) - along(right[i], 300);
		gun.hand[1] -= metre * 3 / 10;
		on<pellets::rules>(gun).cast(kind);
	}
	void show_shot(const int32_t from[3], const int32_t at[3], dart::look as) { memcpy(show_puff(at, as).hand, from, sizeof dart::hand); }

	// A burst's light at at.
	dart & show_puff(const int32_t at[3], dart::look as) {
		dart & d = shots::free_of(darts_);
		d.flying = false;
		d.burst = true;
		d.as = as;
		memcpy(d.pos, at, sizeof d.pos);
		memcpy(d.was, at, sizeof d.was);
		return d;
	}

	// Combat.apply_aoe_damage: by's blast at at, or nobody's, the same for all it reaches but spared.
	void blast(const int32_t at[3], int by, int32_t damage, int32_t radius, harm does, int spared = nobody) {
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			if (i != spared && !w.dead && near(at, w.pos, radius) && open(at, w))
				hurt(w, damage, by == nobody ? w : who(by), does);
		}
		const auto reaches = [&](const int32_t p[3]) { return near(at, p, radius) && mover::clear_line(*walk::world(), at, p); };
		int32_t p[3] = { thorns_.foot[0], thorns_.foot[1] + units(thorns::plants::FROM), thorns_.foot[2] };
		if (thorns_.there && reaches(p))
			wound(the_thorns, damage, player_);
		for (int i = 0; stalk_.there && i < stalk_.tall; i++) {
			memcpy(p, stalk_.foot, sizeof p);
			p[1] += units(stalk::rules::SEGMENT * i + stalk::rules::SEGMENT / 2);
			if (reaches(p))
				wound(the_stalk + i, damage, player_);
		}
	}

	// Combat.apply_aoe_knockback: w away from at, at speed there and nothing radius off. Up by lift of what it goes away, if there is any, and then
	// no faster that way for having been so already. False if it isn't there, or not in the open.
	bool shove(wizard & w, const int32_t at[3], int32_t speed, int32_t radius, int32_t lift = 0) {
		int32_t dir[3] {};
		const int64_t r = units(radius), d = way_to(at, w.pos, dir);
		if (w.dead || d > r || !open(at, w))
			return false;
		if (d <= metre / 100) // from right in the middle there is no way out but up
			dir[0] = dir[2] = 0, dir[1] = 1 << 14;
		const int32_t give = static_cast<int32_t>(speed * (r - d) / r); // thousandths of a metre a second
		if (lift)
			launch(w, dir, (1 << 14) * lift / 1000, give);
		else
			push(w, dir, give);
		return true;
	}
	// w pushed along dir (Q14), up by so much more of it: so fast, less what it goes that way already.
	void launch(wizard & w, const int32_t dir[3], int32_t lift, int32_t speed) {
		int32_t up[3] = { dir[0], dir[1] + lift, dir[2] };
		if (to_unit(up) > 1 << 7)
			push(w, up, speed - so_fast(w, up));
		else // the two all but cancel
			push(w, dir, speed);
	}
	void push(wizard & w, const int32_t dir[3], int32_t speed) {
		const int32_t vel[3] = { along(dir[0], speed), along(dir[1], speed), along(dir[2], speed) };
		push(w, vel);
	}

	pmove::player & moving(wizard & w) { return w.id == you ? walk::body() : rival_.body.mover; }

	// w, on the way it is going, by speed, if that is faster than from.
	void kick(wizard & w, int32_t speed, int32_t from) {
		const pmove::player & p = moving(w);
		int32_t dir[3];
		if (way_of(p.velocity[0].raw, p.velocity[1].raw, p.velocity[2].raw, dir) > units(from))
			push(w, dir, speed);
	}

	// Another's shots within radius of w and in the open, away from it.
	template <class Shot, int N> void deflect(const wizard & w, Shot (&all)[N], int32_t speed, int32_t radius) {
		const int64_t r = units(radius);
		for (Shot & s : all) {
			if (!s.flying || s.owner == w.id)
				continue;
			int32_t dir[3];
			const int64_t d = way_to(w.pos, s.pos, dir);
			if (d > r || d < metre / 10 || !mover::clear_line(*walk::world(), w.pos, s.pos))
				continue;
			const int32_t give = static_cast<int32_t>(speed * (r - d) / r);
			for (int k = 0; k < 3; k++)
				s.vel[k] += along(dir[k], give);
			if constexpr (requires { s.turned_aside(); })
				s.turned_aside();
		}
	}
	void deflect(const wizard & w, int32_t speed, int32_t radius) {
		deflect(w, balls_, speed, radius);
		deflect(w, darts_, speed, radius);
		deflect(w, hunters_, speed, radius);
		deflect(w, boulders_, speed, radius);
	}

	// What is at at, on the map, used by w from afar.
	void press(const int32_t at[3], const wizard & w) { doors_.use(at, w.side); }

	int32_t luck(int32_t from, int32_t to) { return luck_.roll(from, to); }

	// Whether nothing of the map is between a blast at at and w's middle (Combat.los_blocked).
	bool open(const int32_t at[3], const wizard & w) { return mover::clear_line(*walk::world(), at, w.pos); }

	void push(wizard & w, const int32_t vel[3]) {
		if (w.id == you && !loop::flying())
			walk::push(vel);
		else if (w.id == bot)
			for (int i = 0; i < 3; i++)
				rival_.body.mover.velocity[i] += pmove::F::from_raw(vel[i]);
	}

	void hurt(wizard & w, int32_t damage, wizard & by, harm does = harm::PHYSICAL) {
		if (w.dead || (by.side == w.side && &by != &w))
			return;
		quiet_ms_ = 0;
		if (w.id == bot)
			fool(false);
		w.ails.fall_ill(w.ails.left_by(static_cast<int>(does))); // StatusSystem.on_damage_dealt
		w.health -= damage;
		if (w.health > 0)
			return;
		w.health = 0;
		w.dead = true;
		w.dead_ms = 0;
		w.ails.clear_all();
		w.trig.clear();
		w.trigger_down = false;
		w.over();
		w.remains = damage <= vitals::rules<stalk>::BURSTS_OVER;
		if (!w.remains)
			show_puff(w.pos, dart::gore);
		w.show(anims::die);
		if (&by != &w)
			by.kills++;
		said_ms_ = respawn_ms;
		if (w.id == you)
			loop::hold_still(true);
		else
			mover::park(rival_.body);
	}

	// The frame's sprites (app::sprites): the lights of pickups and flags, the flags and the bot, then what flies, then your hand.
	int visible(const int32_t eye[3], int32_t a, sprites::item * out) const {
		// The pickups the map has only a model for: a light where each is and a glow round it, in the colour of the
		// team it is for.
		int n = 0;
		for (int i = 0; i < goals_.count() && n < 2 * max_lights; i++) {
			const goals::goal & p = goals_.at(i);
			if (!p.shown || p.brush || !p.mind.by_touch)
				continue;
			int32_t at[3];
			p.in.middle(at);
			n = light_of(at, p.team_no, 0x3E79, 0xCFFF, out, n);
		}
		// The flags, grails here, each with a light of its team's colour over it; one that isn't a grail, the light alone.
		int32_t foot[goals::all::max_items][3];
		for (int i = 0; i < goals_.num_items(); i++) {
			const goals::item & t = goals_.item_at(i);
			space::between(t.was, t.pos, a, foot[i]);
			if (!t.shown || t.carrier == you) // yours trails at your back
				continue;
			const int32_t at[3] = { foot[i][0], foot[i][1] + metre * 8 / 5, foot[i][2] };
			n = light_of(at, t.owned_by, 0xFE60, 0xFFF4, out, n);
		}
		// The bodies, by how far they are.
		sprites::draw_list<wizards + goals::all::max_items + max_hunters + max_boulders + 3> list(eye); // and your plants, and your likeness
		for (int i = 0; i < goals_.num_items(); i++)
			if (goals_.item_at(i).shown && is_grail(goals_.item_at(i)))
				list.add(grail_, 0, 0, foot[i]);
		for (const hunter & h : hunters_)
			if (const int sheet = h.mind.kind == seeker::SKULL ? skull_ : bird_; h.flying && sheet >= 0) {
				int32_t at[3];
				space::between(h.was, h.pos, a, at);
				at[1] -= h.mind.kind == seeker::SKULL ? skulls_middle : birds_middle;
				list.add(sheet, [&] { return sprites::column_of(sheet, anims::idle, h.age_ms, false); }, yaw_of(h.way[0], h.way[2]), at);
			}
		for (const boulder & b : boulders_)
			if (b.flying && stone_ >= 0) {
				int32_t at[3];
				space::between(b.was, b.pos, a, at);
				at[1] += units(rolling_stone::rules<boulder>::GIRTH) - stones_middle;
				list.add(stone_, [&] { return sprites::column_of(stone_, anims::idle, b.age_ms, false); }, yaw_of(b.vel[0], b.vel[2]), at);
			}
		if (sheet_ >= 0 && !alone_ && (!rival_.dead || rival_.remains)) {
			int32_t feet[3];
			space::between(rival_.was, rival_.pos, a, feet);
			feet[1] -= mover::body_feet;
			list.add(sheet_, sprites::column_of(sheet_, rival_.anim, rival_.anim_ms, rival_.anim >= anims::staff), rival_.yaw8 >> 8, feet);
		}
		if (const likeness & l = double_of_you_; l.there && double_ >= 0 && (l.mind.age < likeness_rules::WHOLE_FOR || clock_ms_ / 50 % 2)) { // it flickers as it goes
			int32_t feet[3];
			space::between(l.was, l.pos, a, feet);
			feet[1] -= mover::body_feet;
			list.add(double_, [&] { return sprites::column_of(double_, anims::run, static_cast<uint32_t>(l.mind.age)); }, l.yaw, feet);
		}
		if (const int sheet = thorns_sheet_[thorns_.mind.level]; thorns_.there && sheet >= 0)
			list.add(sheet, [&] { return sprites::column_of(sheet, thorns_.shows(), static_cast<uint32_t>(thorns_.shows_ms), thorns_.shows() != anims::idle); }, thorns_.yaw, thorns_.foot);
		// The stalk's segments that may be in view, [low, high): looking up at it, its foot is behind you. What is in view of a line is
		// all in one piece.
		const auto segment = [this](int k, int32_t at[3]) {
			memcpy(at, stalk_.foot, sizeof stalk_.foot);
			at[1] += units(k * stalk::rules::SEGMENT);
			return sprites::in_view(stalks_, at);
		};
		int32_t lowest[3];
		int low = 0, high = stalk_.there && stalks_ >= 0 ? stalk_.tall : 0;
		while (low < high && !segment(low, lowest))
			low++;
		for (int32_t at[3]; low < high && !segment(high - 1, at);)
			high--;
		if (low < high)
			list.add(stalks_, 0, 0, lowest);
		const int listed = list.onto(out + n);
		n += listed;
		// The stalk is as good as at one distance from bottom to top: its segments go where it does.
		for (int i = n - listed; i < n; i++)
			if (low < high && out[i].sheet == stalks_) {
				memmove(out + i + high - low, out + i + 1, sizeof *out * static_cast<unsigned>(n - i - 1));
				const sprites::item one = out[i];
				for (int k = low; k < high; k++) {
					sprites::item & o = out[i + k - low] = one;
					segment(k, o.feet);
					o.dir = static_cast<uint8_t>((one.dir + 3 * k) % sprites::dirs); // each turned another way
				}
				n += high - low - 1;
				break;
			}
		n = rift_of(rifts_[0], a, out, n);
		for (int i = 0; i < wizards; i++)
			n = beam_of(who(i), eye, a, out, n);
		// What ails the bot, a light on it: fire's, poison's, frost's.
		static constexpr uint16_t ailing[] = { 0, 0x4FE6, 0xFC40, 0x7E7F };
		for (int s = ailments::POISON; s <= ailments::FROSTED; s++)
			if (rival_.ailing(s)) {
				int32_t at[3];
				space::between(rival_.was, rival_.pos, a, at);
				at[1] += (s - ailments::BURNING) * metre / 2;
				out[n++] = sprites::spot_item(at, metre * 2 / 5, ailing[s], true, 170);
			}
		for (const ball & b : balls_)
			n = fire_of(b, 1, a, out, n);
		for (const meteor & m : comets_)
			n = fire_of(m, 2, a, out, n);
		for (const hunter & h : hunters_)
			if (h.burst)
				n = fire_of(h, 1, a, out, n);
			else if (h.flying && h.mind.kind == seeker::SKULL && h.age_ms >= 50) { // its trail
				const int32_t behind[3] = { h.was[0] - h.vel[0] / 32, h.was[1] - h.vel[1] / 32, h.was[2] - h.vel[2] / 32 };
				out[n++] = sprites::spot_item(behind, metre / 4, 0x9A7C, true, 120); // PLAIN_COLOR
			}
		for (const dart & d : darts_)
			if (n + 4 <= max_visible) // a dart's three, and the hand
				n = light_of(d, a, out, n);
		const int hand = player_.beast.is_bear ? bears_hand_ : hand_[player_.held];
		if (hand >= 0 && !player_.dead && !player_.hidden()) {
			sprites::item & o = out[n++];
			o = sprites::item {};
			o.sheet = static_cast<int16_t>(hand);
			const bool busy = player_.acting();
			const bool charging = player_.power.charging; // (render_sprites.gd)
			const anims::anim charge = player_.power.time < charge::rules<wizard>::WHOLE_AT ? anims::run : anims::staff;
			o.column = static_cast<int16_t>(sprites::column_of(hand, charging ? charge : busy ? player_.anim : anims::idle,
			    charging ? static_cast<uint32_t>(player_.power.time) : busy ? player_.anim_ms : 0, busy && !charging));
		}
		return n;
	}

	// The HUD: your health, mana and spell; over them, after a death, the score.
	int caption(caption::rows & out, int rows_max) const {
		char num[12];
		int n = 0;
		rows_max = rows_max < caption::max_rows ? rows_max : caption::max_rows;
		if (told_ms_ && rows_max > 1) {
			n = caption::page(told_, rows_max - 1, 0, 1, out);
		} else if (said_ms_ && rows_max > 1) {
			char * p = hud::cat(out[n++], player_.dead ? "YOU DIED  " : "THE BOT DIED  ");
			if (!alone_) {
				p = hud::cat(p, hud::itoa(player_.kills, num)); // below 0, for a fall
				hud::cat(hud::cat(p, " - "), hud::itoa(rival_.kills, num));
			}
		} else if (const bool scored = goals_.flags() || chains_.scores(); (scored || player_.ailing() || player_.hidden() || stalk_.there || thorns_.there) && rows_max > 1) {
			// The score; and what ails you, and whether you carry, so far as there is room.
			char * p = out[n++];
			*p = 0;
			if (scored) {
				p = hud::cat(hud::cat(p, "BLUE "), hud::utoa(static_cast<uint32_t>(goals_.score[blue]), num));
				p = hud::cat(hud::cat(p, "  RED "), hud::utoa(static_cast<uint32_t>(goals_.score[red]), num));
			}
			const auto add = [&](bool so, const char * what) {
				const bool first = p == out[n - 1];
				if (so && p - out[n - 1] + strlen(what) + (first ? 0 : 2) <= caption::cols)
					p = hud::cat(first ? p : hud::cat(p, "  "), what);
			};
			add(player_.hidden(), "HIDDEN");
			add(player_.ailing(ailments::BURNING), "BURNING");
			add(player_.ailing(ailments::FROSTED), "FROZEN");
			add(player_.ailing(ailments::POISON), "POISONED");
			add(goals_.carried_by(you), "CARRYING");
			char plant[16];
			hud::cat(hud::cat(plant, "THORNS "), hud::itoa((thorns_.health.health + 999) / 1000, num));
			add(thorns_.there, plant);
			hud::cat(hud::cat(plant, "STALK "), hud::itoa((stalk_.weakest() + 999) / 1000, num));
			add(stalk_.there, plant);
		}
		char * p = hud::cat(out[n++], "HP ");
		p = hud::cat(p, hud::utoa(static_cast<uint32_t>((player_.health + 999) / 1000), num));
		p = hud::cat(hud::cat(p, "  MANA "), hud::utoa(static_cast<uint32_t>(player_.mana / 1000), num));
		hud::cat(hud::cat(p, "  "), spells::name_of(player_.weapon()));
		return n;
	}

	// Everything a tick can change, for one machine to be held against another.
	uint64_t hash() const {
		uint64_t h = 14695981039346656037ull;
		auto mix = [&](int64_t v) __attribute__((noinline)) { // unrolled at each use this took 3 KB of the stack, more than the game does
			for (int i = 0; i < 8; i++, v >>= 8)
				h = (h ^ static_cast<uint8_t>(v)) * 1099511628211ull;
		};
		for (int i = 0; i < wizards; i++) {
			const wizard & w = who(i);
			for (int k = 0; k < 3; k++)
				mix(w.pos[k]);
			mix(w.yaw8), mix(w.pitch8), mix(w.health), mix(w.mana), mix(w.dead_ms), mix(w.kills), mix(w.held), mix(w.trig.cooldown_ms);
			if (w.ray.left_ms)
				mix(w.ray.end[0]), mix(w.ray.end[1]), mix(w.ray.end[2]), mix(w.ray.left_ms);
			if (w.lasting.paid || w.beast.is_bear || w.remains)
				mix(w.lasting.paid), mix(w.beast.is_bear), mix(w.beast.wait), mix(w.remains);
			if (w.ailing())
				mix(w.ails.poisoned), mix(w.ails.burn_left), mix(w.ails.frost_left), mix(w.ails.dot_wait);
		}
		for (int i = 0; i < goals_.count(); i++)
			if (!goals_.at(i).shown)
				mix(i), mix(goals_.at(i).mind.reset_left);
		for (int i = 0; i < goals_.num_items(); i++) {
			const goals::item & t = goals_.item_at(i);
			if (t.mind.moved)
				mix(i), mix(t.pos[0]), mix(t.pos[1]), mix(t.pos[2]), mix(t.carrier), mix(t.mind.lie_left);
		}
		mix(goals_.score[blue]), mix(goals_.score[red]);
		chains_.hash(mix);
		for (int i = 0; i < brushes::now.count; i++)
			if (brushes::now.list[i].is->is("func_wall_toggle"))
				mix(brushes::now.list[i].shown);
		for (int i = 0; i < trains_.count(); i++)
			for (int32_t v : trains_.at(i).at)
				mix(v);
		for (int i = 0; i < spawns_.count(); i++)
			mix(spawns_.active(i));
		for (const meteor & m : comets_)
			if (m.flying || m.burst)
				mix(m.pos[0]), mix(m.pos[1]), mix(m.pos[2]), mix(m.age_ms);
		for (int i = 0; i < doors_.count(); i++)
			if (doors_.opened(i))
				mix(i), mix(doors_.opened(i));
		for (const ball & b : balls_)
			if (b.flying || b.burst)
				mix(b.pos[0]), mix(b.pos[1]), mix(b.pos[2]), mix(b.age_ms);
		for (const dart & d : darts_)
			if (d.flying || d.burst)
				mix(d.pos[0]), mix(d.pos[1]), mix(d.pos[2]), mix(d.age_ms);
		for (const hunter & h : hunters_)
			if (h.flying || h.burst)
				mix(h.pos[0]), mix(h.pos[1]), mix(h.pos[2]), mix(h.age_ms), mix(h.mind.leaving);
		for (const boulder & b : boulders_)
			if (b.flying)
				mix(b.pos[0]), mix(b.pos[1]), mix(b.pos[2]), mix(b.vel[1]), mix(b.age_ms);
		if (const rift & r = rifts_[0]; r.flying)
			mix(r.pos[0]), mix(r.pos[1]), mix(r.pos[2]), mix(r.age_ms);
		if (const likeness & l = double_of_you_; l.there)
			mix(l.pos[0]), mix(l.pos[2]), mix(l.mind.age), mix(rival_.fooled);
		if (player_.power.charging)
			mix(player_.power.time);
		if (stalk_.there)
			mix(stalk_.foot[0]), mix(stalk_.foot[1]), mix(stalk_.foot[2]), mix(stalk_.tall), mix(stalk_.weakest());
		if (thorns_.there)
			mix(thorns_.foot[0]), mix(thorns_.foot[1]), mix(thorns_.foot[2]), mix(thorns_.mind.level), mix(thorns_.health.health), mix(thorns_.shows_ms);
		return h;
	}

private:
	uint32_t clock_ms_ = 0, said_ms_ = 0, quiet_ms_ = 0;
	uint32_t told_ms_ = 0;
	char told_[80] {}; // the map's last words to you
	int sheet_ = -1, grail_ = -1, skull_ = -1, bird_ = -1, stone_ = -1, bears_hand_ = -1, double_ = -1, stalks_ = -1, thorns_sheet_[thornplant::LEVELS] {}, hand_[sizeof wizards::wizard::carries / sizeof(wizards::weapon)] {};
	wizard player_;
	rival rival_;
	ball balls_[max_balls];
	dart darts_[max_darts];
	goals::all goals_;
	hurts::all hurts_;
	doors::all doors_;
	trains::all trains_;
	spawns::all spawns_;
	chains::all chains_;
	meteor comets_[max_comets];
	hunter hunters_[max_hunters];
	boulder boulders_[max_boulders];
	rift rifts_[1]; // it is over before its caster can cast another
	likeness double_of_you_;
	stalk stalk_;
	thorns thorns_;
	bool respawn_all_ = false;
	int starts_ = 0;

	// What the map's chains have it do (chains.h's game).
	void say(const char * said, int about) override {
		words::say(said, about == you ? "You" : "The bot", told_, sizeof told_);
		told_ms_ = told_for;
	}
	// By its file's name in the resource pack, where that has it; from somewhere, as far as you would hear it.
	void sound(const char * path, const int32_t * at) override {
		if (at && space::distance(player_.pos, at, false) > 768 * int64_t(unit))
			return;
		const char * from = strrchr(path, '/');
		from = from ? from + 1 : path;
		char name[16] {};
		for (int i = 0; i < 15 && from[i] && from[i] != '.'; i++)
			name[i] = from[i];
		platform::play_voice(name);
	}
	void comet(int on) override {
		for (const meteor & m : comets_)
			if (m.flying && m.owner == nobody && m.hunted == on)
				return;
		if (!who(on).dead)
			drop_comet(on, nobody);
	}
	// A comet of by's, or nobody's, on wizard on.
	void drop_comet(int on, int by) {
		meteor & m = shots::free_of(comets_);
		m.world = this;
		m.owner = static_cast<int8_t>(by);
		m.hunted = on;
		m.mind.body = &m;
		memcpy(m.pos, who(on).pos, sizeof m.pos);
		m.pos[1] += units(comet::rules<meteor>::SKY);
		memcpy(m.was, m.pos, sizeof m.was);
	}
	void remove_plants() override {
		stalk_.felled();
		thorns_.fall();
	}
	void respawn_all() override { respawn_all_ = true; } // once the tick is over: a script asks for each player
	void score(int whom, int32_t points) override { who(whom).kills += points; }
	int32_t roll(int32_t from, int32_t to) override { return luck_.roll(from, to < from ? from : to); }

	// You, the use key pressed: what you look at, if it is near.
	void use() {
		int32_t from[3], dir[3], to[3];
		player_.eye(from);
		player_.look(dir);
		for (int i = 0; i < 3; i++)
			to[i] = from[i] + space::mul(use_range, dir[i]);
		if (mover::probe_level(*walk::world(), from, to))
			doors_.use(to, player_.side);
	}

	// A shot of w's, on its way from from along dir at speed.
	template <class Shot> Shot & loose(Shot & s, const wizard & w, const int32_t from[3], const int32_t dir[3], int32_t speed) {
		s.world = this;
		s.owner = static_cast<int8_t>(w.id);
		s.mind.body = &s;
		// From the eye to there first, or it would begin beyond whoever, or whatever wall, is nearer: it stops just short of them.
		int32_t eye[3];
		int whom;
		w.eye(eye);
		memcpy(s.pos, from, sizeof s.pos);
		trace(w.id, eye, s.pos, whom);
		memcpy(s.was, s.pos, sizeof s.was);
		for (int i = 0; i < 3; i++)
			s.vel[i] = along(dir[i], speed);
		return s;
	}
	void throw_dart(const wizard & w, bolt::Kind kind, dart::look as, harm does, const int32_t from[3], const int32_t dir[3]) {
		dart & d = shots::free_of(darts_);
		d.mind.kind = kind;
		d.as = as;
		d.does = does;
		loose(d, w, from, dir, d.mind.pace());
	}

	template <class Shot, int N> static void clear(Shot (&all)[N]) {
		for (Shot & s : all)
			s = Shot {};
	}
	// Nothing flies, and nothing of yours stands or runs about.
	void clear() {
		clear(balls_);
		clear(darts_);
		clear(comets_);
		clear(hunters_);
		clear(boulders_);
		clear(rifts_);
		player_.still = false;
		double_of_you_ = likeness {};
		double_of_you_.world = this;
		double_of_you_.mind.body = double_of_you_.spell.body = &double_of_you_;
		stalk_.clear(this);
		thorns_.clear(this);
	}

	// w's spot bolt as it charges, and where it would strike now.
	void charge_on(wizard & w, uint32_t ms) {
		using charges = charge::rules<wizard>;
		w.power.think(static_cast<int32_t>(ms), charges::BACKFIRES_AT);
		if (!w.power.charging)
			return;
		memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
		w.take_aim(INT32_MAX);
		aim_beam(w, charges::RANGE);
		if (w.power.time <= static_cast<int32_t>(ms))
			memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
		if (w.power.time >= charges::CRACKLES_AT && !w.sung_ms) {
			platform::play_voice("lightningzap");
			w.sung_ms = 500;
		}
	}

	// One pulse of a ray of w's: there at once.
	void pulse(wizard & w, ray::Kind kind, harm does) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by;
			int on;
			harm does;
			void strike(real damage) { world.wound(on, damage, by, does); }
			void mend(real health) { world.who(on).heal(health, true); } // a friend
			void feed(real health) { by.heal(health, true); }
		};
		using rays = ray::rules<body>;
		const int met = throw_beam(w, rays::REACH, w.spell().show_ms);
		if (met == nobody)
			return;
		body what { *this, w, met, does };
		on<ray::rules>(what).land(kind, met < wizards && w.side == who(met).side, false); // it is all one box: there is no head to it
	}
	// A bolt of lightning of w's: there at once too.
	void zap(wizard & w) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by;
			int on;
			void strike(real damage) { world.wound(on, damage, by, harm::LIGHTNING); }
		};
		using bolts = lightning_bolt::rules<body>;
		body what { *this, w, throw_beam(w, bolts::REACH, beam::zap_for) };
		if (what.on == nobody)
			return;
		on<lightning_bolt::rules>(what).land(false);
	}
	// A beam of what w holds, to show for so long. Whom it met.
	int throw_beam(wizard & w, int32_t reach, uint32_t show_ms) {
		const int met = aim_beam(w, reach);
		if (!w.ray.left_ms || w.ray.of != w.weapon().is)
			memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
		w.ray.of = w.weapon().is;
		w.ray.left_ms = show_ms;
		return met;
	}
	// Where w's aim meets something, reach off at most: there w's beam ends. Whom it met.
	int aim_beam(wizard & w, int32_t reach) {
		int32_t dir[3];
		int met;
		w.ray.met = trace_aim(w, reach, dir, w.ray.end, met);
		return met;
	}
	// w's beam, ms on: a ray that is held goes where w looks; any other is over soon.
	void hold_ray(wizard & w, uint32_t ms) {
		beam & r = w.ray;
		if (!r.left_ms)
			return;
		const bool held = w.holds_ray();
		r.left_ms = r.left_ms > ms && (held || r.of == wizards::LIGHTNINGBOLT || r.of == wizards::SPOTBOLT) ? r.left_ms - ms : 0;
		if (!held)
			return;
		using rays = ray::rules<wizard>;
		memcpy(r.was, r.end, sizeof r.was);
		w.take_aim(INT32_MAX);
		aim_beam(w, rays::REACH);
	}

	// A burst of w's, where it aims.
	void burst_of(wizard & w, burst::Kind kind, harm does) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by;
			harm does;
			int32_t at[3];
			void land(real reach) {
				int32_t dir[3];
				int met;
				world.trace_aim(by, reach, dir, at, met);
				for (int i = 0; i < 3; i++)
					at[i] -= along(dir[i], 100); // off what it met
				const bool fire = does == harm::FIRE;
				world.show_puff(at, fire ? dart::flame : dart::gust);
				platform::play_voice(fire ? "flamelick_hit" : "updraft_hit");
			}
			void hurt_near(real damage, real radius) { world.blast(at, by.id, damage, radius, does); }
			void lift(real speed, real up, real radius) {
				for (int i = 0; i < wizards; i++)
					world.shove(world.who(i), at, speed, radius, up);
			}
		};
		body where { *this, w, does, {} };
		on<burst::rules>(where).cast(kind);
	}
	// A force blast of w's, round it.
	void force_of(wizard & w) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by;
			void kick(real speed, real from) { world.kick(by, speed, from); }
			void blow(real speed, real radius, real damage) {
				world.deflect(by, speed, radius);
				wizard & other = world.who(1 - by.id);
				if (!world.shove(other, by.pos, speed, radius))
					return;
				world.show_puff(other.pos, dart::gust);
				world.hurt(other, damage, by);
			}
		};
		body where { *this, w };
		on<force_blast::rules>(where).cast();
	}

	// The archmage's comet: on whom w aims at, if there is anyone.
	void call_comet(const wizard & w) {
		struct body {
			using real = int32_t;
			const wizard & by, & on;
			int32_t from[3], dir[3];
			int32_t foes() const { return on.dead ? 0 : 1; }
			real how_far(int32_t) const { return space::thousandths(space::distance(from, on.pos, false)); }
			real facing(int32_t) const { return cosine(from, dir, on.pos); }
			bool in_sight(int32_t) const { return mover::clear_line(*walk::world(), from, on.pos); }
		};
		body sky { w, who(1 - w.id), {}, {} };
		w.eye(sky.from);
		w.aim(sky.dir);
		const bool found = on<comet_spell::rules>(sky).pick() >= 0;
		if (found)
			drop_comet(sky.on.id, w.id);
		platform::play_voice(found ? "comet_cast" : "comet_miss");
	}

	void sacrifice(wizard & w) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by, & other;
			void show_ring() { world.show_puff(by.pos, dart::halo); }
			int32_t foes_near(real radius) { return !other.dead && near(by.pos, other.pos, radius); }
			void bless(int32_t, real health) { other.heal(health, true); }
			void blind(int32_t) {} // the bot has no screen to go white
			real life_of(int32_t) { return other.health; }
			void wound(int32_t, real damage) { world.hurt(other, damage, by); }
			void perish() { world.hurt(by, by.health, by); }
		};
		body where { *this, w, who(1 - w.id) };
		on<::sacrifice::rules>(where).cast();
	}
	void grimfeast(wizard & w) {
		struct body {
			using real = int32_t;
			wizard & by, & other;
			bool eat(real radius) {
				const bool there = other.dead && other.remains && near(by.pos, other.pos, radius);
				platform::play_voice(there ? "grimfeast" : "comet_miss");
				other.remains = other.remains && !there;
				return there;
			}
			void feast() { by.heal(by.is->health, true); }
		};
		body where { w, who(1 - w.id) };
		on<::grimfeast::rules>(where).cast();
	}

	// w's beam, from its hand: yours is in your view's lower half.
	int beam_of(const wizard & w, const int32_t eye[3], int32_t a, sprites::item * out, int n) const {
		const beam & r = w.ray;
		if (w.power.charging && r.met) { // where it would strike: from yellow to red, and at the end it flashes
			using charges = charge::rules<wizard>;
			int32_t at[3];
			space::between(r.was, r.end, a, at);
			const int32_t t = w.power.time, left = t < charges::BACKFIRES_AT ? charges::BACKFIRES_AT - t : 0;
			const uint16_t green = static_cast<uint16_t>((t >= charges::FLASHES_AT && t / 100 % 2 ? 0 : 57) * left / charges::BACKFIRES_AT);
			out[n++] = sprites::spot_item(at, metre / 5, static_cast<uint16_t>(0xF800 | green << 5 | green / 19));
		}
		if (!r.left_ms)
			return n;
		if (r.of == wizards::SPOTBOLT)
			return strike_of(r, out, n);
		const bool zap = r.of == wizards::LIGHTNINGBOLT;
		const uint16_t colour = zap ? 0xFFEC : r.of == wizards::FREEZE_RAY ? 0x841F : r.of == wizards::LIFE_RAY ? 0x033F : 0xC800; // as each weapon has it
		const int level = zap ? static_cast<int>(r.left_ms * 256 / beam::zap_for) : 256;
		int32_t from[3], to[3], dir[3];
		const int yaw = (w.id == you ? loop::aim().yaw8 : w.yaw8) >> 8, pitch = (w.id == you ? loop::aim().pitch8 : w.pitch8) >> 8;
		space::way(yaw, pitch, dir);
		const int32_t right[3] = { -space::way_z(yaw), 0, space::way_x(yaw) };
		int32_t up[3];
		space::way(yaw, pitch + 256, up);
		if (w.id == you) {
			memcpy(from, eye, sizeof from);
		} else {
			space::between(w.was, w.pos, a, from);
			from[1] += eye_height / 2;
		}
		const int32_t out_by = 700, right_by = w.id == you ? 140 : 250, down_by = w.id == you ? 260 : 0;
		for (int i = 0; i < 3; i++)
			from[i] += along(dir[i], out_by) + along(right[i], right_by) - along(up[i], down_by);
		space::between(r.was, r.end, a, to);
		// Lightning crackles; and a stretch is hidden whole or not at all, by where its middle is.
		const int parts = zap ? 6 : w.id == you ? 1 : 4;
		const int32_t step[3] = { (to[0] - from[0]) / parts, (to[1] - from[1]) / parts, (to[2] - from[2]) / parts };
		uint32_t dice = clock_ms_ * 2654435761u ^ w.id;
		for (int k = 0; k <= parts; k++) {
			int32_t at[3];
			for (int i = 0; i < 3; i++) {
				at[i] = from[i] + step[i] * k;
				if (zap && k && k < parts) {
					dice = dice * 1664525 + 1013904223;
					at[i] += static_cast<int32_t>(dice >> 16) % 12000 * 65 - 6000 * 65; // BEAM_JITTER, 0.15 m
				}
			}
			out[n++] = k < parts ? sprites::beam_item(at, metre * 6 / 100, colour, level) : sprites::beam_end_item(at);
		}
		if (r.met)
			out[n++] = sprites::spot_item(to, metre / 4, colour, true, level);
		return n;
	}

	// A spot bolt's, from the sky.
	static int strike_of(const beam & r, sprites::item * out, int n) {
		constexpr int parts = 8;
		const int level = static_cast<int>(r.left_ms * 256 / beam::strike_for);
		uint32_t dice = static_cast<uint32_t>(r.end[0] ^ r.end[2]);
		for (int k = 0; k <= parts; k++) {
			int32_t at[3] = { r.end[0], r.end[1] + metre * 50 / parts * k, r.end[2] };
			for (int i = 0; k && i < 3; i += 2) {
				dice = dice * 1664525 + 1013904223;
				at[i] += static_cast<int32_t>(dice >> 16) % 1600 * (metre / 1000) - 800 * (metre / 1000); // BEAM_JITTER, 0.8 m
			}
			out[n++] = k < parts ? sprites::beam_item(at, metre / 10, 0xFFEC, level) : sprites::beam_end_item(at);
		}
		out[n++] = sprites::spot_item(r.end, metre, 0xFFEC, true, level);
		return n;
	}

	// A fissure: a crooked line of the dark, that grows long and then wide.
	static int rift_of(const rift & r, int32_t a, sprites::item * out, int n) {
		if (!r.flying)
			return n;
		const int32_t now = r.mind.age + a / 1311; // 50 ms a tick
		const bool widens = r.mind.phase != fissure::LENGTHENS;
		const int32_t in = now < 1000 ? now : 1000;
		const int32_t far = widens ? 1000 : 350 + in * 65 / 100, wide = widens ? 60 + in * 240 / 1000 : 60;
		const int32_t right[3] = { -r.way[2], 0, r.way[0] };
		static constexpr int8_t crook[] = { 0, 4, -10, 6, 10, -4, 0 };
		for (int k = 0; k < 7; k++) {
			int32_t at[3];
			for (int i = 0; i < 3; i++)
				at[i] = r.pos[i] + along(r.way[i], far * (k - 3) / 3) + along(right[i], crook[k] * 10);
			out[n++] = sprites::spot_item(at, units(k % 6 ? wide : wide / 2), 0);
		}
		return n;
	}

	// A dart's light and the trail behind it, or where it hit.
	static int light_of(const dart & d, int32_t a, sprites::item * out, int n) {
		// Its glow's colour, and its middle's: the sprites' and the beams' in the game.
		static constexpr uint16_t colours[][2] = { { 0x5C9F, 0xFFFF }, { 0x26C6, 0xCFF9 }, { 0x91FF, 0xFFFF }, { 0x033F, 0xAEFF }, { 0x4622, 0xCFEB }, { 0x9BE5, 0xDE12 }, { 0x2642, 0x47E6 },
			                                         { 0xFC00, 0xFF2C }, { 0x7E9F, 0xDF7F }, { 0xFFFF, 0xFFFF }, { 0xB000, 0xF9A6 }, { 0x9BE5, 0xDE12 } };
		const uint16_t glow = colours[d.as][0], core = colours[d.as][1];
		const int size = d.as == dart::ice || d.pellet() ? 1 : 2;
		int32_t at[3];
		if (d.flying) {
			space::between(d.was, d.pos, a, at);
			const int32_t behind[3] = { at[0] - d.vel[0] / 64, at[1] - d.vel[1] / 64, at[2] - d.vel[2] / 64 };
			if (d.age_ms >= 50)
				out[n++] = sprites::spot_item(behind, size * metre / 9, glow, true, 150);
			out[n++] = sprites::spot_item(at, size * metre / 6, glow, true);
			out[n++] = sprites::spot_item(at, size * metre / 14, core);
		} else if (d.burst) {
			const int32_t gone = static_cast<int32_t>(d.age_ms * 256 / dart::burst_for);
			if (d.puff()) { // it opens as it goes; and a gust goes up
				at[0] = d.pos[0], at[2] = d.pos[2];
				at[1] = d.pos[1] + (d.as == dart::gust ? metre / 256 * gone : 0);
				out[n++] = sprites::spot_item(at, metre * 3 / 5 + metre * 4 / 5 / 256 * gone, glow, true, 256 - gone);
				if (gone < 128)
					out[n++] = sprites::spot_item(at, metre * 2 / 5, core, true, 256 - 2 * gone);
				return n;
			}
			out[n++] = sprites::spot_item(d.pos, size * (metre / 8 + metre / 1024 * gone), glow, true, 256 - gone);
			const int32_t on = static_cast<int32_t>((d.age_ms << 16) / 150) + a / 3; // a pellet's light takes three ticks
			if (d.pellet() && on < 1 << 16) {
				space::between(d.hand, d.pos, on, at);
				out[n++] = sprites::spot_item(at, metre / 16, core);
			}
		}
		return n;
	}

	// A light at at, a glow round a bright middle: in the colours of team, or for none of them glow and core.
	static int light_of(const int32_t at[3], int32_t team, uint16_t glow, uint16_t core, sprites::item * out, int n) {
		if (team == blue)
			glow = 0x32BF, core = 0xBE1F;
		else if (team == red)
			glow = 0xF9A6, core = 0xFDF7;
		out[n++] = sprites::spot_item(at, metre * 2 / 5, glow, true, 130);
		out[n++] = sprites::spot_item(at, metre / 8, core);
		return n;
	}

	// A fireball's light and the trail behind it, or its burst, times as big.
	static int fire_of(const shots::shot & b, int times, int32_t a, sprites::item * out, int n) {
		int32_t at[3];
		if (b.flying) { // animglow01's
			space::between(b.was, b.pos, a, at);
			for (int k = 2; k > 0; k--) {
				const int32_t behind[3] = { at[0] - b.vel[0] / 40 * k, at[1] - b.vel[1] / 40 * k, at[2] - b.vel[2] / 40 * k };
				if (b.age_ms >= 50)
					out[n++] = sprites::spot_item(behind, times * metre / 4, 0xFB00, true, 200 - 70 * k);
			}
			out[n++] = sprites::spot_item(at, times * metre * 2 / 5, 0xFC80, true);
			out[n++] = sprites::spot_item(at, times * metre / 6, 0xFFF4);
		} else if (b.burst) { // zerogxplode's: it opens, then fades
			const int32_t grown = static_cast<int32_t>(b.age_ms * 256 / ball::burst_for);
			out[n++] = sprites::spot_item(b.pos, times * (metre * 4 / 5 + metre * 6 / 5 / 256 * grown), 0xFC00, true, 256 - grown);
			if (grown < 128)
				out[n++] = sprites::spot_item(b.pos, times * metre * 3 / 5, 0xFF2C, true, 256 - 2 * grown);
		}
		return n;
	}

	// Not inline: what its shots need of the stack would be the whole tick's, a cast's too.
	template <class Shot, int N> __attribute__((noinline)) static void fly(Shot (&all)[N], uint32_t ms) {
		for (Shot & s : all) {
			memcpy(s.was, s.pos, sizeof s.was);
			s.age_ms += ms;
			if constexpr (requires { s.roll(0); })
				s.roll(static_cast<int32_t>(ms));
			if (s.flying)
				s.mind.think(static_cast<int32_t>(ms));
			else if (s.burst && s.age_ms >= Shot::burst_for)
				s.burst = false;
		}
	}

	// What the map does to the wizards where they stand: tick(visitors) is its things' tick.
	template <class Tick> void touch_map(Tick tick) {
		visitor at[wizards];
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			at[i] = visitor { w.pos, static_cast<uint8_t>(w.dead || (i == you && loop::flying()) ? none : w.side), w.side, static_cast<uint8_t>(w.born - wizards::all + 1), w.yaw8 >> 8 };
			at[i].moves = i == you ? pushers::pushed { &walk::body(), walk::world() } : pushers::pushed { &rival_.body.mover, &rival_.body.world };
			at[i].put = w.pos;
		}
		goals_.meet(at);
		tick(at);
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			w.heal(at[i].heal);
			w.mana = w.mana + at[i].mana > full ? full : w.mana + at[i].mana;
			w.kills += at[i].points;
			if (i == you && at[i].told)
				say(at[i].told, at[i].told_of);
			if (at[i].took)
				platform::play_voice("pickup");
			if (at[i].hurt)
				hurt(w, at[i].hurt, w, at[i].burnt ? harm::FIRE : harm::PHYSICAL);
			if (at[i].sent_back)
				spawn(w);
		}
		if (respawn_all_) {
			respawn_all_ = false;
			clear();
			spawn(player_);
			spawn(rival_);
		}
	}

	// You, on the mark you are on, toward the bot; as the map has it, in your base.
	void face_you() {
		if (bases())
			return;
		int32_t eye[3];
		player_.yaw8 = yaw_of(int64_t(rival_.pos[0]) - player_.pos[0], int64_t(rival_.pos[2]) - player_.pos[2]) << 8;
		player_.eye(eye);
		loop::place(eye, player_.yaw8 >> 8);
	}

	void walk_rival() {
		pmove::player & p = rival_.body.mover;
		walk_player::tick(p, rival_.step, rival_.body.world, rival_.gait);
		for (int i = 0; i < 3; i++)
			rival_.pos[i] = p.origin[i].raw;
		if (rival_.acting())
			return;
		const bool moving = space::length(p.velocity[0].raw, p.velocity[2].raw) > metre;
		if (rival_.anim != (moving ? anims::run : anims::idle))
			rival_.show(moving ? anims::run : anims::idle);
	}

	// Alive and whole: you at one of your team's spawn points, as the game has it. The bot on a mark facing you, any of
	// those that do, or if none does at one of its own: it has no way across a map yet (the game's bots have
	// waypoints), and on ww_wstland4 the bases are a hundred metres apart. On a map without bases, you are too.
	void spawn(wizard & w) {
		if (alone_ && w.id == bot)
			return;
		const bool home = bases();
		starts_ += w.id == you;
		int at = started_ && !(home && w.id == you) ? mark_facing(who(1 - w.id), w.side) : -1;
		started_ = true;
		w.dead = false;
		w.dead_ms = 0;
		w.ails.clear_all();
		w.born_again();
		w.health = w.is->health;
		w.mana = full;
		w.held = 0;
		w.right_hand = false;
		w.rooted_ms = 0;
		w.trig.clear();
		w.show(anims::idle);
		if (at < 0 && home)
			if (const map::entity * e = spawns_.pick(w.side)) {
				memcpy(w.pos, e->pos, sizeof w.pos);
				put(w, e->yaw);
				return;
			}
		stand(w, at < 0 ? openest_ : at);
	}
	// A mark facing other, any of them that doesn't hurt a wizard of side; -1 if none does.
	int mark_facing(const wizard & other, team side) {
		int at = -1, faces = 0;
		for (int i = 1; i < marks(); i++) {
			int32_t p[3];
			mark(i, p);
			if (facing(p, other.pos) && !hurts_.harms(p, side) && luck_.roll(0, faces++) == 0)
				at = i;
		}
		return at;
	}
	// w put on mark at, toward the other wizard.
	void stand(wizard & w, int at) {
		const wizard & other = who(1 - w.id);
		mark(at, w.pos);
		put(w, yaw_of(int64_t(other.pos[0]) - w.pos[0], int64_t(other.pos[2]) - w.pos[2]));
	}
	// w put where its pos is, facing yaw.
	void put(wizard & w, int yaw) {
		w.pitch8 = 0;
		w.yaw8 = yaw << 8;
		memcpy(w.was, w.pos, sizeof w.pos);
		if (w.id == you) {
			int32_t eye[3];
			w.eye(eye);
			loop::hold_still(false);
			loop::place(eye, w.yaw8 >> 8);
			loop::player(w.pos); // where it fits, if not quite there
		} else {
			rival_.body.mover = pmove::player {};
			rival_.mind.seen_for = rival_.mind.lost_for = 0;
			memcpy(rival_.foe_at, player_.pos, sizeof rival_.foe_at);
			const int32_t feet[3] = { w.pos[0], w.pos[1] - mover::body_feet, w.pos[2] };
			mover::place(rival_.body, feet);
			rival_.body.world.place(rival_.body.mover);
		}
	}
	bool started_ = false; // someone is on a mark
	bool alone_ = false; // there is no bot
	int openest_ = 1;
	space::dice luck_;
};

// --- What the scripts ask for ---

inline void wizard::hurt(real damage) { world->hurt(*this, damage, *this); }

inline int32_t wizard::price() {
	const int32_t whole = beast.is_bear ? 0 : weapon().is == wizards::THORNPLANT ? world->thorn_price() : spell().mana; // a bear's way back is free
	return id == you ? lasting.price(whole, spell().drain) : whole;
}
inline void wizard::over() {
	lasting.let_go();
	power.clear();
	sung_ms = 0;
	if (id == you)
		world->let_go();
}
// Held too long, it goes off in the hand.
inline void wizard::backfire() {
	trig.charging = false;
	trig.cooldown_ms = spell().cooldown;
	platform::play_voice("spotbolt");
	world->hurt(*this, charge::rules<wizard>::SELF_DAMAGE, *this, harm::LIGHTNING);
}

inline int32_t wizard::pull(bool secondary, real charge) {
	if (secondary)
		return trigger::REFUSED;
	const spells::spell & what = spell(); // it may hold another once it is cast
	rests = what.cooldown;
	if (swing())
		return trigger::FIRED;
	const int32_t costs = price();
	if (mana < costs)
		return trigger::DENIED;
	if (!world->ready(*this))
		return trigger::WARNED;
	spends = costs;
	charged = charge;
	begins = !lasting.paid;
	if (id == you)
		lasting.cast(what.drain);
	take_aim(INT32_MAX);
	world->cast(*this);
	mana -= spends;
	if (!sung_ms && what.sound) {
		platform::play_voice(what.sound);
		sung_ms = what.sung_ms;
	}
	if (!dead && &what == &spell())
		show(anims::cast);
	return trigger::FIRED;
}

// The staff's blow, or a bear's bite, if that is what it holds.
inline bool wizard::swing() {
	using bears = bear::rules<wizard>;
	const bool bites = weapon().is == wizards::BEAR_BITE;
	if (!bites && weapon().is != wizards::STAFF)
		return false;
	const int32_t reach = bites ? bears::BITE_REACH : blows::REACH;
	take_aim(units(reach) + metre / 2);
	const bool met = blow.swing(reach, bites ? bears::BITE_DAMAGE : blows::DAMAGE);
	platform::play_voice(bites ? !met ? "bite_miss" : struck == nobody ? "bite_wall" : "bite_hit" : met ? "staff_hit" : "staff_miss");
	show(anims::staff);
	return true;
}

// A bear, or a wizard again, with the same share of its health.
inline void wizard::change(bool to_bear) {
	const wizards::wizard * const to = to_bear ? &wizards::bear : born;
	health = static_cast<int32_t>(int64_t(health) * to->health / is->health);
	is = to;
	held = -1;
	pick(0);
	if (to_bear)
		platform::play_voice("bearmorph");
}

inline bool wizard::meets(real reach) {
	int32_t dir[3], to[3];
	return world->trace_aim(*this, reach, dir, to, struck);
}

inline void wizard::strike(real damage) {
	if (struck != nobody)
		world->wound(struck, damage, *this);
}

// Its right and its up as it aims, Q14 (GeomUtil.perpendicular_axes).
inline void wizard::across(int32_t right[3], int32_t up[3]) const {
	right[0] = -space::way_z(aim_yaw);
	right[1] = 0;
	right[2] = space::way_x(aim_yaw);
	space::way(aim_yaw, aim_pitch + 256, up);
}

inline bool wizard::take_aim(int32_t range) {
	aim_yaw = yaw8 >> 8;
	aim_pitch = pitch8 >> 8;
	aimed = id != you; // the bot faces whom it casts at
	const wizard & other = world->who(1 - id);
	if (id != you || other.dead)
		return aimed;
	int32_t from[3];
	eye(from);
	const int64_t dx = int64_t(other.pos[0]) - from[0], dy = int64_t(other.pos[1]) - from[1], dz = int64_t(other.pos[2]) - from[2];
	const int32_t flat = static_cast<int32_t>(space::length(dx, dz));
	const auto off = [](int a, int b) { return ((a - b + 512) & 1023) - 512; };
	const auto within = [](int64_t v, int64_t most) { return v <= most && v >= -most; };
	const int to = yaw_of(dx, dz), side = off(to, aim_yaw), up = off(angle_of(flat, dy), 0);
	// Ten degrees to either side, or as wide as they are close by, and five of those it makes up for. Up and down sixty from the
	// way you look, so that a fireball at your own feet still goes there.
	const bool close = within(side, 128) && within(space::mul(flat, space::sin1024(side & 1023)), metre / 2);
	if (flat > range || !(close || within(side, 28)) || !within(up - aim_pitch, 171) || !mover::clear_line(*walk::world(), from, other.pos))
		return false;
	aim_pitch = up;
	if (close || within(side, 14))
		aim_yaw = to;
	return aimed = true;
}

// The lower of the two ways up that get what is thrown at speed to them, tan = (v2 - sqrt(v4 - g (g x2 + 2 y v2))) / g x; or the one
// that gets it furthest. Millimetres and seconds.
inline void wizard::lob(int32_t speed, int32_t gravity) {
	const wizard & other = world->who(1 - id);
	if (!aimed || other.dead)
		return;
	int32_t from[3];
	eye(from);
	from[1] -= 8 * unit;
	int64_t x = space::thousandths(space::length(int64_t(other.pos[0]) - from[0], int64_t(other.pos[2]) - from[2]) - 48 * unit);
	const int64_t y = static_cast<int32_t>((int64_t(other.pos[1]) - from[1]) * 25 >> 16);
	x = x < 100 ? 100 : x > 100000 ? 100000 : x;
	const int64_t v2 = int64_t(speed) * speed, g = gravity;
	const int64_t under = v2 * v2 - g * (g * x * x + 2 * y * v2);
	aim_pitch = under < 0 ? 128 : angle_of(g * x, v2 - space::isqrt(under));
	if (aim_pitch > 512)
		aim_pitch -= 1024;
}

inline bool ball::fly(real dt) { return advance(dt); }

inline void dart::strike(real damage) {
	if (met != nobody)
		world->wound(met, damage, world->who(owner), does);
}
inline void dart::press() {
	if (met == nobody)
		world->press(pos, world->who(owner));
}
inline void dart::show_hit() {
	burst = true;
	age_ms = 0;
	platform::play_voice(as == spore ? "sporehit" : "bolt_hit");
}

inline bool missile::advance(real dt) {
	int32_t to[3];
	for (int i = 0; i < 3; i++)
		to[i] = pos[i] + space::part(vel[i], dt, 1000);
	int whom;
	const bool stopped = world->trace(owner, pos, to, whom);
	met = static_cast<int8_t>(whom);
	memcpy(pos, met_wizard() ? world->who(met).pos : to, sizeof pos); // Projectile's: at a body's middle
	return stopped;
}

inline void missile::show_burst() {
	burst = true;
	age_ms = 0;
	platform::play_voice("explode");
}

inline void ball::push_out(real speed, real radius) {
	for (int i = 0; i < wizards; i++)
		if (i == owner || world->who(i).side != world->who(owner).side)
			world->shove(world->who(i), pos, speed, radius);
}

// A fireball's or a comet's, so they burn.
inline void missile::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::FIRE); }

// --- A comet's body ---

inline bool meteor::hunted_dead() { return world->who(hunted).dead; }
inline int32_t meteor::distance() { return space::thousandths(space::distance(pos, world->who(hunted).pos, false)); }
inline bool meteor::fly(real dt) {
	const int32_t * to = world->who(hunted).pos;
	int32_t dir[3] {};
	way_to(pos, to, dir);
	for (int i = 0; i < 3; i++) {
		vel[i] = along(dir[i], comet::rules<meteor>::SPEED);
		pos[i] += space::part(vel[i], dt, 1000);
	}
	const int other = 1 - hunted; // in its way
	const bool met = other != owner && !world->who(other).dead && space::distance(pos, world->who(other).pos, false) <= contact_radius;
	if (met)
		memcpy(pos, world->who(other).pos, sizeof pos);
	return met;
}

inline void meteor::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::FIRE, owner); }

// --- A skull's and a bird's body ---

inline void turn_to(int32_t dir[3], const int32_t to[3], int32_t degrees, int32_t ms) {
	const int by = static_cast<int>((int64_t(degrees) * ms * 1024 + 180000000) / 360000000); // of 1024 to a turn
	const int32_t c = space::cos1024(by), s = space::sin1024(by);
	const auto dot = [](const int32_t a[3], const int32_t b[3]) { return static_cast<int32_t>((int64_t(a[0]) * b[0] + int64_t(a[1]) * b[1] + int64_t(a[2]) * b[2]) >> 14); };
	const int32_t so = dot(dir, to);
	if (so >= c) {
		memcpy(dir, to, 3 * sizeof *dir);
		return;
	}
	int32_t aside[3]; // the way to it from dir, square to that
	for (int i = 0; i < 3; i++)
		aside[i] = to[i] - space::mul(dir[i], so);
	if (to_unit(aside) < 1 << 6) // right behind it: any way will do
		aside[0] = -dir[2], aside[1] = 1 << 10, aside[2] = dir[0], to_unit(aside);
	for (int i = 0; i < 3; i++)
		dir[i] = space::mul(dir[i], c) + space::mul(aside[i], s);
	to_unit(dir);
}

inline void hunter::set_out(seeker::Kind kind) {
	mind.begin(kind);
	nose.body = this;
	nose.sees = mind.sees();
	nose.turns = mind.turns();
	nose.looks_every = mind.looks_every();
}
inline void hunter::turned_aside() { way_of(vel[0], vel[1], vel[2], way); }
inline bool hunter::prey_lives() { return !world->who(prey()).dead; }
inline bool hunter::find(real sees) {
	const wizard & w = world->who(prey());
	return !w.dead && space::distance(pos, w.pos, false) < units(sees) && world->open(pos, w);
}
inline void hunter::turn(real degrees, real dt) {
	int32_t to[3] = { way[0], way[1], way[2] };
	way_to(pos, world->who(prey()).pos, to);
	turn_to(way, to, degrees, dt);
}
inline bool hunter::fly(real dt) {
	const int32_t from[3] = { pos[0], pos[1], pos[2] };
	for (int i = 0; i < 3; i++)
		vel[i] = along(way[i], mind.pace());
	const bool stopped = advance(dt);
	if (const wizard & w = world->who(prey()); met == nobody && !w.dead) { // or close by the way it came
		int64_t on = 0;
		for (int i = 0; i < 3; i++)
			on += (int64_t(w.pos[i]) - from[i]) * way[i] >> 14;
		const int64_t gone = space::distance(from, pos, false);
		on = on < 0 ? 0 : on > gone ? gone : on;
		int32_t nearest[3];
		for (int i = 0; i < 3; i++)
			nearest[i] = from[i] + static_cast<int32_t>(on * way[i] >> 14);
		if (near(nearest, w.pos, seeker::rules<hunter>::GIRTH)) {
			met = static_cast<int8_t>(w.id);
			memcpy(pos, w.pos, sizeof pos);
		}
	}
	return met_wizard() || stopped;
}
inline void hunter::strike(real damage) {
	world->hurt(world->who(met), damage, world->who(owner));
	platform::play_voice("bolt_hit");
}
inline void hunter::hurt_near(real damage, real radius) { world->blast(pos, owner, damage, radius, harm::PHYSICAL); }
inline void hunter::drop(bool) { // what falls of it isn't here, but for the dust
	flying = false;
	world->show_puff(pos, dart::dust);
}
inline void hunter::climb(real degrees, real dt) {
	turn_to(way, straight_up, degrees, dt);
	for (int i = 0; i < 3; i++) {
		vel[i] = along(way[i], mind.pace());
		pos[i] += space::part(vel[i], dt, 1000);
	}
}

// --- A rolling stone's body ---

inline void boulder::roll(real dt) {
	using stones = rolling_stone::rules<boulder>;
	if (!flying)
		return;
	vel[1] -= space::part(units(stones::GRAVITY), dt, 1000);
	for (int bounces = 0; bounces < 3 && dt > 0; bounces++) {
		int32_t to[3], out[3], at[3];
		int most = 0; // the way it goes furthest
		for (int i = 0; i < 3; i++) {
			at[i] = to[i] = pos[i] + space::part(vel[i], dt, 1000);
			if (abs(vel[i]) > abs(vel[most]))
				most = i;
		}
		int whom;
		const bool stopped = world->trace(owner, pos, at, whom, out);
		met = static_cast<int8_t>(whom);
		if (!stopped) {
			memcpy(pos, to, sizeof pos);
			return;
		}
		const int64_t all = int64_t(to[most]) - pos[most];
		dt -= all ? static_cast<int32_t>(dt * (int64_t(at[most]) - pos[most]) / all) : dt;
		for (int i = 0; i < 3; i++)
			pos[i] = at[i] + space::mul(unit, out[i]);
		int64_t into = 0;
		for (int i = 0; i < 3; i++)
			into -= int64_t(vel[i]) * out[i] >> 14;
		if (into <= 0)
			return;
		int32_t flat[3]; // its speed along what it met
		for (int i = 0; i < 3; i++)
			flat[i] = vel[i] + static_cast<int32_t>(into * out[i] >> 14);
		const bool rests = met == nobody && into < metre && out[1] > 11469; // 0.7: on the floor, no more than its weight in it
		const int64_t across = space::length(flat[0], flat[1], flat[2]);
		int64_t lost = across * grip / 1000;
		if (rolls && lost > into * grip / 1000)
			lost = into * grip / 1000;
		if (rests)
			lost = 0;
		const int64_t back = rests ? 0 : into * stones::BOUNCE / 1000;
		for (int i = 0; i < 3; i++)
			vel[i] = (across ? static_cast<int32_t>(flat[i] * (across - lost) / across) : 0) + static_cast<int32_t>(back * out[i] >> 14);
		rolls = true;
		if (!rests)
			mind.knock(space::thousandths(space::length(vel[0], vel[1], vel[2])), met != nobody);
		if (!flying)
			return;
		if (out[1] < 11469 && met == nobody) { // off a wall by its girth
			int32_t clear[3];
			for (int i = 0; i < 3; i++)
				clear[i] = pos[i] + along(out[i], stones::GIRTH);
			world->trace(owner, pos, clear, whom);
			memcpy(pos, clear, sizeof pos);
		}
	}
}
inline void boulder::show_bounce() { platform::play_voice("stone_bounce"); }
// By how fast it is as it leaves whom it hit, as Godot has it by the time it says so.
inline void boulder::smash(real whole, real impact, real full) {
	world->wound(met, static_cast<int32_t>(int64_t(whole) * impact / full), world->who(owner));
}

// --- A fissure's body, and a likeness's ---

// It is at nobody's but its caster's foes, wherever they are within it, walls or none.
inline void rift::go_off(real damage, real radius) {
	flying = false;
	platform::play_voice("fissure_boom");
	wizard & w = world->who(1 - owner);
	if (near(pos, w.pos, radius))
		world->hurt(w, damage, world->who(owner), harm::FIRE);
}

inline bool likeness::on_ground() { return world->moving(world->who(you)).on_ground; }
inline int32_t likeness::speed() {
	const pmove::player & p = world->moving(world->who(you));
	return space::thousandths(space::length(p.velocity[0].raw, p.velocity[2].raw));
}
inline void likeness::turned(real degrees, int32_t out[3]) {
	const pmove::player & p = world->moving(world->who(you));
	const int by = static_cast<int>(degrees / 1000 * 1024 / 360) & 1023;
	const int32_t c = space::cos1024(by), s = space::sin1024(by), x = p.velocity[0].raw, z = p.velocity[2].raw;
	out[0] = space::mul(x, c) + space::mul(z, s);
	out[1] = 0;
	out[2] = space::mul(z, c) - space::mul(x, s);
}
inline void likeness::send(real degrees) {
	there = true;
	mind.age = 0;
	memcpy(pos, world->who(you).pos, sizeof pos);
	memcpy(was, pos, sizeof was);
	turned(degrees, vel);
	yaw = yaw_of(vel[0], vel[2]);
	world->fool(world->luck(0, 1)); // the bot can't tell which of you is you
}
inline void likeness::turn(real degrees) {
	int32_t to[3];
	turned(degrees, to);
	pmove::player & p = world->moving(world->who(you));
	p.velocity[0] = pmove::F::from_raw(to[0]);
	p.velocity[2] = pmove::F::from_raw(to[2]);
}
inline void likeness::drift(real dt) {
	memcpy(was, pos, sizeof was);
	for (int i = 0; i < 3; i++)
		pos[i] += space::part(vel[i], dt, 1000);
}

// --- The plants' bodies ---

inline int32_t plant_root::now() const { return static_cast<int32_t>(world->clock()); }

inline bool plant_root::root() {
	using rules = stalk::rules; // either's
	const wizard & by = world->who(you);
	const int yaw = by.yaw8 >> 8;
	int32_t top[3] = { by.pos[0] + along(space::way_x(yaw), rules::BEFORE), by.pos[1] - mover::body_feet + units(rules::GROUND), by.pos[2] + along(space::way_z(yaw), rules::BEFORE) };
	int32_t at[3] = { top[0], top[1] - 2 * units(rules::GROUND), top[2] };
	if (!mover::probe_level(*walk::world(), top, at))
		return false;
	memcpy(foot, at, sizeof foot);
	there = true;
	on = nullptr;
	for (int i = 0; i < brushes::now.count; i++) {
		const brushes::one & b = brushes::now.list[i];
		const int x = at[0] >> 16, y = at[1] >> 16, z = at[2] >> 16;
		if (b.solid && x >= b.mins[0] && x <= b.maxs[0] && z >= b.mins[2] && z <= b.maxs[2] && y >= b.mins[1] && y <= b.maxs[1] + 1) {
			on = &b;
			memcpy(on_at, b.at, sizeof on_at);
		}
	}
	return true;
}
inline bool plant_root::ride() {
	if (!there || !on || !memcmp(on_at, on->at, sizeof on_at))
		return false;
	for (int i = 0; i < 3; i++)
		foot[i] += on->at[i] - on_at[i];
	memcpy(on_at, on->at, sizeof on_at);
	return true;
}
inline void plant_root::end(const char * said) {
	there = false;
	const int32_t at[3] = { foot[0], foot[1] + metre / 2, foot[2] };
	world->show_puff(at, dart::dust);
	if (said)
		world->tell(said);
}

// A box of hop's, out of the way till it is wanted: so wide and so tall, thousandths of a metre. Then with its foot at foot.
inline solid box_of(walk_player::sim_t & sim, int32_t wide, int32_t tall) {
	using F = walk_player::F;
	const F half = F::from_raw(wide * 8192 / 250), up = F::from_raw(tall * 8192 / 250);
	return sim.add_body(hop::rounded_box<F>::box({ half, up, half }), { F {}, F::from_int(-700), F {} }, F {}, hop::body_static);
}
inline void put_box(const solid & b, const int32_t * foot, int32_t tall) {
	using F = walk_player::F;
	if (!b) // the simulator had no room for it
		return;
	if (!foot) {
		b.set_position({ F {}, F::from_int(-700), F {} });
		return;
	}
	const F at[3] = { F::from_raw(foot[0]), F::from_raw(foot[1] + units(tall) / 2), F::from_raw(foot[2]) };
	b.set_position(lite_world::to_metres(at));
}

inline void stalk::add(walk_player::sim_t & sim) {
	for (int k = 0; k < bodies; k++)
		body[k] = box_of(sim, rules::TRUNK, rules::SEGMENT << k);
	stack();
}
// As new, but for its bodies: those stay in the simulator, out of the way.
inline void stalk::clear(arena * in) {
	static_cast<plant_root &>(*this) = plant_root {};
	tall = 0; // its parts begin as they grow
	hands = rules {};
	world = in;
	hands.body = this;
	stack();
}
inline void stalk::stack() {
	int32_t at[3] = { foot[0], foot[1], foot[2] };
	for (int k = 0; k < bodies; k++) {
		const int32_t high = rules::SEGMENT << k;
		const bool in = there && tall >> k & 1;
		put_box(body[k], in ? at : nullptr, high);
		if (in)
			at[1] += units(high);
	}
	ladders::pole & p = walk::pole();
	memcpy(p.foot, foot, sizeof foot);
	p.tall = there ? units(tall * rules::SEGMENT - rules::SEGMENT / 10) : 0; // a little short of the top, to stand on (beanstalk.gd)
	p.reach = units(rules::REACH) / 2;
}
inline bool stalk::plant() {
	if (!root())
		return false;
	tall = 0;
	grow();
	platform::play_voice("beanstalk_grow");
	return true;
}
inline void stalk::grow() {
	if (tall == most)
		return;
	vitals::rules<stalk> & p = parts[tall++];
	p.body = this;
	p.begin(rules::HEALTH);
	p.regen_amount = rules::MENDS;
	p.regen_interval = rules::MENDS_EVERY;
	stack();
}
inline void stalk::stand_still(bool still) { world->who(you).still = still; }
inline bool stalk::roof_within(real height) {
	const int32_t from[3] = { foot[0], foot[1] + units(tall * rules::SEGMENT), foot[2] };
	int32_t to[3] = { from[0], from[1] + units(height), from[2] };
	return mover::probe_level(*walk::world(), from, to);
}
inline void stalk::think(real ms) {
	if (ride())
		stack();
	for (int i = 0; there && i < tall; i++)
		parts[i].think(ms);
}
inline int32_t stalk::weakest() const {
	int32_t least = rules::HEALTH;
	for (int i = 0; i < tall; i++)
		least = parts[i].health < least ? parts[i].health : least;
	return least;
}
inline void stalk::fall(const char * said) {
	if (!there)
		return;
	end(said);
	stack();
}

inline void thorns::add(walk_player::sim_t & sim) {
	body = box_of(sim, plants::SIZE, plants::HEIGHT);
	stand();
}
inline void thorns::clear(arena * in) {
	const solid was = body;
	*this = thorns {};
	body = was;
	world = in;
	hands.body = mind.body = health.body = this;
	stand();
}
inline void thorns::stand() {
	put_box(body, there ? foot : nullptr, plants::HEIGHT);
}
inline void thorns::from(int32_t at[3]) const {
	memcpy(at, foot, sizeof foot);
	at[1] += units(plants::FROM);
}
inline bool thorns::plant() {
	if (!root())
		return false;
	mind = plants {};
	mind.body = this;
	health.begin(mind.whole());
	health.regen_amount = plants::MENDS;
	health.regen_interval = plants::MENDS_EVERY;
	yaw = world->luck(0, 1023);
	shows_ms = pricks_in = 0;
	stand();
	platform::play_voice("beanstalk_grow");
	return true;
}
inline void thorns::grow() {
	health.max_health = health.health = mind.whole();
	shows_ms = 0;
}
inline int32_t thorns::how_far() {
	const wizard & by = world->who(you);
	const int32_t feet[3] = { by.pos[0], by.pos[1] - mover::body_feet, by.pos[2] };
	return space::thousandths(space::distance(feet, foot, false));
}
inline int32_t thorns::facing() {
	const wizard & by = world->who(you);
	const int32_t feet[3] = { by.pos[0], by.pos[1] - mover::body_feet, by.pos[2] };
	int32_t dir[3];
	by.look(dir);
	return cosine(feet, dir, foot);
}
inline int32_t thorns::tend(real cost) { return mind.tend(cost, world->who(you).mana); }
inline bool thorns::find(real within) {
	const wizard & w = world->who(bot);
	int32_t at[3];
	from(at);
	return !w.dead && space::distance(at, w.pos, false) < units(within) && world->open(at, w);
}
inline void thorns::shoot(real harm, real speed, bool spits) {
	wizard & w = world->who(bot);
	int32_t at[3], dir[3] {};
	from(at);
	const int64_t far = way_to(at, w.pos, dir);
	yaw = yaw_of(dir[0], dir[2]);
	shows_ms = 0;
	platform::play_voice("thornshoot");
	world->show_shot(at, w.pos, dart::thorn);
	world->hurt(w, harm, world->who(you));
	if (speed > 0 && far && !w.dead)
		world->launch(w, dir, (1 << 14) * plants::LIFT / 1000, speed);
	if (spits)
		world->spit(at, dir);
}
inline void thorns::think(real ms) {
	if (!there)
		return;
	if (ride())
		stand();
	health.think(ms);
	shows_ms += ms;
	if (mind.growing && shows_ms >= plants::GROWS_FOR)
		mind.grown();
	if (mind.shooting && shows_ms >= plants::SHOOTS_FOR)
		mind.shot();
	mind.think(ms);
	pricks_in = pricks_in > ms ? pricks_in - ms : 0;
	wizard & w = world->who(bot);
	const int32_t wide = units(plants::TOUCH_WIDE) / 2 + 16 * unit, up = w.pos[1] - foot[1];
	if (!pricks_in && !w.dead && abs(w.pos[0] - foot[0]) <= wide && abs(w.pos[2] - foot[2]) <= wide && up >= -mover::body_feet && up <= units(plants::TOUCH_HIGH) + mover::body_feet) {
		pricks_in = plants::TOUCH_EVERY;
		world->hurt(w, mind.prick(), world->who(you));
	}
}
inline void thorns::fall(const char * said) {
	if (!there)
		return;
	end(said);
	stand();
	if (said)
		platform::play_voice("beanstalk_grow");
}

inline const wizard & rival::foe() const { return static_cast<const arena *>(world)->who(you); }

inline const int32_t * rival::foe_pos() const {
	const likeness & l = static_cast<const arena *>(world)->clone();
	return fooled && l.there ? l.pos : foe().pos;
}

inline bool rival::foe_seen() {
	if (foe().dead)
		return false;
	int32_t from[3];
	eye(from);
	if (!mover::clear_line(body.world, from, foe_pos()))
		return false;
	memcpy(foe_at, foe_pos(), sizeof foe_at);
	return true;
}

// The spell for how far the foe is: the one for the least range that will do, or for the longest; not while the last still rests.
inline void rival::choose() {
	if (casts && trig.cooldown_ms)
		return;
	const int32_t gap = foe_distance();
	casts = 0;
	for (int i = 1; i < is->slots; i++) {
		const int32_t now = is->carries[casts].bot_range, reach = is->carries[i].bot_range;
		if (reach && spells::here(is->carries[i]) && (!casts || (now < gap ? reach > now : reach >= gap && reach < now)))
			casts = i;
	}
}
inline bool rival::can_cast() {
	choose();
	return casts && mana >= spells::of(is->carries[casts]).mana;
}

inline int32_t rival::foe_distance() { return space::thousandths(space::distance(pos, foe_pos(), false)); }

inline void rival::face(real dt) {
	int32_t from[3];
	eye(from);
	const int64_t dx = int64_t(foe_at[0]) - from[0], dy = int64_t(foe_at[1]) - from[1], dz = int64_t(foe_at[2]) - from[2];
	space::turn(yaw8, yaw_of(dx, dz), 8, dt);
	const int up = angle_of(space::length(dx, dz), dy);
	pitch8 = (up > 512 ? up - 1024 : up) << 8;
}

inline bool rival::faced() {
	int gap = (yaw_of(int64_t(foe_at[0]) - pos[0], int64_t(foe_at[2]) - pos[2]) - (yaw8 >> 8)) & 1023;
	if (gap > 512)
		gap = 1024 - gap;
	return gap <= 12; // 4 degrees
}

inline void rival::go(int32_t ahead, int32_t side) {
	step = walk_script::make_command(yaw8 >> 8, static_cast<int>(ahead), static_cast<int>(side), false, true);
}

} // namespace duel
