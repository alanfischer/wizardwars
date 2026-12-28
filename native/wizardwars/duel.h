// Two Fire Wizards, the player and a bot, with the staff and the fireball. What they do is the
// game's own GDScript, src/brains/, as the C++ lite-godot's gdsub.py makes of it (*_gen.h): when
// the trigger fires, what a staff's blow and a fireball do, how the bot plays. This is their bodies:
// what each brain sees, and what comes of what it says, on the engine's map and movement.
//
// Lengths are Q16 map units, 40 to the metre; health, mana and the brains' numbers thousandths.
// Integer only: the same keys tick by tick give the same duel on every machine.
#pragma once
#include <stdint.h>
#include <string.h>

#include "anims.h"
#include "brushes.h"
#include "caption.h"
#include "doors.h"
#include "draw_list.h"
#include "duel_bot_gen.h"
#include "fireball_gen.h"
#include "goods.h"
#include "hud.h"
#include "loop.h"
#include "mover.h"
#include "platform.h"
#include "shots.h"
#include "staff_gen.h"
#include "trigger_gen.h"
#include "walk.h"

namespace duel {

using space::metre;

class arena;
struct wizard;

constexpr int32_t full = 100000; // health and mana (wizard.gd)
constexpr uint32_t respawn_ms = 5000; // player.gd's RESPAWN_DELAY
constexpr int32_t eye_height = pmove::eye_above_origin << 16; // over the centre of a wizard's box
constexpr int32_t unit = 1 << 16; // a map unit
enum { you = 0, bot = 1, wizards = 2 };
enum team : uint8_t { none = 0, blue = 1, red = 2 }; // GameConsts.Team, the map's team_no

// v thousandths of a metre (of a metre a second) along dir (Q14).
inline int32_t along(int32_t dir, int32_t v) { return static_cast<int32_t>(int64_t(dir) * v * metre / 1000 >> 14); }

// A fireball, as src/projectiles/fireball.gd is in Godot.
struct ball : shots::shot {
	using real = int32_t;
	arena * world = nullptr;
	int owner = 0;
	fireball::brain<ball> mind;

	bool fly(real dt);
	void show_burst();
	void push_out(real speed, real radius);
	void hurt_near(real damage, real radius);
	void gone() { flying = false; }
};
constexpr int max_balls = 6; // a caster's 1.7 s apart, and none flies longer than 5 s
constexpr int32_t contact_radius = metre * 3 / 5; // Projectile.contact_radius
constexpr uint32_t burst_ms = 500;
// ww_chasm's walls across its bases, till its script takes them away: three of its walltimer's 15 s, the first at once.
constexpr uint32_t walls_ms = 30000;
constexpr uint32_t quiet_for = 8000; // the bot out of the fight this long, ms, is put back in it

struct wizard {
	using real = int32_t;
	using staff_brain = staff::brain<wizard>;
	using ball_brain = fireball::brain<ball>;

	arena * world = nullptr;
	int id = you;
	team side = blue;
	bool dead = false;
	uint32_t dead_ms = 0;
	int32_t health = full, mana = full;
	int kills = 0;
	int32_t pos[3] {}, was[3] {}; // the centre of its box, now and at the tick before
	int yaw8 = 0, pitch8 = 0; // where it looks, Q8, 1024 to a turn
	int held = duel_bot::STAFF; // what it holds
	bool trigger_down = false;
	trigger::brain<wizard> trig;
	staff_brain blow;
	anims::anim anim = anims::idle; // its body's, and for you the hand's
	uint32_t anim_ms = 0;

