// Two wizards of any class, the player and a bot, with the staff and the spells there are (spells.h); or the player alone, to look
// round. What they do is the game's own GDScript, src/brains/, as the C++ lite-godot's gdsub.py makes of it (*_gen.h): when
// the trigger fires, what a staff's blow, a fireball and a bolt do, how the bot plays. This is their bodies:
// what each brain sees, and what comes of what it says, on the engine's map and movement.
//
// Lengths are Q16 map units, 40 to the metre; health, mana and the brains' numbers thousandths.
// Integer only: the same keys tick by tick give the same duel on every machine.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "anims.h"
#include "bear_gen.h"
#include "bolt_gen.h"
#include "brushes.h"
#include "burst_gen.h"
#include "caption.h"
#include "chains.h"
#include "comet_gen.h"
#include "doors.h"
#include "draw_list.h"
#include "duel_bot_gen.h"
#include "fireball_gen.h"
#include "goals.h"
#include "hold_gen.h"
#include "homing_gen.h"
#include "hud.h"
#include "hurts.h"
#include "loop.h"
#include "mover.h"
#include "pellets_gen.h"
#include "platform.h"
#include "ray_gen.h"
#include "rite_gen.h"
#include "seeker_gen.h"
#include "shots.h"
#include "spawns.h"
#include "spells.h"
#include "staff_gen.h"
#include "status_gen.h"
#include "stone_gen.h"
#include "trains.h"
#include "trigger_gen.h"
#include "walk.h"
#include "wizards_gen.h"
#include "words.h"

namespace duel {

using space::metre;

class arena;
struct wizard;

constexpr int32_t full = 100000; // mana (wizard.gd); health is each class's
constexpr uint32_t respawn_ms = 5000; // player.gd's RESPAWN_DELAY
constexpr int32_t eye_height = pmove::eye_above_origin << 16; // over the centre of a wizard's box
constexpr int32_t unit = 1 << 16; // a map unit
enum { you = 0, bot = 1, wizards = 2 };
enum team : uint8_t { none = 0, blue = 1, red = 2 }; // GameConsts.Team, the map's team_no

// v thousandths of a metre (of a metre a second) along dir (Q14).
inline int32_t along(int32_t dir, int32_t v) { return static_cast<int32_t>(int64_t(dir) * v * metre / 1000 >> 14); }

using wizards::harm;

// How a class of wizard moves: pmove's numbers, at its share of the whole speed; and with less of a grip on the ground than
// 1000, less of its friction, and by that again less of a push from the feet (movement.gd's friction_scale and accel_scale).
// weight: how much of the whole gravity there is for it, of 1000.
inline pmove::config gait_of(const wizards::wizard & w, int32_t grip = 1000, int32_t weight = 1000) {
	pmove::config k = player_config();
	k.gravity = pmove::F::from_raw(static_cast<int32_t>(int64_t(k.gravity.raw) * weight / 1000));
	k.friction = pmove::F::from_raw(static_cast<int32_t>(int64_t(k.friction.raw) * grip / 1000));
	k.accelerate = pmove::F::from_raw(static_cast<int32_t>(int64_t(k.accelerate.raw) * grip * grip / 1000000));
	k.max_speed = pmove::F::from_raw(static_cast<int32_t>(int64_t(320 << 16) * w.speed / 1000));
	k.walk_speed = pmove::F::from_raw(k.max_speed.raw / 2);
	return k;
}

// What a fireball, a bolt and a comet are: a shot that hurts.
struct missile : shots::shot {
	using real = int32_t;
	int8_t owner = nobody; // whose the harm is
	int8_t met = nobody; // the wizard its last flight ended at, if it did at one
	arena * world = nullptr;

	bool advance(real dt); // Projectile._sweep_and_advance
	void show_burst();
	void hurt_near(real damage, real radius);
	void gone() { flying = false; }
};

// A fireball, as src/projectiles/fireball.gd is in Godot.
struct ball : missile {
	static constexpr uint32_t burst_for = 500; // ms it shows
	fireball::brain<ball> mind;

	bool fly(real dt);
	void push_out(real speed, real radius);
};
constexpr int max_balls = 6; // a caster's 1.7 s apart, and none flies longer than 5 s

// A bolt, as src/projectiles/bolt.gd is in Godot: a missile or a shard of ice. And a pellet, which has hit already as it is cast:
// only the light of it is still on its way.
struct dart : missile {
	static constexpr uint32_t burst_for = 300;
	enum look : uint8_t { plain, poison, violet, ice, thorn, pebble, flame, gust, halo, gore, dust };
	bolt::brain<dart> mind;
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
	comet::brain<meteor> mind;

	bool hunted_dead();
	real distance();
	bool fly(real dt);
	void hurt_near(real damage, real radius);
};
constexpr int max_comets = 4; // a guard's on each, and an archmage's a wizard: 3 s apart, and there in 2

// dir, Q14, turned toward to by so many degrees at most (HomingBehavior.turned): thousandths a second, for ms.
void turn_to(int32_t dir[3], const int32_t to[3], int32_t degrees, int32_t ms);

// A skull or a bird, as src/projectiles/skull.gd and bird.gd are in Godot: after whoever it finds, by homing_brain.gd.
struct hunter : missile {
	static constexpr uint32_t burst_for = 500;
	seeker::brain<hunter> mind;
	homing::brain<hunter> nose;
	int32_t way[3] {}; // Q14

