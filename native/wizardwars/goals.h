// The map's goals (info_tfgoal and i_t_g: pickups, ww_chasm's crystals, a flag's capture zone) and what it has
// to be carried (item_tfgoal: the flags), in Team Fortress's rules, which its maps are written in. The rules are the game's own GDScript,
// as the C++ lite-godot's gdsub.py makes of it: when a goal can be set off and is back (goal.gd), how a
// flag is taken, dropped and goes home (item.gd), and what each asks for and does (goal_rules.gd).
// These are their bodies, as info_tfgoal.gd, item_tfgoal.gd and tf_goal_base.gd are in Godot.
//
// Left out: timers (info_tfgoal_timer), grenades, invulnerability, what the announcer says, and whom a goal touches by being under water with them.
#pragma once
#include <stdint.h>
#include <string.h>

#include "goal_gen.h"
#include "goal_rules_gen.h"
#include "item_gen.h"
#include "map.h"
#include "mover.h"
#include "space.h"
#include "spawns.h"
#include "visitor.h"
#include "walk.h"

namespace goals {

using space::metre;

class all;

// A goal or a flag, as the others know it.
struct thing {
	all * world;
	const map::entity * is;
	touch_box in;
	int16_t no, group; // the map's numbers for it, 0 for none
	int8_t by; // the visitor who set it off, or nobody
	int8_t team_no; // whom it is for, 0 anyone
	uint8_t was_in; // the visitors in it, a bit each
	bool open : 1, shown : 1; // a bit each: there are forty-eight goals

	visitor * who() const; // by, or null
	bool allowed(); // its rules', of who
	void give();
	void set_open(bool on) {
		open = on;
		if (on)
			was_in = 0; // whoever is there comes into it anew, as Area3D has it
	}
	void set_shown(bool on) { shown = on; }
};

struct goal : thing {
	bool brush; // where the map has something to see (ww_chasm's crystals), if anything, else a model (ww_wstland4's backpacks)
	::goal::rules<goal> mind;
};

struct item : thing {
	int32_t home[3], pos[3], was[3]; // its origin, by its foot
	int32_t way[2]; // from whoever has it to it, Q14
	int32_t their_was[3];
	int8_t carrier; // the visitor who has it, or nobody
	int8_t sent_by; // home, by what they did, or nobody
	uint8_t owned_by; // the team whose it is, 0 none
	bool flag_model; // it looks like a flag, a grail in this game
	::item::rules<item> mind;

	void put(const int32_t at[3]) {
		memcpy(pos, at, sizeof pos);
		in.round(pos, metre); // item_tfgoal.gd's TOUCH_RADIUS
	}
	void follow(const visitor & v, int32_t ms);
	// What item.gd asks for.
	bool there() { return who() && who()->team; }
	void attach();
	void detach() { carrier = nobody; }
	void lay();
	void gone() {}
	void place_home() {
		carrier = nobody;
		put(home);
		memcpy(was, pos, sizeof was);
	}
	void came_home(bool quiet);
};

class all {
public:
	static constexpr int max_goals = 48;
	static constexpr int max_items = 4;
	int32_t score[5] {}; // the teams', by number

	spawns::all * spawns = nullptr; // which goals can change

	void find(const uint8_t * map) {
		goals_ = items_ = left_out_ = 0;
		memset(score, 0, sizeof score);
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++) {
			if (e[i].is("i_t_g") || e[i].is("info_tfgoal"))
				add_goal(e[i]);
			else if (e[i].is("item_tfgoal"))
				add_item(e[i]);
		}
	}