	void eye(int32_t out[3]) const {
		memcpy(out, pos, sizeof pos);
		out[1] += eye_height;
	}
	// The way it looks, Q14.
	void look(int32_t dir[3]) const {
		const int yaw = yaw8 >> 8, pitch = pitch8 >> 8;
		const int32_t flat = space::cos1024(pitch);
		dir[0] = space::mul(space::way_x(yaw), flat);
		dir[1] = space::sin1024(pitch);
		dir[2] = space::mul(space::way_z(yaw), flat);
	}
	void show(anims::anim a) {
		anim = a;
		anim_ms = 0;
	}
	// A one-off animation of a, till it is over.
	bool acting() const { return anim == anims::staff ? anim_ms < 540 : anim == anims::cast && anim_ms < 720; }
	void pick(int what) { // another spell: the trigger starts afresh, as LocalPlayer.set_weapon's does
		if (what == held)
			return;
		held = what;
		trig.reset();
		show(anims::idle);
	}

	// The trigger's (trigger_brain_host.gd).
	bool armed() const { return !dead; }
	bool charges() const { return false; }
	bool repeats() const { return held == duel_bot::STAFF; }
	int32_t rest_ms() const { return held == duel_bot::STAFF ? staff_brain::COOLDOWN : ball_brain::COOLDOWN; }
	int32_t pull(bool secondary, real);
	bool charge_up() { return false; }
	real charge_down() { return -1; }
	void hold_over() {}
	// The staff's (staff_brain_host.gd).
	bool meets(real reach);
	void strike(real damage);
	int struck = -1; // the wizard the staff met, or -1: the map
};

// The bot: a wizard with a mind, walking by pmove as the player does.
struct rival : wizard {
	mover::body body;
	duel_bot::brain<rival> mind;
	pmove::command step {};
	int32_t foe_at[3] {}; // where it last saw them
	space::dice luck;

	const wizard & foe() const;
	bool foe_seen();
	real foe_distance();
	bool can_cast() { return mana >= ball_brain::MANA_COST; }
	void face(real dt);
	bool faced();
	void go(int32_t ahead, int32_t side);
	void hold(int32_t weapon, bool down) {
		pick(weapon);
		trigger_down = down;
	}
	int32_t roll(int32_t n) { return luck.roll(0, n - 1); }
};

class arena {
public:
	static constexpr int max_visible = 2 * goods::all::max_pickups + 1 + 5 * max_balls + 1;

	// The duel from its start on map, begun, its sheets loaded: both alive, on their marks.
	void enter(const uint8_t * map) {
		goods_.find(map);
		brushes::find(map);
		doors_.find();
		luck_ = space::dice {};
		player_ = wizard {};
		rival_ = rival {};
		for (ball & b : balls_)
			b = ball {};
		clock_ms_ = said_ms_ = quiet_ms_ = 0;
		player_.id = you;
		rival_.id = bot;
		player_.side = blue;
		rival_.side = red;
		for (wizard * w : { &player_, static_cast<wizard *>(&rival_) }) {
			w->world = this;
			w->trig.body = w->blow.body = w;
		}
		rival_.mind.body = &rival_;
		sheet_ = sprites::sheet_of("Red");
		hand_[duel_bot::STAFF] = sprites::sheet_of("Heldstaff");
		hand_[duel_bot::FIREBALL] = sprites::sheet_of("Heldfire");
		started_ = false;
		openest_ = openest();
		spawn(player_);
		spawn(rival_);
		face_you();
	}

