// Two wizards of any class, the player and a bot, with the staff and the spells there are (spells.h); or the player alone, to look
// round. What they do is the game's own GDScript, src/shared/, as the C++ lite-godot's gdsub.py makes of it (*_gen.h): when
// the trigger fires, what a staff's blow, a fireball and a bolt do, how the bot plays. This is the match between
// them, on the engine's map and movement; they, and what they cast and plant, are each in a file of its own, by
// its name in Godot, and so is most of what the arena does: below it says where.
//
// Lengths are Q16 map units, 40 to the metre; health, mana and the scripts' numbers thousandths.
// Integer only: the same keys tick by tick give the same match on every machine.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "beanstalk.h"
#include "bot.h"
#include "brushes.h"
#include "burst_gen.h"
#include "caption.h"
#include "chains.h"
#include "clone.h"
#include "doors.h"
#include "fissure.h"
#include "game_consts.h"
#include "geom_util.h"
#include "goals.h"
#include "hurts.h"
#include "mover.h"
#include "pellets_gen.h"
#include "player.h"
#include "projectiles.h"
#include "ray_gen.h"
#include "render.h"
#include "spawns.h"
#include "sprites.h"
#include "thornplant.h"
#include "trains.h"
#include "walk.h"

namespace ww {

constexpr uint32_t told_for = 4000; // the map's words stay up, ms
constexpr uint32_t quiet_for = 8000; // the bot out of the fight this long, ms, is put back in it

class arena : public chains::game {
public:
	static constexpr int max_lights = 24; // of the pickups that are models
	static constexpr int max_visible = 100; // the hand is the last of them: of bolts, those there is room for

	// The match from its start on map, begun, its sheets loaded: you as yours and the bot as theirs, both alive, on their marks;
	// or without the bot, if theirs is wizards::elements.
	void enter(const uint8_t * map, wizards::element yours, wizards::element theirs);
	void tick(uint32_t ms);
	// Everything a tick can change, for one machine to be held against another.
	uint64_t hash() const;

	// How it looks (effects.h).
	// The frame's sprites (app::sprites): the lights of pickups and flags, the flags and the bot, then what flies, then your hand.
	int visible(const int32_t eye[3], int32_t a, sprites::item * out) const;
	dart & show_puff(const int32_t at[3], dart::look as);
	void show_shot(const int32_t from[3], const int32_t at[3], dart::look as) { memcpy(show_puff(at, as).hand, from, sizeof dart::hand); }
	// The HUD (hud_text.h): your health, mana and spell; over them, after a death, the score.
	int caption(caption::rows & out, int rows_max) const;

	// Who and what is in it.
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
	uint32_t clock() const { return clock_ms_; }
	bool is_grail(const goals::item & t) const { return grail_ >= 0 && t.flag_model; }

	// Where a wizard may start (spawn_system.h).
	static void mark(int i, int32_t out[3]);
	static int marks() { return renderer::num_cameras(); }
	static bool facing(const int32_t a[3], const int32_t b[3]);
	static int openest();
	int open_mark() const { return openest_; } // the mark that faces the most others
	int starts() const { return starts_; } // how often you have been put somewhere to start
	// Whether the map has each side start from its own base.
	bool bases() const { return spawns_.has(blue) && spawns_.has(red); }

	// What meets what, and what comes of it (combat.h).
	// The world as wizard i's traces see it: with everyone but i.
	walk_player::player_world & seen_by(int i) { return i == you ? *walk::world() : rival_.body.world; }
	bool trace(int i, const int32_t a[3], int32_t b[3], int & whom, int32_t * normal = nullptr);
	bool trace_aim(const wizard & w, int32_t reach, int32_t dir[3], int32_t end[3], int & whom);
	int body_at(const int32_t at[3], int other) const;
	// Whether nothing of the map is between a blast at at and w's middle (Combat.los_blocked).
	bool open(const int32_t at[3], const wizard & w) { return mover::clear_line(*walk::world(), at, w.pos); }
	void wound(int whom, int32_t damage, wizard & by, harm does = harm::PHYSICAL);
	void hurt(wizard & w, int32_t damage, wizard & by, harm does = harm::PHYSICAL);
	void blast(const int32_t at[3], int by, int32_t damage, int32_t radius, harm does, int spared = nobody);
	bool shove(wizard & w, const int32_t at[3], int32_t speed, int32_t radius, int32_t lift = 0);
	void launch(wizard & w, const int32_t dir[3], int32_t lift, int32_t speed);
	void push(wizard & w, const int32_t dir[3], int32_t speed);
	void push(wizard & w, const int32_t vel[3]);
	void kick(wizard & w, int32_t speed, int32_t from);
	void deflect(const wizard & w, int32_t speed, int32_t radius);
	pmove::player & moving(wizard & w) { return w.id == you ? walk::body() : rival_.body.mover; }
	int32_t so_fast(wizard & w, const int32_t dir[3]);