	// The wizards what is set off from here on is done to.
	template <int N> void meet(visitor (&visitors)[N]) {
		visitors_ = visitors;
		num_visitors_ = N;
	}
	// ms on, and what that does to the wizards.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		meet(visitors);
		for (int i = 0; i < goals_; i++) {
			goal & g = goal_[i];
			touch(g);
			g.mind.think(ms);
		}
		for (int i = 0; i < items_; i++) {
			item & t = item_[i];
			memcpy(t.was, t.pos, sizeof t.was);
			if (t.mind.held) {
				if (visitors[t.carrier].team)
					t.follow(visitors[t.carrier], ms);
				else
					t.mind.drop();
			}
			touch(t);
			t.mind.think(ms);
		}
	}

	int count() const { return goals_; }
	const goal & at(int i) const { return goal_[i]; }
	int num_items() const { return items_; }
	const item & item_at(int i) const { return item_[i]; }
	// Set off, or told what a goal tells another, from outside: a chain's, a script's.
	int index_of(const map::entity * e) const { // a goal, or after them a flag
		for (int i = 0; i < goals_ + items_; i++)
			if ((i < goals_ ? goal_[i].is : item_[i - goals_].is) == e)
				return i;
		return -1;
	}
	void trigger(int i, int by) {
		if (i < goals_)
			set_off(goal_[i], by);
		else if (item & t = item_[i - goals_]; state_of(t) != goal_rules::REMOVED)
			set_off(t, by);
	}
	void tell(int32_t no, int32_t op, int by) {
		if (thing * t = numbered(no))
			act(*t, op, by);
	}
	int state_of(int32_t no) { // -1: there is none
		const thing * t = numbered(no);
		return t ? state_of(*t) : -1;
	}
	int left_out() const { return left_out_; } // there was no room for
	// Whether there is one that is carried off: the wizards start in their bases then.
	bool flags() const {
		for (int i = 0; i < items_; i++)
			if (item_[i].mind.by_touch)
				return true;
		return false;
	}
	// The flag visitor i has, or null.
	const item * carried_by(int i) const {
		for (int k = 0; k < items_; k++)
			if (item_[k].mind.held && item_[k].carrier == i)
				return &item_[k];
		return nullptr;
	}

private:
	friend struct thing;
	friend struct item;
	friend struct deed;

	goal goal_[max_goals] {};
	item item_[max_items] {};
	int goals_ = 0, items_ = 0, left_out_ = 0;
	visitor * visitors_ = nullptr; // this tick's
	int num_visitors_ = 0;
	int deep_ = 0; // deeds that led to one another

	template <class T> static bool set_off(T & t, int by) {
		const int8_t before = t.by;
		t.by = static_cast<int8_t>(by);
		if (t.mind.activate())
			return true;
		t.by = before; // one it is waiting for, say
		return false;
	}
	// Set off by whoever comes into it.
	template <class T> void touch(T & t) {
		uint8_t now_in = 0;
		for (int c = 0; c < num_visitors_; c++) {
			if (!t.open || !visitors_[c].team || !t.in.touches(visitors_[c].pos))
				continue;
			now_in |= static_cast<uint8_t>(1 << c);
			if (!(t.was_in >> c & 1) && t.mind.touchable())
				set_off(t, c);
		}
		t.was_in = t.open ? now_in : 0;
	}

	bool is_goal(const thing & t) const { return &t >= static_cast<const thing *>(goal_) && &t < static_cast<const thing *>(goal_ + max_goals); }
	item * item_of(thing * t) { return t && !is_goal(*t) ? static_cast<item *>(t) : nullptr; }
	item * numbered_item(int32_t no) { return item_of(numbered(no)); }
	int state_of(const thing & t) const {
		return is_goal(t) ? static_cast<int>(static_cast<const goal &>(t).mind.goal_state) : static_cast<int>(static_cast<const item &>(t).mind.goal_state);
	}
	template <class Each> void every(Each each) {
		for (int i = 0; i < goals_; i++)
			each(goal_[i]);
		for (int i = 0; i < items_; i++)
			each(item_[i]);
	}
	// The map's goal of that number: the first, as Team Fortress finds it.
	thing * numbered(int32_t no) {
		thing * found = nullptr;
		every([&](thing & t) {
			if (t.no == no && (!found || t.is < found->is))
				found = &t;
		});
		return found;
	}
	void act(thing & t, int32_t op, int by) {
		if (item * i = item_of(&t)) {
			if (op == goal_rules::ACTIVATE)
				set_off(*i, by);
			else if (op == goal_rules::INACTIVATE)
				i->mind.put_back();
			else if (op == goal_rules::REMOVE)
				i->mind.remove(by != nobody);
			else
				i->mind.restore();
			return;
		}
		goal & g = static_cast<goal &>(t);
		if (op == goal_rules::ACTIVATE)
			set_off(g, by);
		else if (op == goal_rules::REMOVE)
			g.mind.remove();
		else
			g.mind.put_back();
	}
	template <class T> void begin(T & t, const map::entity & e) {
		t = T {};
		t.world = this;
		t.is = &e;
		t.no = static_cast<int16_t>(e.number("goal_no"));
		t.group = static_cast<int16_t>(e.number("group_no"));
		t.by = nobody;
		t.mind.body = &t;
		t.team_no = static_cast<int8_t>(e.number("team_no"));
		t.mind.delay = e.thousandths("delay_time");
		t.mind.wait = e.thousandths("wait");
		t.mind.rest = e.thousandths("active_time");
		const int32_t state = e.number("goal_state");
		using of = decltype(t.mind.goal_state);
		t.mind.goal_state = static_cast<of>(state == 1 ? goal_rules::ACTIVE : state == 3 ? goal_rules::REMOVED : goal_rules::INACTIVE);
		t.open = t.shown = state != 3;
	}
	void add_goal(const map::entity & e);
	void add_item(const map::entity & e);
};