	void tick(uint32_t ms) {
		clock_ms_ += ms;
		said_ms_ = said_ms_ > ms ? said_ms_ - ms : 0;
		if (generation_ != walk::generation()) { // the player was put somewhere: the bodies go in anew
			generation_ = walk::generation();
			add_rival();
		}
		// You: where the engine walked you, and the keys.
		memcpy(player_.was, player_.pos, sizeof player_.pos);
		loop::player(player_.pos);
		player_.yaw8 = loop::aim().yaw8;
		player_.pitch8 = loop::aim().pitch8;
		if (loop::pressed() & (platform::act_item_next | platform::act_item_prev)) // two of them: either way is the other
			player_.pick(player_.held == duel_bot::STAFF ? duel_bot::FIREBALL : duel_bot::STAFF);
		player_.trigger_down = !loop::flying() && (loop::held() & platform::act_attack);
		touch_map([&](visitor(&at)[wizards]) { doors_.tick(static_cast<int32_t>(ms), at); });
		if (const int sound = doors_.heard(player_.pos))
			platform::play_voice(sound == 1 ? "door1" : "door2");
		if (clock_ms_ >= walls_ms && clock_ms_ - ms < walls_ms)
			for (int i = 0; i < brushes::now.count; i++) {
				const char * name = brushes::now.list[i].is->get("targetname");
				if (!strcmp(name, "redwall") || !strcmp(name, "bluewall"))
					brushes::show(brushes::now.list[i], false);
			}

		if (!rival_.dead) {
			rival_.mind.think(static_cast<int32_t>(ms));
			if (!player_.dead && (quiet_ms_ += ms) >= quiet_for) { // it can't find its way to you: it comes back facing you
				quiet_ms_ = 0;
				if (const int at = mark_facing(player_); at >= 0)
					stand(rival_, at);
			}
			walk_rival();
		}
		touch_map([&](visitor(&at)[wizards]) { goods_.tick(static_cast<int32_t>(ms), at); });
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			w.anim_ms += ms;
			w.trig.think(w.trigger_down, false, static_cast<int32_t>(ms));
			if (w.dead && (w.dead_ms += ms) >= respawn_ms)
				spawn(w);
		}
		for (ball & b : balls_) {
			memcpy(b.was, b.pos, sizeof b.was);
			b.age_ms += ms;
			if (b.flying)
				b.mind.think(static_cast<int32_t>(ms));
			else if (b.burst && b.age_ms >= burst_ms)
				b.burst = false;
		}
	}

	wizard & who(int i) { return i == you ? player_ : rival_; }
	const wizard & who(int i) const { return i == you ? player_ : rival_; }
	const ball * balls() const { return balls_; }
	const goods::all & on_map() const { return goods_; }
	const doors::all & doors() const { return doors_; }
	uint32_t clock() const { return clock_ms_; }

	// The world as wizard i's traces see it: with everyone but i.
	walk_player::player_world & seen_by(int i) { return i == you ? *walk::world() : rival_.body.world; }

	void cast(const wizard & w) {
		int32_t from[3], dir[3];
		w.eye(from);
		w.look(dir);
		from[1] -= 8 * unit; // Combat.get_spawn_pos
		for (int i = 0; i < 3; i++)
			from[i] += space::mul(48 * unit, dir[i]);
		if (w.id == bot)
			quiet_ms_ = 0;
		ball & b = shots::free_of(balls_);
		b.world = this;
		b.owner = w.id;
		b.mind.body = &b;
		memcpy(b.pos, from, sizeof from);
		memcpy(b.was, from, sizeof from);
		for (int i = 0; i < 3; i++)
			b.vel[i] = along(dir[i], wizard::ball_brain::SPEED);
	}

	// Whether nothing of the map is between a blast at at and w's middle (Combat.los_blocked).
	bool open(const int32_t at[3], const wizard & w) { return mover::clear_line(*walk::world(), at, w.pos); }

	void push(wizard & w, const int32_t vel[3]) {
		if (w.id == you && !loop::flying())
			walk::push(vel);
		else if (w.id == bot)
			for (int i = 0; i < 3; i++)
				rival_.body.mover.velocity[i] += pmove::F::from_raw(vel[i]);
	}

	void hurt(wizard & w, int32_t damage, wizard & by) {
		if (w.dead || (by.side == w.side && &by != &w))
			return;
		quiet_ms_ = 0;
		w.health -= damage;
		if (w.health > 0)
			return;
		w.health = 0;
		w.dead = true;
		w.dead_ms = 0;
		w.trig.clear();
		w.trigger_down = false;
		w.show(anims::die);
		if (&by != &w)
			by.kills++;
		said_ms_ = respawn_ms;
		if (w.id == you)
			loop::hold_still(true);
		else
			mover::park(rival_.body);
	}