	// What a spell does as it is cast (weapons.h), and what the plants, the clone and the shots ask for.
	bool ready(const wizard & w);
	void cast(wizard & w);
	void let_go() { stalk_.hands.let_go(); }
	int32_t thorn_price() { return thorns_.hands.price(); }
	void spit(const int32_t from[3], const int32_t dir[3]);
	void fool(bool now) { rival_.fooled = now && !rival_.dead && !alone_; }
	void tell(const char * said) { say(said, you); }
	// What is at at, on the map, used by w from afar.
	void press(const int32_t at[3], const wizard & w) { doors_.use(at, w.side); }
	int32_t luck(int32_t from, int32_t to) { return luck_.roll(from, to); }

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

	bool started_ = false; // someone is on a mark
	bool alone_ = false; // there is no bot
	int openest_ = 1;
	space::dice luck_;

	// What the map's chains have it do (chains.h's game).
	void say(const char * said, int about) override;
	void sound(const char * path, const int32_t * at) override;
	void comet(int on) override;
	void remove_plants() override;
	void respawn_all() override { respawn_all_ = true; } // once the tick is over: a script asks for each player
	void score(int whom, int32_t points) override { who(whom).kills += points; }
	int32_t roll(int32_t from, int32_t to) override { return luck_.roll(from, to < from ? from : to); }

	// The rest of a tick (arena_impl.h).
	void clear();
	template <class Shot, int N> static void clear(Shot (&all)[N]);
	void use();
	void walk_rival();
	template <class Tick> void touch_map(Tick tick);
	template <class Shot, int N> __attribute__((noinline)) static void fly(Shot (&all)[N], uint32_t ms);

	// And of the others.
	// spawn_system.h
	void spawn(wizard & w);
	void face_you();
	int mark_facing(const wizard & other, team side);
	void stand(wizard & w, int at);
	void put(wizard & w, int yaw);
	// combat.h
	template <class Shot, int N> void deflect(const wizard & w, Shot (&all)[N], int32_t speed, int32_t radius);
	// weapons.h
	template <class Shot> Shot & loose(Shot & s, const wizard & w, const int32_t from[3], const int32_t dir[3], int32_t speed);
	void throw_dart(const wizard & w, bolt::Kind kind, dart::look as, harm does, const int32_t from[3], const int32_t dir[3]);
	void drop_comet(int on, int by);
	void pellets_of(wizard & w, pellets::Kind kind, const int32_t dir[3], const int32_t right[3], const int32_t up[3]);
	void burst_of(wizard & w, burst::Kind kind, harm does);
	void force_of(wizard & w);
	void call_comet(const wizard & w);
	void sacrifice(wizard & w);
	void grimfeast(wizard & w);
	// beam_system.h
	void pulse(wizard & w, ray::Kind kind, harm does);
	void zap(wizard & w);
	void charge_on(wizard & w, uint32_t ms);
	void hold_ray(wizard & w, uint32_t ms);
	int throw_beam(wizard & w, int32_t reach, uint32_t show_ms);
	int aim_beam(wizard & w, int32_t reach);
	// effects.h
	int beam_of(const wizard & w, const int32_t eye[3], int32_t a, sprites::item * out, int n) const;
};

} // namespace ww

// What it does, and they do in it, now that all of them are declared.
#include "arena_impl.h"
#include "beam_system.h"
#include "beanstalk_impl.h"
#include "bot_impl.h"
#include "clone_impl.h"
#include "combat.h"
#include "effects.h"
#include "fissure_impl.h"
#include "hud_text.h"
#include "planter_impl.h"
#include "player_impl.h"
#include "projectiles_impl.h"
#include "spawn_system.h"
#include "thornplant_impl.h"
#include "weapons.h"