// What setting a goal off asks for and does: its rules, read from the map for as long as that takes. A goal has seventy
// keys and more, so only those that are wanted: what it asks for, what it does, or what a flag's coming home does.
struct deed {
	all & world;
	thing & from;
	const map::entity & is;
	int by; // the visitor who is setting it off, or nobody
	int32_t effects;
	goal_rules::rules<deed> mind;

	deed(thing & t, int who) : world(*t.world), from(t), is(*t.is), by(who), effects(0) { mind.body = this; }
	void read_asks() {
		goal_rules::rules<deed> & r = mind;
		r.team_no = from.team_no;
		r.reversed = activation_of(is) & goal_rules::GA_IF_AP_FAILS_CRITERIA;
		r.item_is_needed = is.number("items_allowed");
		r.item_from_group = either("has_item_from_group", "h_i_g");
		r.item_from_not_group = either("hasnt_item_from_group", "n_i_g");
		r.item_has_moved = is.number("if_item_has_moved");
		r.item_not_has_moved = is.number("if_item_hasnt_moved");
		r.goal_is_active = is.number("if_goal_is_active");
		r.goal_is_inactive = is.number("if_goal_is_inactive");
		r.goal_is_removed = is.number("if_goal_is_removed");
		r.group_is_active = is.number("if_group_is_active");
		r.group_is_inactive = is.number("if_group_is_inactive");
		r.group_is_removed = is.number("if_group_is_removed");
		r.else_goal = is.number("else_goal");
		r.item_to_give = is.number("items");
	}
	void read_return() {
		mind.goal_on_return = is.number("impulse");
		mind.owned_by = is.number("owned_by");
	}
	void read_work() {
		goal_rules::rules<deed> & r = mind;
		effects = effects_of(is);
		r.item_to_give = is.number("items");
		r.owned_by = is.number("owned_by");
		r.goal_to_activate = is.number("activate_goal_no");
		r.goal_to_inactivate = is.number("inactivate_goal_no");
		r.goal_to_remove = either("remove_goal_no", "rv_g");
		r.goal_to_restore = either("restore_goal_no", "rs_g");
		r.group_to_activate = is.number("activate_group_no");
		r.group_to_inactivate = is.number("inactivate_group_no");
		r.group_to_remove = either("remove_group_no", "rv_gr");
		r.group_to_restore = either("restore_group_no", "rs_gr");
		r.item_to_remove = is.number("axhitme");
		r.item_to_return = is.number("return_item_no");
		r.item_group_to_remove = either("remove_item_group", "r_i_g");
		r.spawn_to_remove = either("remove_spawnpoint", "rv_s");
		r.spawn_to_restore = either("restore_spawnpoint", "rs_s");
		r.spawn_group_to_remove = either("remove_spawngroup", "rv_s_h");
		r.spawn_group_to_restore = either("restore_spawngroup", "rs_s_h");
		r.all_active = is.number("all_active");
		r.all_active_goal = is.number("last_impulse");
		r.all_carried = is.number("distance");
		r.all_carried_goal = is.number("pain_finished");
		r.single = results() & goal_rules::GR_REMOVE_IMMEDIATELY;
		r.points_own = is.number("increase_team") + is.number("count");
		r.points_1 = is.number("increase_team1");
		r.points_2 = is.number("increase_team2");
		r.points_3 = is.number("increase_team3");
		r.points_4 = is.number("increase_team4");
		r.to_team = effects & goal_rules::GE_AP_TEAM;
		r.to_others = effects & goal_rules::GE_AP_NONTEAM;
		r.to_rest = effects & goal_rules::GE_NONAP;
		r.to_everyone = effects & goal_rules::GE_EVERYONE;
	}
	int32_t either(const char * key, const char * brief) const { return is.number(key, is.number(brief)); }