	// The frame's sprites (app::sprites): the bot, then the fireballs, then your hand.
	int visible(const int32_t eye[3], int32_t a, sprites::item * out) const {
		// The pickups the map has only a model for: a light where each is and a glow round it, in the colour of the
		// team it is for.
		int n = 0;
		for (int i = 0; i < goods_.count(); i++) {
			const goods::pickup & p = goods_.at(i);
			if (!p.there() || p.brush)
				continue;
			int32_t at[3];
			p.middle(at);
			const uint16_t colour = p.mind.team_no == blue ? 0x32BF : p.mind.team_no == red ? 0xF9A6 : 0x3E79;
			out[n++] = sprites::spot_item(at, metre * 2 / 5, colour, true, 130);
			out[n++] = sprites::spot_item(at, metre / 8, p.mind.team_no == blue ? 0xBE1F : p.mind.team_no == red ? 0xFDF7 : 0xCFFF);
		}
		sprites::draw_list<wizards> list(eye);
		if (sheet_ >= 0) {
			int32_t feet[3];
			space::between(rival_.was, rival_.pos, a, feet);
			feet[1] -= mover::body_feet;
			list.add(sheet_, sprites::column_of(sheet_, rival_.anim, rival_.anim_ms, rival_.anim >= anims::staff), rival_.yaw8 >> 8, feet);
		}
		n += list.onto(out + n);
		for (const ball & b : balls_) {
			int32_t at[3];
			if (b.flying) { // animglow01's light, and the trail behind it
				space::between(b.was, b.pos, a, at);
				for (int k = 2; k > 0; k--) {
					const int32_t behind[3] = { at[0] - b.vel[0] / 40 * k, at[1] - b.vel[1] / 40 * k, at[2] - b.vel[2] / 40 * k };
					if (b.age_ms >= 50)
						out[n++] = sprites::spot_item(behind, metre / 4, 0xFB00, true, 200 - 70 * k);
				}
				out[n++] = sprites::spot_item(at, metre * 2 / 5, 0xFC80, true);
				out[n++] = sprites::spot_item(at, metre / 6, 0xFFF4);
			} else if (b.burst) { // zerogxplode's: it opens, then fades
				const int32_t grown = static_cast<int32_t>(b.age_ms * 256 / burst_ms);
				out[n++] = sprites::spot_item(b.pos, metre * 4 / 5 + metre * 6 / 5 / 256 * grown, 0xFC00, true, 256 - grown);
				if (grown < 128)
					out[n++] = sprites::spot_item(b.pos, metre * 3 / 5, 0xFF2C, true, 256 - 2 * grown);
			}
		}
		const int hand = hand_[player_.held];
		if (hand >= 0 && !player_.dead) {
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
		if (said_ms_ && rows_max > 1) {
			char * p = hud::cat(out[n++], player_.dead ? "YOU DIED  " : "THE BOT DIED  ");
			p = hud::cat(p, hud::utoa(static_cast<uint32_t>(player_.kills), num));
			hud::cat(hud::cat(p, " - "), hud::utoa(static_cast<uint32_t>(rival_.kills), num));
		}
		char * p = hud::cat(out[n++], "HP ");
		p = hud::cat(p, hud::utoa(static_cast<uint32_t>((player_.health + 999) / 1000), num));
		p = hud::cat(hud::cat(p, "  MANA "), hud::utoa(static_cast<uint32_t>(player_.mana / 1000), num));
		hud::cat(p, player_.held == duel_bot::STAFF ? "  STAFF" : "  FIREBALL");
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
		}
		for (int i = 0; i < goods_.count(); i++)
			if (!goods_.at(i).there())
				mix(i), mix(goods_.at(i).mind.reset_left);
		for (int i = 0; i < doors_.count(); i++)
			if (doors_.opened(i))
				mix(i), mix(doors_.opened(i));
		for (const ball & b : balls_)
			if (b.flying || b.burst)
				mix(b.pos[0]), mix(b.pos[1]), mix(b.pos[2]), mix(b.age_ms);
		return h;
	}

private:
	uint32_t clock_ms_ = 0, said_ms_ = 0, quiet_ms_ = 0, generation_ = 0;
	int sheet_ = -1, hand_[2] = { -1, -1 };
	wizard player_;
	rival rival_;
	ball balls_[max_balls];
	goods::all goods_;
	doors::all doors_;