	void set_out(seeker::Kind kind);
	int prey() const { return 1 - owner; } // the one other wizard there is
	void turned_aside(); // by a blast: vel is another's doing
	// The seeker's (seeker_brain_host.gd).
	void steer(real dt) { nose.steer(dt); }
	int32_t fly(real dt);
	void strike(real damage);
	void hurt_near(real damage, real radius);
	void drop(bool struck);
	void show_leaving(real) {}
	void climb(real degrees, real dt);
	// The homing's (homing_brain_host.gd).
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
	stone::brain<boulder> mind;
	bool rolls = false;

	void roll(real dt);
	void show_bounce();
	void smash(real whole, real impact, real full);
	void show_fading(real) {}
};
constexpr int max_boulders = 6; // a caster's a second apart, for 2.6
constexpr int32_t use_range = 64 << 16; // local_player.gd's USE_RANGE

struct wizard {
	using real = int32_t;
	using staff_brain = staff::brain<wizard>;
	using ailments = status::brain<wizard>;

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
	trigger::brain<wizard> trig;
	staff_brain blow;
	ailments ails;
	beam ray;
	bool holds_ray() const { return !dead && trigger_down && ray.left_ms && ray.of == weapon().is && spell().drain; }
	hold::brain<wizard> lasting; // the spell it holds, if that is one that lasts
	uint32_t sung_ms = 0; // that that is still to be heard
	bear::brain<wizard> beast;
	bool begins = false; // it is that spell's first cast since the trigger went down
	bool remains = false; // dead, there is a body of it: it didn't burst, and nobody ate it
	int32_t rests = 0; // after its last shot
	bool levitates() const { return !dead && lasting.paid && weapon().is == wizards::LEVITATE; }
	bool hidden() const { return !dead && lasting.paid && weapon().is == wizards::INVISIBILITY; }
	// What casting what it holds costs now. The bots pay for each pulse, and drink nothing besides (bot_brain.gd).
	int32_t price() {
		const int32_t whole = beast.is_bear ? 0 : spell().mana; // a bear's way back is free
		return id == you ? lasting.price(whole, spell().drain) : whole;
	}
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
	void over() { // the spell it held
		lasting.let_go();
		sung_ms = 0;
	}
	void born_again() { // as it was before anything became of it
		is = born;
		beast.clear();
		over();
		remains = false;
	}

	// More health, and with it an end to all that ails it (player.gd's heal): up to its own, or by some spells half as much
	// over (GameConsts.OVERHEAL_FACTOR), which goes again.
	void heal(int32_t by, bool over = false) {
		if (by <= 0 || dead)
			return;
		const int32_t most = over ? is->health * 3 / 2 : is->health;
		if (health < most)
			health = health + by > most ? most : health + by;
		ails.clear_all();
	}

	// What ails it, or whether anything does. (gdsub.py's methods are none of them const.)
	bool ailing(int status) const { return const_cast<ailments &>(ails).has(status); }
	bool ailing() const { return !const_cast<ailments &>(ails).well(); }

	// Its ailments' (status_brain_host.gd).
	void hurt(real damage);
	real life() const { return health; }
	bool living() const { return !dead; }
	void ended(int32_t) {}
	// The trigger's (trigger_brain_host.gd).
	bool armed() const { return !dead; }
	bool charges() const { return false; }
	bool repeats() const { return spell().repeats; }
	int32_t rest_ms() const { return rests; }
	int32_t pull(bool secondary, real);
	bool charge_up() { return false; }
	real charge_down() { return -1; }
	void hold_over() {
		right_hand = false;
		over();
	}
	bool swing();
	// The spell that lasts' and the bear's (hold_brain_host.gd, bear_brain_host.gd).
	real mana_left() const { return mana; }
	void drink(real rate, real dt) { drink_at_once(rate * dt / 1000); }
	void drink_at_once(real amount) { mana = mana > amount ? mana - amount : 0; }
	void ran_dry() { trig.let_go(); }
	void change(bool to_bear);
	// A shotgun spell's (pellets_brain_host.gd).
	real stray(real most);
	bool pellet(real right, real up, real reach, real damage);
	void splash(real radius, real damage);
	int32_t hole[3] {}; // where the last pellet met the map, just off it
	bool holed = false;
	// The staff's (staff_brain_host.gd).
	bool meets(real reach);
	void strike(real damage);
	int struck = nobody; // the wizard the staff met, or it was the map
};

// The bot: a wizard with a mind, walking by pmove as the player does.
struct rival : wizard {
	mover::body body;
	duel_bot::brain<rival> mind;
	pmove::command step {};
	pmove::config gait = player_config();
	int32_t foe_at[3] {}; // where it last saw them
	int casts = 0; // the spell it fights with now; 0: its class has none
	space::dice luck;