	// The same, for those whose 0 is as good as none.
	static int32_t nonzero(const map::entity & e, const char * key, const char * brief) {
		const int32_t whole = e.number(key);
		return whole ? whole : e.number(brief);
	}

	int32_t results() const { return nonzero(is, "goal_result", "g_r"); }
	static int32_t health_of(const map::entity & e) { return e.number("health") + e.number("ammo_medikit"); }
	static int32_t mana_of(const map::entity & e) {
		return e.number("ammo_shells") + e.number("ammo_nails") + e.number("ammo_cells") + e.number("ammo_rockets", e.number("a_r"));
	}
	static bool grenades(const map::entity & e) { return e.number("no_grenades_1") || e.number("no_grenades_2"); }
	static bool pickup(const map::entity & e) { return health_of(e) || mana_of(e) || grenades(e); }
	// goal_activation, or as a pickup that doesn't say has it: by touch.
	static int32_t activation_of(const map::entity & e) {
		const int32_t how = nonzero(e, "goal_activation", "g_a");
		return how || !pickup(e) ? how : goal_rules::GA_PLAYER_TOUCH;
	}
	static int32_t effects_of(const map::entity & e) { // for whoever sets it off, the same
		const int32_t whom = nonzero(e, "goal_effects", "g_e");
		return whom || !pickup(e) ? whom : goal_rules::GE_AP;
	}

	visitor * at(int i) const { return i == nobody ? nullptr : &world.visitors_[i]; }
	bool carries_it(const item * i) const { return i && (i->mind.held ? i->carrier == by : by == nobody); }