	// What the map does to the wizards where they stand: tick(visitors) is its things' tick.
	template <class Tick> void touch_map(Tick tick) {
		visitor at[wizards];
		for (int i = 0; i < wizards; i++) {
			const wizard & w = who(i);
			at[i] = { w.pos, static_cast<uint8_t>(w.dead || (i == you && loop::flying()) ? none : w.side) };
		}
		tick(at);
		for (int i = 0; i < wizards; i++) {
			wizard & w = who(i);
			w.health = w.health + at[i].heal > full ? full : w.health + at[i].heal;
			w.mana = w.mana + at[i].mana > full ? full : w.mana + at[i].mana;
			if (at[i].took)
				platform::play_voice("pickup");
			if (at[i].hurt)
				hurt(w, at[i].hurt, w);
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

	// You, on the mark you are on, toward the bot.
	void face_you() {
		int32_t eye[3];
		player_.yaw8 = yaw_of(int64_t(rival_.pos[0]) - player_.pos[0], int64_t(rival_.pos[2]) - player_.pos[2]) << 8;
		player_.eye(eye);
		loop::place(eye, player_.yaw8 >> 8);
	}

	void walk_rival() {
		memcpy(rival_.was, rival_.pos, sizeof rival_.pos);
		pmove::player & p = rival_.body.mover;
		walk_player::tick(p, rival_.step, rival_.body.world);
		for (int i = 0; i < 3; i++)
			rival_.pos[i] = p.origin[i].raw;
		if (rival_.acting())
			return;
		const bool moving = space::length(p.velocity[0].raw, p.velocity[2].raw) > metre;
		if (rival_.anim != (moving ? anims::run : anims::idle))
			rival_.show(moving ? anims::run : anims::idle);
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

	// On a mark facing the other wizard, any of those that do, alive and whole. The game starts each
	// team in its own base, but the bot has no way across a map yet (the game's bots have waypoints),
	// and on ww_wstland4 the bases are a hundred metres apart.
	void spawn(wizard & w) {
		int at = started_ ? mark_facing(who(1 - w.id)) : -1;
		if (at < 0)
			at = openest_;
		started_ = true;
		w.dead = false;
		w.dead_ms = 0;
		w.health = w.mana = full;
		w.held = duel_bot::STAFF;
		w.trig.clear();
		w.show(anims::idle);
		stand(w, at);
	}
	// A mark facing other, any of them; -1 if none does.
	int mark_facing(const wizard & other) {
		int at = -1, faces = 0;
		for (int i = 1; i < marks(); i++) {
			int32_t p[3];
			mark(i, p);
			if (facing(p, other.pos) && luck_.roll(0, faces++) == 0)
				at = i;
		}
		return at;
	}
	// w put on mark at, toward the other wizard.
	void stand(wizard & w, int at) {
		const wizard & other = who(1 - w.id);
		mark(at, w.pos);
		w.pitch8 = 0;
		w.yaw8 = yaw_of(int64_t(other.pos[0]) - w.pos[0], int64_t(other.pos[2]) - w.pos[2]) << 8;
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
	int openest_ = 1;
	space::dice luck_;
	uint32_t in_ = 0; // the generation of the simulator the bot's body is in
};

// --- What the brains ask ---

inline int32_t wizard::pull(bool secondary, real) {
	if (secondary)
		return trigger::REFUSED;
	if (held == duel_bot::STAFF) {
		platform::play_voice(blow.swing(staff_brain::REACH, staff_brain::DAMAGE) ? "staff_hit" : "staff_miss");
		show(anims::staff);
		return trigger::FIRED;
	}
	if (mana < ball_brain::MANA_COST)
		return trigger::DENIED;
	mana -= ball_brain::MANA_COST;
	world->cast(*this);
	platform::play_voice("fireball_cast");
	show(anims::cast);
	return trigger::FIRED;
}

inline bool wizard::meets(real reach) {
	int32_t from[3], dir[3], to[3];
	eye(from);
	look(dir);
	for (int i = 0; i < 3; i++)
		to[i] = from[i] + along(dir[i], reach);
	int32_t map_at[3] = { to[0], to[1], to[2] };
	const bool wall = mover::probe_level(world->seen_by(id), from, map_at);
	const bool any = mover::probe(world->seen_by(id), from, to);
	// The first thing met, nearer than the map: the other wizard, the only other body there is.
	struck = any && (!wall || space::distance(from, to, false) + unit / 4 < space::distance(from, map_at, false)) ? 1 - id : -1;
	return any;
}

inline void wizard::strike(real damage) {
	if (struck >= 0)
		world->hurt(world->who(struck), damage, *this);
}

inline bool ball::fly(real dt) {
	int32_t to[3];
	for (int i = 0; i < 3; i++)
		to[i] = pos[i] + static_cast<int32_t>(int64_t(vel[i]) * dt / 1000);
	if (mover::probe_level(*walk::world(), pos, to)) {
		memcpy(pos, to, sizeof to);
		return true;
	}
	// Projectile._player_contact: the first of the others whose middle its path passes close by.
	for (int i = 0; i < wizards; i++) {
		const wizard & w = world->who(i);
		if (i == owner || w.dead)
			continue;
		int64_t dot = 0, len2 = 0; // in 16ths of a unit
		for (int k = 0; k < 3; k++) {
			const int64_t d = (int64_t(to[k]) - pos[k]) >> 12;
			dot += d * ((int64_t(w.pos[k]) - pos[k]) >> 12);
			len2 += d * d;
		}
		const int32_t t = dot <= 0 || !len2 ? 0 : dot >= len2 ? 1 << 16 : static_cast<int32_t>((dot << 16) / len2);
		int32_t near[3];
		for (int k = 0; k < 3; k++)
			near[k] = pos[k] + static_cast<int32_t>((int64_t(to[k]) - pos[k]) * t >> 16);
		if (space::distance(near, w.pos, false) <= contact_radius) {
			memcpy(pos, w.pos, sizeof pos);
			return true;
		}
	}
	memcpy(pos, to, sizeof to);
	return false;
}

inline void ball::show_burst() {
	burst = true;
	age_ms = 0;
	platform::play_voice("explode");
}

// Combat.apply_aoe_knockback.
inline void ball::push_out(real speed, real radius) {
	const int64_t r = int64_t(radius) * metre / 1000;
	for (int i = 0; i < wizards; i++) {
		wizard & w = world->who(i);
		if (w.dead || (i != owner && w.side == world->who(owner).side))
			continue;
		const int64_t d = space::distance(pos, w.pos, false);
		if (d > r || !world->open(pos, w))
			continue;
		const int32_t give = static_cast<int32_t>(speed * (r - d) / r); // thousandths of a metre a second
		int32_t vel_out[3];
		for (int k = 0; k < 3; k++) // from right in the middle there is no way out but up
			vel_out[k] = d > metre / 100 ? along(static_cast<int32_t>(((int64_t(w.pos[k]) - pos[k]) << 14) / d), give)
			                             : along(k == 1 ? 1 << 14 : 0, give);
		world->push(w, vel_out);
	}
}

// Combat.apply_aoe_damage: the same for all it reaches.
inline void ball::hurt_near(real damage, real radius) {
	const int64_t r = int64_t(radius) * metre / 1000;
	for (int i = 0; i < wizards; i++) {
		wizard & w = world->who(i);
		if (!w.dead && space::distance(pos, w.pos, false) <= r && world->open(pos, w))
			world->hurt(w, damage, world->who(owner));
	}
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