	const wizard & foe() const;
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
		for (ball & b : balls_)
			b = ball {};
		for (dart & d : darts_)
			d = dart {};
		for (meteor & m : comets_)
			m = meteor {};
		for (hunter & h : hunters_)
			h = hunter {};
		for (boulder & b : boulders_)
			b = boulder {};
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
			w->trig.body = w->blow.body = w->ails.body = w->lasting.body = w->beast.body = w;
			w->born = w->is;
		}
		rival_.mind.body = &rival_;
		sheet_ = sprites::sheet_of(rival_.is->sheet);
		grail_ = sprites::sheet_of("Grail");
		skull_ = sprites::sheet_of("Skull");
		bird_ = sprites::sheet_of("Bird");
		stone_ = sprites::sheet_of("Stone");
		bears_hand_ = sprites::sheet_of("Bear1");
		for (int i = 0; i < player_.is->slots; i++) {
			char name[16], num[12];
			hud::cat(hud::cat(name, player_.is->sheet), hud::itoa(i + 1, num));
			hand_[i] = sprites::sheet_of(name);
		}
		started_ = alone_ = false;
		openest_ = openest();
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
		if (generation_ != walk::generation()) { // the player was put somewhere: the bodies go in anew
			generation_ = walk::generation();
			add_rival();
		}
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
					w.ails.clear(status::BURNING);
				w.ails.think(static_cast<int32_t>(ms), true);
			}
			w.anim_ms += ms;
			if (w.health > w.is->health) // GameConsts.OVERHEAL_DRAIN, 1 a second
				w.health = w.health - static_cast<int32_t>(ms) > w.is->health ? w.health - static_cast<int32_t>(ms) : w.is->health;
			w.sung_ms = w.sung_ms > ms ? w.sung_ms - ms : 0;
			w.trig.think(w.trigger_down, false, static_cast<int32_t>(ms));
			hold_ray(w, ms);
			w.lasting.think(static_cast<int32_t>(ms), w.spell().drain);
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
		walk::how() = gait_of(*player_.is, player_.ails.grip(), player_.levitates() ? hold::brain<wizard>::LEVITATE_GRAVITY : 1000);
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
	int starts() const { return starts_; } // how often you have been put somewhere to start
	// Whether the map has each side start from its own base.
	bool bases() const { return spawns_.has(blue) && spawns_.has(red); }
	uint32_t clock() const { return clock_ms_; }
	int open_mark() const { return openest_; } // the mark that faces the most others

	// The world as wizard i's traces see it: with everyone but i.
	// The line of wizard i's from a toward b, one trace of hop's through the map and the bodies alike: whether it met something,
	// where, into b, and whom, or nobody for the map. The other wizard is the only body there is; the dead are in nobody's way.
	bool trace(int i, const int32_t a[3], int32_t b[3], int & whom, int32_t * normal = nullptr) { // and the way out of it, Q14
		bool body = false;
		const bool met = who(1 - i).dead ? mover::probe_level(seen_by(i), a, b, normal) : mover::probe(seen_by(i), a, b, &body, normal);
		whom = body ? 1 - i : nobody;
		return met;
	}
	walk_player::player_world & seen_by(int i) { return i == you ? *walk::world() : rival_.body.world; }

	// w casts what it holds, which it has paid for.
	void cast(wizard & w) {
		using bolts = bolt::brain<dart>;
		int32_t from[3], dir[3], right[3], up[3];
		w.eye(from);
		w.aim(dir);
		w.across(right, up);
		from[1] -= 8 * unit; // Combat.get_spawn_pos
		for (int i = 0; i < 3; i++)
			from[i] += space::mul(48 * unit, dir[i]);
		if (w.id == bot)
			quiet_ms_ = 0;
		const auto aside = [&](int32_t to_right, int32_t to_up) { // thousandths of a metre
			for (int i = 0; i < 3; i++)
				from[i] += along(right[i], to_right) + along(up[i], to_up);
		};
		switch (w.weapon().is) {
		case wizards::FIREBALL:
			loose(shots::free_of(balls_), w, from, dir, fireball::brain<ball>::SPEED);
			break;
		case wizards::MISSILE:
		case wizards::DOUBLE_MISSILE:
			aside(w.right_hand ? bolts::SIDE : -bolts::SIDE, 0);
			w.right_hand = !w.right_hand && w.weapon().is == wizards::DOUBLE_MISSILE;
			throw_dart(w, bolt::MAGIC, w.weapon().does == harm::DEATH ? dart::poison : dart::plain, w.weapon().does, from, dir);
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
		case wizards::PEBBLEBLAST: {
			pellets::brain<wizard> shot;
			shot.body = &w;
			shot.cast(w.weapon().is == wizards::THORNBLAST ? pellets::THORNS : pellets::PEBBLES);
			break;
		}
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
			pulse(w, ray::LIGHTNING, harm::LIGHTNING);
			break;
		case wizards::FLAMELICK:
			burst_of(w, burst::FLAME, harm::FIRE);
			break;
		case wizards::UPDRAFT:
			burst_of(w, burst::UPDRAFT, harm::PHYSICAL);
			break;
		case wizards::FORCE_BLAST:
			burst_of(w, burst::FORCE, harm::PHYSICAL);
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
			using stones = stone::brain<boulder>;
			w.lob(stones::SPEED, stones::GRAVITY);
			w.aim(dir);
			w.eye(from);
			from[1] -= 8 * unit + along(1 << 14, stones::GIRTH);
			for (int i = 0; i < 3; i++)
				from[i] += space::mul(48 * unit, dir[i]);
			loose(shots::free_of(boulders_), w, from, dir, stones::SPEED);
			break;
		}
		case wizards::LEVITATE:
			if (w.begins) {
				const int32_t lift[3] = { 0, along(1 << 14, hold::brain<wizard>::LEVITATE_LIFT), 0 };
				push(w, lift);
			}
			break;
		case wizards::SACRIFICE:
			rite_of(w, rite::SACRIFICE);
			break;
		case wizards::GRIMFEAST:
			rite_of(w, rite::GRIMFEAST);
			break;
		case wizards::BEAR_SPELL:
			w.beast.turn();
			break;
		default: // not here yet (spells.h), so not held
			break;
		}
	}

	// The light of a pellet of w's, which has met something at at already.
	void show_pellet(const wizard & w, const int32_t at[3]) {
		int32_t dir[3], right[3], up[3];
		dart & d = shots::free_of(darts_);
		d.flying = false;
		d.burst = true;
		d.as = w.weapon().is == wizards::THORNBLAST ? dart::thorn : dart::pebble;
		w.eye(d.hand);
		w.aim(dir);
		w.across(right, up);
		for (int i = 0; i < 3; i++)
			d.hand[i] += along(dir[i], 1000) - along(right[i], 300);
		d.hand[1] -= metre * 3 / 10;
		memcpy(d.pos, at, sizeof d.pos);
		memcpy(d.was, at, sizeof d.was);
	}

	// A burst's light at at.
	void show_puff(const int32_t at[3], dart::look as) {
		dart & d = shots::free_of(darts_);
		d.flying = false;
		d.burst = true;
		d.as = as;
		memcpy(d.pos, at, sizeof d.pos);
		memcpy(d.was, at, sizeof d.was);
	}

	// Combat.apply_aoe_damage: by's blast at at, or nobody's, the same for all it reaches but spared.
	void blast(const int32_t at[3], int by, int32_t damage, int32_t radius, harm does, int spared = nobody) {
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			if (i != spared && !w.dead && space::distance(at, w.pos, false) <= int64_t(radius) * metre / 1000 && open(at, w))
				hurt(w, damage, by == nobody ? w : who(by), does);
		}
	}

	// Combat.apply_aoe_knockback: w away from at, at speed there and nothing radius off. Up as much as away, if lifts, and then
	// no faster that way for having been so already. False if it isn't there, or not in the open.
	bool shove(wizard & w, const int32_t at[3], int32_t speed, int32_t radius, bool lifts = false) {
		const int64_t r = int64_t(radius) * metre / 1000, d = space::distance(at, w.pos, false);
		if (w.dead || d > r || !open(at, w))
			return false;
		int32_t give = static_cast<int32_t>(speed * (r - d) / r); // thousandths of a metre a second
		int32_t dir[3], vel[3];
		for (int k = 0; k < 3; k++) // from right in the middle there is no way out but up
			dir[k] = d > metre / 100 ? static_cast<int32_t>(((int64_t(w.pos[k]) - at[k]) << 14) / d) : k == 1 ? 1 << 14 : 0;
		if (lifts) {
			const int32_t up = dir[1] + (1 << 14);
			const int32_t len = static_cast<int32_t>(space::isqrt(int64_t(dir[0]) * dir[0] + int64_t(up) * up + int64_t(dir[2]) * dir[2]));
			if (len > 1 << 7) {
				dir[0] = (dir[0] << 14) / len, dir[1] = (up << 14) / len, dir[2] = (dir[2] << 14) / len;
				int64_t so = 0; // how fast it goes that way
				for (int k = 0; k < 3; k++)
					so += int64_t(moving(w).velocity[k].raw) * dir[k] >> 14;
				give -= static_cast<int32_t>(so * 1000 / metre);
			}
		}
		for (int k = 0; k < 3; k++)
			vel[k] = along(dir[k], give);
		push(w, vel);
		return true;
	}

	pmove::player & moving(wizard & w) { return w.id == you ? walk::body() : rival_.body.mover; }

	// w, on the way it is going, by speed.
	void kick(wizard & w, int32_t speed) {
		const pmove::player & p = moving(w);
		const int64_t so = space::length(p.velocity[0].raw, p.velocity[1].raw, p.velocity[2].raw);
		if (so <= metre / 10)
			return;
		int32_t vel[3];
		for (int k = 0; k < 3; k++)
			vel[k] = along(static_cast<int32_t>((int64_t(p.velocity[k].raw) << 14) / so), speed);
		push(w, vel);
	}

	// Another's shots within radius of w and in the open, away from it.
	template <class Shot, int N> void deflect(const wizard & w, Shot (&all)[N], int32_t speed, int32_t radius) {
		const int64_t r = int64_t(radius) * metre / 1000;
		for (Shot & s : all) {
			const int64_t d = space::distance(w.pos, s.pos, false);
			if (!s.flying || s.owner == w.id || d > r || d < metre / 10 || !mover::clear_line(*walk::world(), w.pos, s.pos))
				continue;
			const int32_t give = static_cast<int32_t>(speed * (r - d) / r);
			for (int k = 0; k < 3; k++)
				s.vel[k] += along(static_cast<int32_t>(((int64_t(s.pos[k]) - w.pos[k]) << 14) / d), give);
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
		if (does == harm::DEATH) // StatusSystem.on_damage_dealt
			w.ails.poison();
		else if (does == harm::FIRE)
			w.ails.burn();
		else if (does == harm::ICE)
			w.ails.frost(wizard::ailments::FROST_TIME);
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
		w.remains = damage <= rite::brain<wizard>::BURSTS_OVER;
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
			n = light_of(at, p.mind.team_no, 0x3E79, 0xCFFF, out, n);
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
		sprites::draw_list<wizards + goals::all::max_items + max_hunters + max_boulders> list(eye);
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
				at[1] += along(1 << 14, stone::brain<boulder>::GIRTH) - stones_middle;
				list.add(stone_, [&] { return sprites::column_of(stone_, anims::idle, b.age_ms, false); }, yaw_of(b.vel[0], b.vel[2]), at);
			}
		if (sheet_ >= 0 && !alone_ && (!rival_.dead || rival_.remains)) {
			int32_t feet[3];
			space::between(rival_.was, rival_.pos, a, feet);
			feet[1] -= mover::body_feet;
			list.add(sheet_, sprites::column_of(sheet_, rival_.anim, rival_.anim_ms, rival_.anim >= anims::staff), rival_.yaw8 >> 8, feet);
		}
		n += list.onto(out + n);
		for (int i = 0; i < wizards; i++)
			n = beam_of(who(i), eye, a, out, n);
		// What ails the bot, a light on it: fire's, poison's, frost's.
		static constexpr uint16_t ailing[] = { 0, 0x4FE6, 0xFC40, 0x7E7F };
		for (int s = status::POISON; s <= status::FROSTED; s++)
			if (rival_.ailing(s)) {
				int32_t at[3];
				space::between(rival_.was, rival_.pos, a, at);
				at[1] += (s - status::BURNING) * metre / 2;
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
			o.column = static_cast<int16_t>(sprites::column_of(hand, busy ? player_.anim : anims::idle, busy ? player_.anim_ms : 0, busy));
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
		} else if (const bool scored = goals_.flags() || chains_.scores(); (scored || player_.ailing() || player_.hidden()) && rows_max > 1) {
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
			add(player_.ailing(status::BURNING), "BURNING");
			add(player_.ailing(status::FROSTED), "FROZEN");
			add(player_.ailing(status::POISON), "POISONED");
			add(goals_.carried_by(you), "CARRYING");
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
		auto mix = [&](int64_t v) {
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
		return h;
	}

private:
	uint32_t clock_ms_ = 0, said_ms_ = 0, quiet_ms_ = 0, generation_ = 0;
	uint32_t told_ms_ = 0;
	char told_[80] {}; // the map's last words to you
	int sheet_ = -1, grail_ = -1, skull_ = -1, bird_ = -1, stone_ = -1, bears_hand_ = -1, hand_[sizeof wizards::wizard::carries / sizeof(wizards::weapon)] {};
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
		m.pos[1] += static_cast<int32_t>(int64_t(comet::brain<meteor>::SKY) * metre / 1000);
		memcpy(m.was, m.pos, sizeof m.was);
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
		loose(d, w, from, dir, d.mind.speed());
	}

	// One pulse of a ray of w's, or a bolt of lightning: there at once.
	void pulse(wizard & w, ray::Kind kind, harm does) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by, & on;
			harm does;
			void strike(real damage) { world.hurt(on, damage, by, does); }
			void mend(real health) { on.heal(health, true); }
			void feed(real health) { by.heal(health, true); }
		};
		using rays = ray::brain<body>;
		const int met = aim_beam(w, kind == ray::LIGHTNING ? rays::LIGHTNING_REACH : rays::REACH);
		if (!w.ray.left_ms || w.ray.of != w.weapon().is)
			memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
		w.ray.of = w.weapon().is;
		w.ray.left_ms = kind == ray::LIGHTNING ? beam::zap_for : w.spell().show_ms;
		if (met == nobody)
			return;
		body on { *this, w, who(met), does };
		rays beam;
		beam.body = &on;
		beam.land(kind, w.side == on.on.side, false); // it is all one box: there is no head to it
	}
	// Where w's aim meets something, reach off at most: there w's beam ends. Whom it met.
	int aim_beam(wizard & w, int32_t reach) {
		int32_t from[3], dir[3];
		int met;
		w.eye(from);
		w.aim(dir);
		for (int i = 0; i < 3; i++)
			w.ray.end[i] = from[i] + along(dir[i], reach);
		w.ray.met = trace(w.id, from, w.ray.end, met);
		return met;
	}
	// w's beam, ms on: a ray that is held goes where w looks; any other is over soon.
	void hold_ray(wizard & w, uint32_t ms) {
		beam & r = w.ray;
		if (!r.left_ms)
			return;
		const bool held = w.holds_ray();
		r.left_ms = r.left_ms > ms && (held || r.of == wizards::LIGHTNINGBOLT) ? r.left_ms - ms : 0;
		if (!held)
			return;
		using rays = ray::brain<wizard>;
		memcpy(r.was, r.end, sizeof r.was);
		w.take_aim(INT32_MAX);
		aim_beam(w, rays::REACH);
	}

	// A burst of w's: where it aims, or round it.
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
				by.eye(at);
				const int32_t from[3] = { at[0], at[1], at[2] };
				by.aim(dir);
				for (int i = 0; i < 3; i++)
					at[i] += along(dir[i], reach);
				world.trace(by.id, from, at, met);
				for (int i = 0; i < 3; i++)
					at[i] -= along(dir[i], 100); // off what it met
				const bool fire = does == harm::FIRE;
				world.show_puff(at, fire ? dart::flame : dart::gust);
				platform::play_voice(fire ? "flamelick_hit" : "updraft_hit");
			}
			void hurt_near(real damage, real radius) { world.blast(at, by.id, damage, radius, does); }
			void lift(real speed, real radius) {
				for (int i = 0; i < wizards; i++)
					world.shove(world.who(i), at, speed, radius, true);
			}
			void kick(real speed) { world.kick(by, speed); }
			void blow(real speed, real radius, real damage) {
				world.deflect(by, speed, radius);
				wizard & other = world.who(1 - by.id);
				if (!world.shove(other, by.pos, speed, radius))
					return;
				world.show_puff(other.pos, dart::gust);
				world.hurt(other, damage, by, does);
			}
		};
		body where { *this, w, does, {} };
		burst::brain<body> spell;
		spell.body = &where;
		spell.cast(kind);
	}

	// The archmage's comet: on whom w aims at, if there is anyone.
	void call_comet(const wizard & w) {
		struct body {
			using real = int32_t;
			const wizard & by, & on;
			int32_t from[3], dir[3];
			int32_t foes() const { return on.dead ? 0 : 1; }
			real how_far(int32_t) const { return space::thousandths(space::distance(from, on.pos, false)); }
			real facing(int32_t) const {
				const int64_t far = space::distance(from, on.pos, false);
				int64_t along_it = 0;
				for (int k = 0; k < 3; k++)
					along_it += (int64_t(on.pos[k]) - from[k]) * dir[k];
				return far ? static_cast<int32_t>((along_it / far * 1000) >> 14) : 0;
			}
			bool in_sight(int32_t) const { return mover::clear_line(*walk::world(), from, on.pos); }
		};
		body sky { w, who(1 - w.id), {}, {} };
		w.eye(sky.from);
		w.aim(sky.dir);
		comet::brain<body> spell;
		spell.body = &sky;
		const bool found = spell.pick() >= 0;
		if (found)
			drop_comet(sky.on.id, w.id);
		platform::play_voice(found ? "comet_cast" : "comet_miss");
	}

	// Sacrifice, and Grimfeast.
	void rite_of(wizard & w, rite::Kind kind) {
		struct body {
			using real = int32_t;
			arena & world;
			wizard & by, & other;
			static bool near(const wizard & a, const wizard & b, real radius) { return space::distance(a.pos, b.pos, false) <= int64_t(radius) * metre / 1000; }
			void show_ring() { world.show_puff(by.pos, dart::halo); }
			int32_t foes_near(real radius) { return !other.dead && near(by, other, radius); }
			void bless(int32_t, real health) { other.heal(health, true); }
			void blind(int32_t) {} // the bot has no screen to go white
			real life_of(int32_t) { return other.health; }
			void wound(int32_t, real damage) { world.hurt(other, damage, by); }
			void perish() { world.hurt(by, by.health, by); }
			bool eat(real radius) {
				const bool there = other.dead && other.remains && near(by, other, radius);
				platform::play_voice(there ? "grimfeast" : "comet_miss");
				other.remains = other.remains && !there;
				return there;
			}
			void feast() { by.heal(by.is->health, true); }
		};
		body where { *this, w, who(1 - w.id) };
		rite::brain<body> spell;
		spell.body = &where;
		spell.cast(kind);
	}

	// w's beam, from its hand: yours is in your view's lower half.
	int beam_of(const wizard & w, const int32_t eye[3], int32_t a, sprites::item * out, int n) const {
		const beam & r = w.ray;
		if (!r.left_ms)
			return n;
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
		uint32_t dice = clock_ms_ * 2654435761u ^ w.id;
		for (int k = 0; k <= parts; k++) {
			int32_t at[3];
			for (int i = 0; i < 3; i++) {
				at[i] = from[i] + static_cast<int32_t>((int64_t(to[i]) - from[i]) * k / parts);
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

	// A dart's light and the trail behind it, or where it hit.
	static int light_of(const dart & d, int32_t a, sprites::item * out, int n) {
		// Its glow's colour, and its middle's: the sprites' and the beams' in the game.
		static constexpr uint16_t colours[][2] = { { 0x5C9F, 0xFFFF }, { 0x26C6, 0xCFF9 }, { 0x91FF, 0xFFFF }, { 0x033F, 0xAEFF }, { 0x4622, 0xCFEB }, { 0x9BE5, 0xDE12 },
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

	template <class Shot, int N> static void fly(Shot (&all)[N], uint32_t ms) {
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
			at[i] = visitor { w.pos, static_cast<uint8_t>(w.dead || (i == you && loop::flying()) ? none : w.side), w.side, w.yaw8 >> 8 };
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
			for (ball & b : balls_)
				b.flying = b.burst = false;
			for (dart & d : darts_)
				d.flying = d.burst = false;
			for (meteor & m : comets_)
				m.flying = m.burst = false;
			for (hunter & h : hunters_)
				h.flying = h.burst = false;
			for (boulder & b : boulders_)
				b.flying = false;
			spawn(player_);
			spawn(rival_);
		}
	}

	void add_rival() {
		const pmove::player at = rival_.body.mover;
		int32_t feet[3] = { rival_.pos[0], rival_.pos[1] - mover::body_feet, rival_.pos[2] };
		mover::add(rival_.body, *walk::world(), feet);
		rival_.body.mover = at;
		mover::place(rival_.body, feet);
		if (rival_.dead)
			mover::park(rival_.body);
		else
			rival_.body.world.place(rival_.body.mover);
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
			generation_ = walk::generation();
			if (rival_.body.in && in_ == generation_) { // still in the simulator, parked
				const int32_t feet[3] = { w.pos[0], w.pos[1] - mover::body_feet, w.pos[2] };
				mover::place(rival_.body, feet);
				rival_.body.world.place(rival_.body.mover);
			} else {
				add_rival();
			}
			in_ = generation_;
		}
	}
	bool started_ = false; // someone is on a mark
	bool alone_ = false; // there is no bot
	int openest_ = 1;
	space::dice luck_;
	uint32_t in_ = 0; // the generation of the simulator the bot's body is in
};

// --- What the brains ask ---

inline void wizard::hurt(real damage) { world->hurt(*this, damage, *this); }

inline int32_t wizard::pull(bool secondary, real) {
	if (secondary)
		return trigger::REFUSED;
	const spells::spell & what = spell(); // it may hold another once it is cast
	rests = what.cooldown;
	if (swing())
		return trigger::FIRED;
	const int32_t costs = price();
	if (mana < costs)
		return trigger::DENIED;
	mana -= costs;
	begins = !lasting.paid;
	if (id == you)
		lasting.cast(what.drain);
	take_aim(INT32_MAX);
	world->cast(*this);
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
	using bears = bear::brain<wizard>;
	const bool bites = weapon().is == wizards::BEAR_BITE;
	if (!bites && weapon().is != wizards::STAFF)
		return false;
	const int32_t reach = bites ? bears::BITE_REACH : staff_brain::REACH;
	take_aim(along(1 << 14, reach) + metre / 2);
	const bool met = blow.swing(reach, bites ? bears::BITE_DAMAGE : staff_brain::DAMAGE);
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
	int32_t from[3], dir[3], to[3];
	eye(from);
	aim(dir);
	for (int i = 0; i < 3; i++)
		to[i] = from[i] + along(dir[i], reach);
	return world->trace(id, from, to, struck);
}

inline void wizard::strike(real damage) {
	if (struck >= 0)
		world->hurt(world->who(struck), damage, *this);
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

inline int32_t wizard::stray(real most) { return world->luck(-most, most); }

inline bool wizard::pellet(real right, real up, real reach, real damage) {
	int32_t from[3], dir[3], to_right[3], to_up[3], to[3];
	eye(from);
	aim(dir);
	across(to_right, to_up);
	for (int i = 0; i < 3; i++) {
		dir[i] += (to_right[i] * right + to_up[i] * up) / 1000;
		to[i] = from[i] + along(dir[i], reach);
	}
	int on;
	holed = world->trace(id, from, to, on);
	if (!holed)
		return false;
	world->show_pellet(*this, to);
	if (on != nobody)
		world->hurt(world->who(on), damage, *this);
	for (int i = 0; i < 3; i++)
		hole[i] = to[i] - along(dir[i], 50);
	return on != nobody;
}

inline void wizard::splash(real radius, real damage) {
	wizard & other = world->who(1 - id);
	if (holed && !other.dead && space::distance(hole, other.pos, false) <= int64_t(radius) * metre / 1000 && world->open(hole, other))
		world->hurt(other, damage, *this);
}

inline bool ball::fly(real dt) { return advance(dt); }

inline void dart::strike(real damage) {
	if (met != nobody)
		world->hurt(world->who(met), damage, world->who(owner), does);
}
inline void dart::press() {
	if (met == nobody)
		world->press(pos, world->who(owner));
}
inline void dart::show_hit() {
	burst = true;
	age_ms = 0;
	platform::play_voice("bolt_hit");
}

inline bool missile::advance(real dt) {
	int32_t to[3];
	for (int i = 0; i < 3; i++)
		to[i] = pos[i] + static_cast<int32_t>(int64_t(vel[i]) * dt / 1000);
	int whom;
	const bool stopped = world->trace(owner, pos, to, whom);
	met = static_cast<int8_t>(whom);
	memcpy(pos, met == nobody ? to : world->who(met).pos, sizeof pos); // Projectile's: at a body's middle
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
	const int64_t far = space::distance(pos, to, false);
	for (int i = 0; i < 3; i++) {
		vel[i] = far ? along(static_cast<int32_t>(((int64_t(to[i]) - pos[i]) << 14) / far), comet::brain<meteor>::SPEED) : 0;
		pos[i] += static_cast<int32_t>(int64_t(vel[i]) * dt / 1000);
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
	const auto whole = [](int32_t v[3]) { // to a length of 1
		const int64_t len = space::isqrt(int64_t(v[0]) * v[0] + int64_t(v[1]) * v[1] + int64_t(v[2]) * v[2]);
		for (int i = 0; len && i < 3; i++)
			v[i] = static_cast<int32_t>((int64_t(v[i]) << 14) / len);
		return len;
	};
	const int32_t so = dot(dir, to);
	if (so >= c) {
		memcpy(dir, to, 3 * sizeof *dir);
		return;
	}
	int32_t aside[3]; // the way to it from dir, square to that
	for (int i = 0; i < 3; i++)
		aside[i] = to[i] - space::mul(dir[i], so);
	if (whole(aside) < 1 << 6) // right behind it: any way will do
		aside[0] = -dir[2], aside[1] = 1 << 10, aside[2] = dir[0], whole(aside);
	for (int i = 0; i < 3; i++)
		dir[i] = space::mul(dir[i], c) + space::mul(aside[i], s);
	whole(dir);
}

inline void hunter::set_out(seeker::Kind kind) {
	using seeks = seeker::brain<hunter>;
	const bool skull = kind == seeker::SKULL;
	mind.begin(kind);
	nose.body = this;
	nose.sees = skull ? seeks::SKULL_SEES : seeks::BIRD_SEES;
	nose.turns = skull ? seeks::SKULL_TURNS : seeks::BIRD_TURNS;
	nose.looks_every = skull ? seeks::SKULL_LOOKS : seeks::BIRD_LOOKS;
}
inline void hunter::turned_aside() {
	const int64_t far = space::length(vel[0], vel[1], vel[2]);
	for (int i = 0; far && i < 3; i++)
		way[i] = static_cast<int32_t>((int64_t(vel[i]) << 14) / far);
}
inline bool hunter::prey_lives() { return !world->who(prey()).dead; }
inline bool hunter::find(real sees) {
	const wizard & w = world->who(prey());
	return !w.dead && space::distance(pos, w.pos, false) < int64_t(sees) * metre / 1000 && world->open(pos, w);
}
inline void hunter::turn(real degrees, real dt) {
	const int32_t * at = world->who(prey()).pos;
	const int64_t far = space::distance(pos, at, false);
	int32_t to[3];
	for (int i = 0; i < 3; i++)
		to[i] = far ? static_cast<int32_t>(((int64_t(at[i]) - pos[i]) << 14) / far) : way[i];
	turn_to(way, to, degrees, dt);
}
inline int32_t hunter::fly(real dt) {
	const int32_t from[3] = { pos[0], pos[1], pos[2] };
	for (int i = 0; i < 3; i++)
		vel[i] = along(way[i], mind.speed());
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
		if (space::distance(nearest, w.pos, false) <= int64_t(seeker::brain<hunter>::GIRTH) * metre / 1000) {
			met = static_cast<int8_t>(w.id);
			memcpy(pos, w.pos, sizeof pos);
		}
	}
	return met != nobody ? seeker::SOMEONE : stopped ? seeker::MAP : seeker::NOTHING;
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
	static constexpr int32_t up[3] = { 0, 1 << 14, 0 };
	turn_to(way, up, degrees, dt);
	for (int i = 0; i < 3; i++) {
		vel[i] = along(way[i], mind.speed());
		pos[i] += static_cast<int32_t>(int64_t(vel[i]) * dt / 1000);
	}
}

// --- A rolling stone's body ---

inline void boulder::roll(real dt) {
	using stones = stone::brain<boulder>;
	if (!flying)
		return;
	vel[1] -= static_cast<int32_t>(int64_t(along(1 << 14, stones::GRAVITY)) * dt / 1000);
	for (int bounces = 0; bounces < 3 && dt > 0; bounces++) {
		int32_t to[3], out[3], at[3];
		int most = 0; // the way it goes furthest
		for (int i = 0; i < 3; i++) {
			at[i] = to[i] = pos[i] + static_cast<int32_t>(int64_t(vel[i]) * dt / 1000);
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
	world->hurt(world->who(met), static_cast<int32_t>(int64_t(whole) * impact / full), world->who(owner));
}

inline const wizard & rival::foe() const { return static_cast<const arena *>(world)->who(you); }

inline bool rival::foe_seen() {
	if (foe().dead)
		return false;
	int32_t from[3];
	eye(from);
	if (!mover::clear_line(body.world, from, foe().pos))
		return false;
	memcpy(foe_at, foe().pos, sizeof foe_at);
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

inline int32_t rival::foe_distance() { return space::thousandths(space::distance(pos, foe().pos, false)); }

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