	// What goal_rules.gd asks for.
	bool anyone() { return by != nobody; }
	int32_t by_side() { return by == nobody ? 0 : at(by)->side; }
	int32_t state_of(int32_t goal) { return world.state_of(goal); }
	bool all_are(int32_t group, int32_t state) {
		bool so = true;
		world.every([&](thing & t) { so &= t.group != group || world.state_of(t) == state; });
		return so;
	}
	bool all_are_carried(int32_t group) {
		bool so = true;
		world.every([&](thing & t) {
			const item * i = world.item_of(&t);
			so &= t.group != group || (i && i->mind.held);
		});
		return so;
	}
	bool carries(int32_t no) { return carries_it(world.numbered_item(no)); }
	bool carries_any(int32_t group) {
		bool so = false;
		world.every([&](thing & t) { so |= t.group == group && carries_it(world.item_of(&t)); });
		return so;
	}
	bool in_group(int32_t goal, int32_t group) {
		const thing * t = world.numbered(goal);
		return t && t->group == group;
	}
	bool is_away(int32_t no) {
		const item * i = world.numbered_item(no);
		return i && i->mind.moved;
	}
	bool is_home(int32_t no) {
		const item * i = world.numbered_item(no);
		return i && !i->mind.moved;
	}
	void do_goal(int32_t goal, int32_t op) {
		if (thing * t = world.numbered(goal))
			world.act(*t, op, by);
	}
	void do_group(int32_t group, int32_t op) {
		world.every([&](thing & t) {
			if (t.group == group)
				world.act(t, op, by);
		});
	}
	void do_item(int32_t no, int32_t op) {
		if (item * i = world.numbered_item(no))
			world.act(*i, op, by);
	}
	void send_home(int32_t no) {
		if (item * i = world.numbered_item(no)) {
			i->sent_by = static_cast<int8_t>(by);
			i->mind.go_home(by != nobody);
			i->sent_by = nobody;
		}
	}
	void remove_items(int32_t group) {
		world.every([&](thing & t) {
			if (t.group == group && world.item_of(&t))
				world.act(t, goal_rules::REMOVE, by);
		});
	}
	void set_spawn(int32_t spawn, bool on) { world.spawns->set(spawn, on); }
	void set_spawn_group(int32_t group, bool on) { world.spawns->set_group(group, on); }
	void add_score(int32_t team, int32_t points) { world.score[team] += points; }
	void affect() {
		const int32_t health = health_of(is) * 1000, mana = mana_of(is) * 1000, points = is.number("frags");
		const bool back = results() & goal_rules::GR_FORCE_RESPAWN_NO_DIE;
		auto touch = [&](visitor & v) {
			(health < 0 ? v.hurt : v.heal) += health < 0 ? -health : health;
			v.points += points;
			v.sent_back |= back;
		};
		if (by != nobody && effects & goal_rules::GE_AP) {
			touch(*at(by));
			at(by)->mana += mana;
			at(by)->took |= health > 0 || mana > 0;
		}
		if (!(effects & goal_rules::GE_SAME_ENVIRONMENT)) // who is in the water, or out of it, with the goal
			for (int i = 0; i < world.num_visitors_; i++)
				if (at(i)->team && mind.touches(i == by, at(i)->side, by_side()))
					touch(*at(i));
		const char * said[5] = { is.get("message"),
			                     first({ "team_broadcast", "b_t", "netname_team_broadcast", "n_t" }),
			                     first({ "owners_team_broadcast", "b_o", "netname_owners_team_broadcast", "n_o" }),
			                     first({ "non_team_broadcast", "b_n", "netname_non_team_broadcast", "n_n" }),
			                     first({ "broadcast", "b_b", "netname_broadcast", "n_b" }) };
		for (int i = 0; i < world.num_visitors_; i++) {
			const int32_t which = mind.words_for(i == by, at(i)->side, by_side(), *said[0], *said[1], *said[2], *said[3], *said[4]);
			if (which != goal_rules::NOTHING) {
				at(i)->told = said[which];
				at(i)->told_of = by;
			}
		}
	}
	void fire_target() { chains::fire(is.get("target"), by); }
	void remove_self() { world.act(from, goal_rules::REMOVE, nobody); }

private:
	template <int N> const char * first(const char * const (&keys)[N]) const {
		for (const char * key : keys)
			if (const char * value = is.get(key); *value)
				return value;
		return "";
	}
};

// The map's goals can set one another off in a ring; it goes no deeper than this.
constexpr int deepest = 8;

inline visitor * thing::who() const { return by == nobody ? nullptr : &world->visitors_[by]; }
inline bool thing::allowed() {
	if (world->deep_ == deepest)
		return false;
	world->deep_++;
	deed d(*this, by);
	d.read_asks();
	const bool met = d.mind.met();
	world->deep_--;
	return met;
}
inline void thing::give() {
	if (world->deep_ == deepest)
		return;
	world->deep_++;
	deed d(*this, by);
	d.read_work();
	d.mind.work();
	world->deep_--;
}

inline void item::attach() {
	carrier = by;
	visitor & v = *who();
	v.took = true;
	memcpy(their_was, v.pos, sizeof their_was);
	way[0] = -space::way_x(v.yaw);
	way[1] = -space::way_z(v.yaw);
}

// It trails behind whoever has it, the way they came, as item_tfgoal.gd's _update_trail has it.
inline void item::follow(const visitor & v, int32_t ms) {
	const int32_t dx = v.pos[0] - their_was[0], dz = v.pos[2] - their_was[2];
	memcpy(their_was, v.pos, sizeof their_was);
	if (const int64_t far = space::length(dx, dz); far > metre / 100) {
		const int32_t turn = 8 * ms < 1000 ? 8 * ms : 1000;
		way[0] += static_cast<int32_t>((-(int64_t(dx) << 14) / far - way[0]) * turn / 1000);
		way[1] += static_cast<int32_t>((-(int64_t(dz) << 14) / far - way[1]) * turn / 1000);
	}
	int64_t l = space::length(way[0], way[1]);
	if (l < (1 << 14) / 10) { // they turned right round
		way[0] = -space::way_x(v.yaw);
		way[1] = -space::way_z(v.yaw);
		l = 1 << 14;
	}
	const int32_t to[3] = { v.pos[0] + static_cast<int32_t>(int64_t(way[0]) * (metre * 3 / 2) / l), v.pos[1] - mover::body_feet + metre / 10,
		                    v.pos[2] + static_cast<int32_t>(int64_t(way[1]) * (metre * 3 / 2) / l) };
	const int32_t near = 15 * ms < 1000 ? 15 * ms : 1000;
	int32_t next[3];
	for (int i = 0; i < 3; i++)
		next[i] = pos[i] + static_cast<int32_t>((int64_t(to[i]) - pos[i]) * near / 1000);
	put(next);
}

// Down to what is under it; under whoever had it, if it trails on the far side of a wall from them.
inline void item::lay() {
	const int32_t * theirs = world->visitors_[carrier].pos;
	int32_t from[3] = { pos[0], theirs[1], pos[2] };
	if (!mover::clear_line(*walk::world(), theirs, from))
		memcpy(from, theirs, sizeof from);
	int32_t down[3] = { from[0], from[1] - 100 * metre, from[2] };
	if (!mover::probe_level(*walk::world(), from, down)) {
		memcpy(down, from, sizeof down);
		down[1] -= mover::body_feet;
	}
	carrier = nobody;
	put(down);
}

inline void item::came_home(bool quiet) {
	deed d(*this, sent_by);
	d.read_return();
	if (!quiet) {
		const char * const theirs = is->get("noise3"), * const others = is->get("noise4");
		const int32_t team = d.mind.owned_by > 0 ? d.mind.owned_by : team_no;
		for (int i = 0; i < world->num_visitors_; i++) {
			visitor & v = world->visitors_[i];
			if (const char * said = v.side == team ? theirs : others; *said)
				v.told = said, v.told_of = nobody;
		}
	}
	d.mind.home_again();
}

inline void all::add_goal(const map::entity & e) {
	const bool model = *e.get("mdl");
	// One that gives grenades alone has nothing to give here.
	if (deed::grenades(e) && !deed::health_of(e) && !deed::mana_of(e) && !e.number("goal_no") && !e.number("group_no"))
		return;
	if (goals_ == max_goals) {
		left_out_++;
		return;
	}
	goal & g = goal_[goals_++];
	begin(g, e);
	g.brush = e.shape();
	if (g.brush)
		g.in.of(*e.shape());
	else
		g.in.round(e.pos, metre); // info_tfgoal.gd's
	g.mind.by_touch = (g.brush || model) && deed::activation_of(e) & goal_rules::GA_PLAYER_TOUCH;
}

inline void all::add_item(const map::entity & e) {
	if (items_ == max_items) {
		left_out_++;
		return;
	}
	item & t = item_[items_++];
	begin(t, e);
	t.carrier = t.sent_by = nobody;
	t.owned_by = static_cast<uint8_t>(e.number("owned_by"));
	t.flag_model = strstr(e.get("mdl"), "flag.mdl");
	const int32_t how = deed::activation_of(e);
	t.mind.fixed = e.shape();
	t.mind.by_touch = t.mind.fixed ? how & goal_rules::GA_PLAYER_TOUCH : e.number("items") || !e.number("owned_by");
	t.mind.pause = e.thousandths("pausetime");
	t.mind.home_when_dropped = how & goal_rules::GA_RETURN_ON_DEATH_DROP;
	t.mind.remove_after_pause = how & goal_rules::GA_REMOVE_AFTER_PAUSE;
	t.mind.home_after_pause = how & goal_rules::GA_RETURN_AFTER_PAUSE_REMOVE;
	t.mind.home_when_removed = how & goal_rules::GA_RETURN_IF_REMOVE_BY_GOAL;
	memcpy(t.home, e.pos, sizeof t.home);
	if (how & goal_rules::GA_DROP_MODEL_ON_SPAWN) { // put down where it starts
		int32_t down[3] = { t.home[0], t.home[1] - 100 * metre, t.home[2] };
		if (mover::probe_level(*walk::world(), t.home, down))
			t.home[1] = down[1];
	}
	t.place_home();
	if (t.mind.fixed)
		t.in.of(*e.shape());
}

} // namespace goals
