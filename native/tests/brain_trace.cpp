// Plays brain scenarios through the C++ that lite-godot's gdsub.py makes of the game's shared scripts
// (src/brains/*_brain.gd), on a body that answers what each scenario says it senses and writes down
// what the script has it do: the trace brain_trace.gd writes for the GDScript. ./run.sh compares them.
//
//   brain_trace out_dir scenario.scenario...
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "bear_gen.h"
#include "bolt_gen.h"
#include "burst_gen.h"
#include "charge_gen.h"
#include "clone_gen.h"
#include "comet_gen.h"
#include "door_gen.h"
#include "duel_bot_gen.h"
#include "fireball_gen.h"
#include "fissure_gen.h"
#include "goal_gen.h"
#include "goal_rules_gen.h"
#include "hold_gen.h"
#include "homing_gen.h"
#include "hurt_gen.h"
#include "item_gen.h"
#include "pellets_gen.h"
#include "planter_gen.h"
#include "potatoc_gen.h"
#include "ray_gen.h"
#include "relay_gen.h"
#include "rite_gen.h"
#include "seeker_gen.h"
#include "spawns_gen.h"
#include "staff_gen.h"
#include "status_gen.h"
#include "stone_gen.h"
#include "thornplant_gen.h"
#include "touch_gen.h"
#include "train_gen.h"
#include "trigger_gen.h"
#include "vitals_gen.h"

namespace {

int32_t thousandths(const std::string & s) { return static_cast<int32_t>(lround(atof(s.c_str()) * 1000.0)); }

template <typename... T> std::string text(const char * f, T... v) {
	char buf[200];
	snprintf(buf, sizeof buf, f, v...);
	return buf;
}

struct body {
	using real = int32_t;
	std::map<std::string, real> sense { { "armed", 1000 } };
	std::string did;
	void note(const std::string & what) { did += " " + what + ";"; }
	bool on(const char * k) { return sense[k] != 0; }
	int32_t whole(const char * k) { return sense[k] / 1000; }

	bool armed() { return on("armed"); }
	bool charges() { return on("charges"); }
	bool repeats() { return on("repeats"); }
	int32_t rest_ms() { return whole("rest_ms"); }
	int32_t pull(bool secondary, real charge) {
		note(text("pull %d %.3f", secondary, charge / 1000.0));
		return whole("shot");
	}
	bool charge_up() {
		note("charge_up");
		return on("can_charge");
	}
	real charge_down() {
		note("charge_down");
		return sense["charge"];
	}
	void hold_over() { note("hold_over"); }
	int32_t fly(real dt) { // a seeker's Met; for the others, whether it met something
		note(text("fly %.3f", dt / 1000.0));
		return whole("met");
	}
	void show_burst() { note("show_burst"); }
	void push_out(real speed, real radius) { note(text("push_out %.3f %.3f", speed / 1000.0, radius / 1000.0)); }
	void hurt_near(real damage, real radius) { note(text("hurt_near %.3f %.3f", damage / 1000.0, radius / 1000.0)); }
	void gone() { note("gone"); }
	void rock() { note("rock"); }
	void press() { note("press"); }
	void show_hit() { note("show_hit"); }
	real stray(real most) { return static_cast<real>(static_cast<int64_t>(most) * sense["stray"] / 1000); }
	bool pellet(real right, real up, real reach, real damage) {
		note(text("pellet %.3f %.3f %.3f %.3f", right / 1000.0, up / 1000.0, reach / 1000.0, damage / 1000.0));
		return on("met");
	}
	void splash(real radius, real damage) { note(text("splash %.3f %.3f", radius / 1000.0, damage / 1000.0)); }
	bool meets(real reach) {
		note(text("meets %.3f", reach / 1000.0));
		return on("met");
	}
	void strike(real damage) { note(text("strike %.3f", damage / 1000.0)); }
	bool foe_seen() { return on("seen"); }
	bool foe_hidden() { return on("hidden"); }
	real foe_distance() { return sense["distance"]; }
	bool can_cast() { return on("mana"); }
	bool bursts() { return on("bursts"); }
	real spell_range() { return sense["range"]; }
	void face(real dt) { note(text("face %.3f", dt / 1000.0)); }
	bool faced() { return on("faced"); }
	void go(int32_t ahead, int32_t side) { note(text("go %d %d", ahead, side)); }
	void hold(int32_t weapon, bool down) { note(text("hold %d %d", weapon, down)); }
	int32_t roll(int32_t n) { return whole("roll") % n; }
	void rise() { note("rise"); }
	void fall() { note("fall"); }
	void at_top() { note("at_top"); }
	void at_bottom() { note("at_bottom"); }
	// The train's: five corners in a ring, or none after the one it is at.
	int32_t after(int32_t c) { return on("more") ? (c + 1) % 5 : -1; }
	real speed_from(int32_t) { return sense["speed"]; }
	real wait_at(int32_t) { return sense["wait"]; }
	bool holds_at(int32_t) { return on("holds"); }
	bool teleports_to(int32_t c) { return on("teleports") && c != 0; }
	void put(int32_t c) { note(text("put %d", c)); }
	void slide_to(int32_t c, real speed) { note(text("slide_to %d %.3f", c, speed / 1000.0)); }
	void halt() { note("halt"); }
	void settle() { note("settle"); }
	void reached(int32_t c) { note(text("reached %d", c)); }
	void hurt_blocker(real damage) { note(text("hurt_blocker %.3f", damage / 1000.0)); }
	void reverse_gang() { note("reverse_gang"); }
	bool allowed() { return on("allowed"); }
	void give() {
		note("give");
		if (on("removes") && goal) // what it does takes it away itself
			goal->remove();
		else if (on("removes"))
			item->remove(true);
	}
	void set_open(bool on) { note(text("set_open %d", on)); }
	void set_shown(bool on) { note(text("set_shown %d", on)); }
	int32_t inside() { return whole("inside"); }
	bool alive(int32_t) { return on("alive"); }
	int32_t side(int32_t who) { return on("points") ? (who * 3 + whole("sides")) % 4 : whole("side") + who; }
	bool harm(int32_t who, bool entering) {
		note(text("harm %d %d", who, entering));
		return on("harmed");
	}
	void fire() { note("fire"); }
	// The relay's.
	relay::brain<body> * relay = nullptr;
	int32_t outputs() { return whole("outputs"); }
	real delay_of(int32_t) { return sense["delay"]; }
	void fire(int32_t output) {
		note(text("fire %d", output));
		if (on("again")) { // it leads back to the relay
			sense["again"] = 0;
			relay->set_off();
		}
	}
	void fire_later(int32_t output, real seconds) { note(text("fire_later %d %.3f", output, seconds / 1000.0)); }
	// The spawn points', turned about by what is sensed.
	int32_t count() { return whole("points"); }
	int32_t group(int32_t i) { return (i * 5 + whole("groups")) % 4; }
	bool active(int32_t i) { return (i * 7 + whole("used")) % 3 != 0; }
	void remove_group(int32_t of) { note(text("remove_group %d", of)); }
	// The comet's.
	bool hunted_dead() { return on("dead"); }
	real distance() { return sense["distance"]; }
	// The rays' and the bursts'.
	void mend(real health) { note(text("mend %.3f", health / 1000.0)); }
	void feed(real health) { note(text("feed %.3f", health / 1000.0)); }
	void land(real reach) { note(text("land %.3f", reach / 1000.0)); }
	void lift(real speed, real radius) { note(text("lift %.3f %.3f", speed / 1000.0, radius / 1000.0)); }
	void kick(real speed) { note(text("kick %.3f", speed / 1000.0)); }
	void blow(real speed, real radius, real damage) { note(text("blow %.3f %.3f %.3f", speed / 1000.0, radius / 1000.0, damage / 1000.0)); }
	// The comet's spell's: how each foe is, turned about by what is sensed.
	int32_t foes() { return whole("foes"); }
	real how_far() { return sense["distance"]; }
	real how_far(int32_t i) { return (i * 37 + whole("far")) % 120 * 1000; }
	real facing(int32_t i = 0) { return ((i * 29 + whole("faces")) % 200 - 100) * 10; }
	bool in_sight(int32_t i) { return (i * 5 + whole("hides")) % 3 != 0; }
	// What seeks.
	bool prey_lives() { return on("lives"); }
	bool find(real sees) {
		note(text("find %.3f", sees / 1000.0));
		return on("there");
	}
	void found() { note("found"); }
	void turn(real degrees, real dt = 0) { note(text("turn %.3f %.3f", degrees / 1000.0, dt / 1000.0)); }
	void steer(real dt) { note(text("steer %.3f", dt / 1000.0)); }
	void drop(bool struck) { note(text("drop %d", struck)); }
	void show_leaving(real seconds) { note(text("show_leaving %.3f", seconds / 1000.0)); }
	void climb(real degrees, real dt) { note(text("climb %.3f %.3f", degrees / 1000.0, dt / 1000.0)); }
	// The stone's.
	void show_bounce() { note("show_bounce"); }
	void smash(real whole, real impact, real full) { note(text("smash %.3f %.3f %.3f", whole / 1000.0, impact / 1000.0, full / 1000.0)); }
	void show_fading(real seconds) { note(text("show_fading %.3f", seconds / 1000.0)); }
	// A held spell's, and the bear's.
	real mana_left() { return sense["left"]; }
	void drink(real rate, real dt) {
		note(text("drink %.3f %.3f", rate / 1000.0, dt / 1000.0));
		drink_at_once((rate + 500) / 1000 * dt);
	}
	void drink_at_once(real amount) {
		note(text("less %.3f", amount / 1000.0));
		sense["left"] = sense["left"] > amount ? sense["left"] - amount : 0;
	}
	void ran_dry() { note("ran_dry"); }
	void change(bool bear) { note(text("change %d", bear)); }
	// What has health; a fissure, a charge and a clone.
	void felled() { note("felled"); }
	void show_widening() { note("show_widening"); }
	void go_off(real damage, real radius) { note(text("go_off %.3f %.3f", damage / 1000.0, radius / 1000.0)); }
	void backfire() { note("backfire"); }
	bool on_ground() { return on("ground"); }
	real speed() { return sense["speed"]; }
	void send(real degrees) { note(text("send %.3f", degrees / 1000.0)); }
	void drift(real dt) { note(text("drift %.3f", dt / 1000.0)); }
	// A planter's, and a thornplant's.
	real now() { return sense["clock"]; }
	bool stands() { return on("stands"); }
	void warn() { note("warn"); }
	void take_down() {
		note("take_down");
		sense["stands"] = 0;
	}
	bool plant() {
		note("plant");
		return on("planted");
	}
	void stand_still(bool still) { note(text("stand_still %d", still)); }
	bool top_stands() { return on("top"); }
	bool roof_within(real height) {
		note(text("roof_within %.3f", height / 1000.0));
		return on("roof");
	}
	void grow() { note("grow"); }
	bool wants_nothing() { return on("nothing"); }
	bool mendable() { return on("mendable"); }
	real tend(real cost) {
		note(text("tend %.3f", cost / 1000.0));
		return sense["took"];
	}
	void shoot(real harm, real speed, bool spits) { note(text("shoot %.3f %.3f %d", harm / 1000.0, speed / 1000.0, spits)); }
	real missing() { return sense["missing"]; }
	// The spells' about a death.
	void show_ring() { note("show_ring"); }
	int32_t foes_near(real radius) {
		note(text("foes_near %.3f", radius / 1000.0));
		return whole("foes");
	}
	void bless(int32_t i, real health) { note(text("bless %d %.3f", i, health / 1000.0)); }
	void blind(int32_t i) { note(text("blind %d", i)); }
	real life_of(int32_t i) { return sense["life"] + i * 2000; }
	void wound(int32_t i, real damage) { note(text("wound %d %.3f", i, damage / 1000.0)); }
	void perish() { note("perish"); }
	bool eat(real radius) {
		note(text("eat %.3f", radius / 1000.0));
		return on("there");
	}
	void feast() { note("feast"); }
	// The ailments'.
	void hurt(real damage) {
		note(text("hurt %.3f", damage / 1000.0));
		sense["life"] -= damage;
	}
	real life() { return sense["life"]; }
	bool living() { return sense["life"] > 0; }
	void ended(int32_t status) { note(text("ended %d", status)); }
	// PotatoC's: its variables by name.
	std::string code, kept;
	std::vector<std::pair<std::string, int32_t>> own_, globals_;
	std::string piece(int32_t at, int32_t end) { return kept.substr(at, end - at); }
	static int32_t find(const std::vector<std::pair<std::string, int32_t>> & in, const std::string & name) {
		for (size_t i = 0; i < in.size(); i++)
			if (in[i].first == name)
				return static_cast<int32_t>(i);
		return -1;
	}
	int32_t raw(int32_t at) { return code[at]; }
	int32_t raw_length() { return static_cast<int32_t>(code.size()); }
	void keep(int32_t letter) { kept += static_cast<char>(letter); }
	int32_t letter(int32_t at) { return kept[at]; }
	int32_t length() { return static_cast<int32_t>(kept.size()); }
	int32_t own(int32_t at, int32_t end) { return find(own_, piece(at, end)); }
	int32_t global(int32_t at, int32_t end) {
		const int32_t i = find(globals_, piece(at, end));
		return i < 0 ? -1 : i + 1000;
	}
	int32_t add_own(int32_t at, int32_t end) {
		own_.push_back({ piece(at, end), 0 });
		return static_cast<int32_t>(own_.size()) - 1;
	}
	int32_t read(int32_t v) { return v < 1000 ? own_[v].second : globals_[v - 1000].second; }
	void write(int32_t v, int32_t to) { (v < 1000 ? own_[v] : globals_[v - 1000]).second = to; }
	int32_t quotient(int32_t a, int32_t b) { return a / b; }
	int32_t run_function(int32_t at, int32_t end, int32_t t1, int32_t e1, int32_t n1, int32_t t2, int32_t e2, int32_t n2) {
		note(piece(at, end) + "(" + (t1 < 0 ? text("%d", n1) : piece(t1, e1)) + "," + (t2 < 0 ? text("%d", n2) : piece(t2, e2)) + ")");
		return whole("F");
	}
	goal::brain<body> * goal = nullptr;
	bool there() { return on("there"); }
	void attach() { note("attach"); }
	void detach() { note("detach"); }
	void lay() { note("lay"); }
	void place_home() { note("place_home"); }
	void came_home(bool quiet) { note(text("came_home %d", quiet)); }
	item::brain<body> * item = nullptr;
	// The rules': an answer for each number, turned about by what is sensed.
	bool answer(const char * what, int32_t n) {
		note(text("%s %d", what, n));
		return (n + whole("answers")) % 2 != 0;
	}
	bool for_side() { return on("for_side"); }
	int32_t by_side() { return whole("side"); }
	int32_t state_of(int32_t goal) {
		note(text("state_of %d", goal));
		return (goal + whole("states")) % 4 - 1;
	}
	bool all_are(int32_t group, int32_t state) { return answer("all_are", group * 4 + state); }
	bool all_are_carried(int32_t group) { return answer("all_are_carried", group); }
	bool carries(int32_t item) { return answer("carries", item); }
	bool carries_any(int32_t group) { return answer("carries_any", group); }
	bool in_group(int32_t goal, int32_t group) { return answer("in_group", goal * 8 + group); }
	bool is_away(int32_t item) { return answer("is_away", item); }
	bool is_home(int32_t item) { return answer("is_home", item); }
	void do_goal(int32_t goal, int32_t op) { note(text("do_goal %d %d", goal, op)); }
	void do_group(int32_t group, int32_t op) { note(text("do_group %d %d", group, op)); }
	void do_item(int32_t item, int32_t op) { note(text("do_item %d %d", item, op)); }
	void send_home(int32_t item) { note(text("send_home %d", item)); }
	void remove_items(int32_t group) { note(text("remove_items %d", group)); }
	void set_spawn(int32_t spawn, bool on) { note(text("set_spawn %d %d", spawn, on)); }
	void set_spawn_group(int32_t group, bool on) { note(text("set_spawn_group %d %d", group, on)); }
	void add_score(int32_t team, int32_t points) { note(text("add_score %d %d", team, points)); }
	void affect() { note("affect"); }
	void fire_target() { note("fire_target"); }
	void remove_self() { note("remove_self"); }
};

// A rule's variable set by its name (brain_fuzz.py's RULE_NUMBERS and RULE_FLAGS); false if it has none such.
bool set_rule(goal_rules::brain<body> & r, const std::string & name, int v) {
	const std::map<std::string, int32_t *> numbers {
		{ "item_is_needed", &r.item_is_needed }, { "item_from_group", &r.item_from_group }, { "item_from_not_group", &r.item_from_not_group },
		{ "item_has_moved", &r.item_has_moved }, { "item_not_has_moved", &r.item_not_has_moved }, { "goal_is_active", &r.goal_is_active },
		{ "goal_is_inactive", &r.goal_is_inactive }, { "goal_is_removed", &r.goal_is_removed }, { "group_is_active", &r.group_is_active },
		{ "group_is_inactive", &r.group_is_inactive }, { "group_is_removed", &r.group_is_removed }, { "else_goal", &r.else_goal },
		{ "goal_to_activate", &r.goal_to_activate }, { "goal_to_inactivate", &r.goal_to_inactivate }, { "goal_to_remove", &r.goal_to_remove },
		{ "goal_to_restore", &r.goal_to_restore }, { "group_to_activate", &r.group_to_activate }, { "group_to_inactivate", &r.group_to_inactivate },
		{ "group_to_remove", &r.group_to_remove }, { "group_to_restore", &r.group_to_restore }, { "item_to_give", &r.item_to_give },
		{ "item_to_remove", &r.item_to_remove }, { "item_to_return", &r.item_to_return }, { "item_group_to_remove", &r.item_group_to_remove },
		{ "spawn_to_remove", &r.spawn_to_remove }, { "spawn_to_restore", &r.spawn_to_restore }, { "spawn_group_to_remove", &r.spawn_group_to_remove },
		{ "spawn_group_to_restore", &r.spawn_group_to_restore }, { "all_active", &r.all_active }, { "all_active_goal", &r.all_active_goal },
		{ "all_carried", &r.all_carried }, { "all_carried_goal", &r.all_carried_goal }, { "goal_on_return", &r.goal_on_return },
		{ "points_1", &r.points_1 }, { "points_2", &r.points_2 }, { "points_3", &r.points_3 },
		{ "points_4", &r.points_4 }, { "points_own", &r.points_own }, { "owned_by", &r.owned_by },
	};
	const std::map<std::string, bool *> flags {
		{ "reversed", &r.reversed }, { "single", &r.single }, { "to_team", &r.to_team },
		{ "to_others", &r.to_others }, { "to_rest", &r.to_rest }, { "to_everyone", &r.to_everyone },
	};
	if (const auto n = numbers.find(name); n != numbers.end())
		*n->second = v;
	else if (const auto f = flags.find(name); f != flags.end())
		*f->second = v != 0;
	else
		return false;
	return true;
}

bool play(const std::string & path, std::string & trace) {
	body b;
	std::string kind, line;
	trigger::brain<body> trig;
	fireball::brain<body> ball;
	staff::brain<body> blow;
	bolt::brain<body> blt;
	pellets::brain<body> pel;
	duel_bot::brain<body> bot;
	door::brain<body> dr;
	goal::brain<body> gl;
	hurt::brain<body> vol;
	item::brain<body> it;
	goal_rules::brain<body> rules;
	touch::brain<body> tch;
	relay::brain<body> rel;
	spawns::brain<body> spn;
	comet::brain<body> com;
	status::brain<body> ail;
	ray::brain<body> beam;
	burst::brain<body> off;
	homing::brain<body> nose;
	seeker::brain<body> seek;
	stone::brain<body> stn;
	hold::brain<body> hld;
	bear::brain<body> br;
	rite::brain<body> rit;
	vitals::brain<body> vit;
	fissure::brain<body> fis;
	charge::brain<body> chg;
	clone::brain<body> cln;
	planter::brain<body> pla;
	thornplant::brain<body> tho;
	vit.body = fis.body = chg.body = cln.body = pla.body = tho.body = &b;
	nose.body = seek.body = stn.body = hld.body = br.body = rit.body = &b;
	potatoc::brain<body> pot;
	train::brain<body> tr;
	tch.body = rel.body = spn.body = com.body = pot.body = ail.body = beam.body = off.body = &b;
	tr.body = &b;
	b.relay = &rel;
	trig.body = ball.body = blow.body = blt.body = pel.body = bot.body = dr.body = gl.body = vol.body = it.body = rules.body = &b;
	std::ifstream in(path);
	while (std::getline(in, line)) {
		std::istringstream words(line);
		std::vector<std::string> w;
		for (std::string s; words >> s;)
			w.push_back(s);
		if (w.empty() || w[0][0] == '#')
			continue;
		if (w[0] == "brain") {
			kind = w[1];
			b.goal = kind == "goal" ? &gl : nullptr;
			b.item = &it;
			continue;
		}
		if (w[0] == "sense") {
			b.sense[w[1]] = thousandths(w[2]);
			continue;
		}
		b.did.clear();
		std::string said, state;
		const std::string what = kind + " " + w[0];
		if (what == "trigger think")
			trig.think(w[1] == "1", w[2] == "1", atoi(w[3].c_str()));
		else if (what == "trigger secondary_waits")
			trig.secondary_waits = w[1] == "1";
		else if (what == "trigger reset")
			trig.reset();
		else if (what == "trigger clear")
			trig.clear();
		else if (what == "trigger let_go")
			trig.let_go();
		else if (what == "fireball think")
			ball.think(thousandths(w[1]));
		else if (what == "duel_bot think")
			bot.think(thousandths(w[1]));
		else if (what == "fireball burst")
			ball.burst();
		else if (what == "bolt think")
			blt.think(thousandths(w[1]));
		else if (what == "bolt kind")
			blt.kind = static_cast<bolt::Kind>(atoi(w[1].c_str()));
		else if (what == "bolt hit")
			blt.hit();
		else if (what == "pellets cast")
			pel.cast(static_cast<pellets::Kind>(atoi(w[1].c_str())));
		else if (what == "staff swing")
			said = text(" -> %d", blow.swing(thousandths(w[1]), thousandths(w[2])));
		else if (what == "door wait")
			dr.wait = thousandths(w[1]);
		else if (what == "door damage")
			dr.damage = thousandths(w[1]);
		else if (what == "door team_no")
			dr.team_no = atoi(w[1].c_str());
		else if (what == "door named")
			dr.named = w[1] == "1";
		else if (what == "door use_only")
			dr.use_only = w[1] == "1";
		else if (what == "door no_auto_return")
			dr.no_auto_return = w[1] == "1";
		else if (what == "door always_returns")
			dr.always_returns = w[1] == "1";
		else if (what == "train holding")
			tr.holding = w[1] == "1";
		else if (what == "train speed")
			tr.speed = thousandths(w[1]);
		else if (what == "train damage")
			tr.damage = thousandths(w[1]);
		else if (what == "train begin")
			tr.begin(atoi(w[1].c_str()));
		else if (what == "train start")
			tr.start();
		else if (what == "train think")
			tr.think(thousandths(w[1]));
		else if (what == "train arrive") {
			if (tr.rolling)
				tr.arrive(true);
		} else if (what == "train set_off")
			tr.set_off(atoi(w[1].c_str()));
		else if (what == "train blocked")
			tr.blocked();
		else if (what == "touch team_no")
			tch.team_no = atoi(w[1].c_str());
		else if (what == "touch set_wait")
			tch.set_wait(thousandths(w[1]));
		else if (what == "touch once")
			tch.once = w[1] == "1";
		else if (what == "touch work")
			said = text(" -> %d", tch.work(atoi(w[1].c_str())));
		else if (what == "touch ready_again")
			said = text(" -> %d", tch.ready_again());
		else if (what == "touch think")
			tch.think(thousandths(w[1]));
		else if (what == "relay threaded")
			rel.threaded = w[1] == "1";
		else if (what == "relay set_off")
			rel.set_off();
		else if (what == "relay due")
			rel.due(atoi(w[1].c_str()));
		else if (what == "spawns begin")
			spn.begin();
		else if (what == "spawns is_home")
			said = text(" -> %d", spn.is_home(atoi(w[1].c_str())));
		else if (what == "spawns pick")
			said = text(" -> %d", spn.pick(atoi(w[1].c_str()), atoi(w[2].c_str())));
		else if (what == "ray land")
			beam.land(static_cast<ray::Kind>(atoi(w[1].c_str())), w[2] == "1", w[3] == "1");
		else if (what == "burst cast")
			off.cast(static_cast<burst::Kind>(atoi(w[1].c_str())));
		else if (what == "status poison")
			said = text(" -> %d", ail.poison());
		else if (what == "status burn")
			said = text(" -> %d", ail.burn());
		else if (what == "status frost")
			said = text(" -> %d", ail.frost(thousandths(w[1])));
		else if (what == "status clear")
			said = text(" -> %d", ail.clear(atoi(w[1].c_str())));
		else if (what == "status clear_all")
			ail.clear_all();
		else if (what == "status think")
			ail.think(thousandths(w[1]), w[2] == "1");
		else if (what == "comet think")
			com.think(thousandths(w[1]));
		else if (what == "comet burst")
			com.burst();
		else if (what == "comet pick")
			said = text(" -> %d", com.pick());
		else if (what == "homing steer")
			nose.steer(thousandths(w[1]));
		else if (what == "homing sees")
			nose.sees = thousandths(w[1]);
		else if (what == "homing looks_every")
			nose.looks_every = thousandths(w[1]);
		else if (what == "seeker begin")
			seek.begin(static_cast<seeker::Kind>(atoi(w[1].c_str())));
		else if (what == "seeker found")
			seek.found();
		else if (what == "seeker leave")
			seek.leave();
		else if (what == "seeker burst")
			seek.burst();
		else if (what == "seeker think")
			seek.think(thousandths(w[1]));
		else if (what == "stone knock")
			stn.knock(thousandths(w[1]), w[2] == "1");
		else if (what == "stone think")
			stn.think(thousandths(w[1]));
		else if (what == "hold price")
			said = text(" -> %.3f", hld.price(thousandths(w[1]), thousandths(w[2])) / 1000.0);
		else if (what == "hold cast")
			hld.cast(thousandths(w[1]));
		else if (what == "hold let_go")
			hld.let_go();
		else if (what == "hold think")
			hld.think(thousandths(w[1]), thousandths(w[2]));
		else if (what == "vitals begin")
			vit.begin(thousandths(w[1]));
		else if (what == "vitals mends") {
			vit.regen_amount = thousandths(w[1]);
			vit.regen_interval = thousandths(w[2]);
		} else if (what == "vitals hurt")
			vit.hurt(thousandths(w[1]));
		else if (what == "vitals mend")
			vit.mend(thousandths(w[1]));
		else if (what == "vitals fell")
			vit.fell();
		else if (what == "vitals think")
			vit.think(thousandths(w[1]));
		else if (what == "fissure think")
			fis.think(thousandths(w[1]));
		else if (what == "charge begin")
			chg.begin();
		else if (what == "charge clear")
			chg.clear();
		else if (what == "charge think")
			chg.think(thousandths(w[1]), thousandths(w[2]));
		else if (what == "charge share")
			said = text(" -> %.3f %.3f", chg.share_at(chg.time) / 1000.0, chg.harm_of(chg.share_at(chg.time)) / 1000.0);
		else if (what == "clone ready")
			said = text(" -> %d", cln.ready());
		else if (what == "clone cast")
			cln.cast(w[1] == "1");
		else if (what == "clone think")
			cln.think(thousandths(w[1]));
		else if (what == "planter stalk_ready")
			said = text(" -> %d", pla.stalk_ready());
		else if (what == "planter cast_stalk")
			pla.cast_stalk();
		else if (what == "planter let_go")
			pla.let_go();
		else if (what == "planter thorn_ready")
			said = text(" -> %d", pla.thorn_ready());
		else if (what == "planter thorn_price")
			said = text(" -> %.3f", pla.thorn_price() / 1000.0);
		else if (what == "planter cast_thorn")
			said = text(" -> %.3f", pla.cast_thorn() / 1000.0);
		else if (what == "thornplant grown")
			tho.grown();
		else if (what == "thornplant shot")
			tho.shot();
		else if (what == "thornplant is")
			said = text(" -> %.3f %.3f %.3f %.3f %.3f %.3f", tho.whole() / 1000.0, tho.damage() / 1000.0, tho.rests() / 1000.0, tho.reach() / 1000.0,
			    tho.prick() / 1000.0, tho.push() / 1000.0);
		else if (what == "thornplant nothing")
			said = text(" -> %d", tho.wants_nothing());
		else if (what == "thornplant tend")
			said = text(" -> %.3f", tho.tend(thousandths(w[1]), thousandths(w[2])) / 1000.0);
		else if (what == "thornplant think")
			tho.think(thousandths(w[1]));
		else if (what == "bear turn")
			br.turn();
		else if (what == "bear clear")
			br.clear();
		else if (what == "bear think")
			br.think(thousandths(w[1]));
		else if (what == "rite cast")
			rit.cast(static_cast<rite::Kind>(atoi(w[1].c_str())));
		else if (what == "potatoc global")
			b.globals_.push_back({ w[1], 0 });
		else if (what == "potatoc code") {
			b.code = line.substr(5);
			b.kept.clear();
			pot.clean();
			said = " " + b.kept;
		} else if (what == "potatoc run") {
			b.own_.clear();
			said = text(" -> %d", pot.run());
		} else if (what == "door lets_in")
			said = text(" -> %d", dr.lets_in(atoi(w[1].c_str())));
		else if (what == "door work")
			dr.work();
		else if (what == "door toggle")
			dr.toggle(w[1] == "1");
		else if (what == "door blocked")
			dr.blocked();
		else if (what == "door reverse")
			dr.reverse();
		else if (what == "door arrive") {
			if (dr.state == door::State::GOING_UP)
				dr.hit_top();
			else if (dr.state == door::State::GOING_DOWN)
				dr.hit_bottom();
		} else if (what == "door think")
			dr.think(thousandths(w[1]));
		else if (what == "goal wait")
			gl.wait = thousandths(w[1]);
		else if (what == "goal delay")
			gl.delay = thousandths(w[1]);
		else if (what == "goal rest")
			gl.rest = thousandths(w[1]);
		else if (what == "goal team_no")
			gl.team_no = atoi(w[1].c_str());
		else if (what == "goal by_touch")
			gl.by_touch = w[1] == "1";
		else if (what == "goal is_for")
			said = text(" -> %d", gl.is_for(atoi(w[1].c_str())));
		else if (what == "goal touchable")
			said = text(" -> %d", gl.touchable());
		else if (what == "goal activate")
			said = text(" -> %d", gl.activate());
		else if (what == "goal put_back")
			gl.put_back();
		else if (what == "goal remove")
			gl.remove();
		else if (what == "goal think")
			gl.think(thousandths(w[1]));
		else if (what == "hurt team_no")
			vol.team_no = atoi(w[1].c_str());
		else if (what == "hurt delay")
			vol.delay = thousandths(w[1]);
		else if (what == "hurt enter")
			vol.enter(atoi(w[1].c_str()));
		else if (what == "hurt empty")
			vol.empty();
		else if (what == "hurt toggle")
			vol.toggle();
		else if (what == "hurt hurts")
			said = text(" -> %d", vol.hurts(atoi(w[1].c_str())));
		else if (what == "hurt think")
			vol.think(thousandths(w[1]));
		else if (what == "item delay")
			it.delay = thousandths(w[1]);
		else if (what == "item wait")
			it.wait = thousandths(w[1]);
		else if (what == "item rest")
			it.rest = thousandths(w[1]);
		else if (what == "item pause")
			it.pause = thousandths(w[1]);
		else if (what == "item team_no")
			it.team_no = atoi(w[1].c_str());
		else if (what == "item by_touch")
			it.by_touch = w[1] == "1";
		else if (what == "item fixed")
			it.fixed = w[1] == "1";
		else if (what == "item home_when_dropped")
			it.home_when_dropped = w[1] == "1";
		else if (what == "item remove_after_pause")
			it.remove_after_pause = w[1] == "1";
		else if (what == "item home_after_pause")
			it.home_after_pause = w[1] == "1";
		else if (what == "item home_when_removed")
			it.home_when_removed = w[1] == "1";
		else if (what == "item is_for")
			said = text(" -> %d", it.is_for(atoi(w[1].c_str())));
		else if (what == "item touchable")
			said = text(" -> %d", it.touchable());
		else if (what == "item activate")
			said = text(" -> %d", it.activate());
		else if (what == "item drop")
			it.drop();
		else if (what == "item go_home")
			it.go_home(w[1] == "1");
		else if (what == "item put_back")
			it.put_back();
		else if (what == "item remove")
			it.remove(w[1] == "1");
		else if (what == "item restore")
			it.restore();
		else if (what == "item think")
			it.think(thousandths(w[1]));
		else if (what == "goal_rules met")
			said = text(" -> %d", rules.met());
		else if (what == "goal_rules would_be_met")
			said = text(" -> %d", rules.would_be_met());
		else if (what == "goal_rules work")
			rules.work();
		else if (what == "goal_rules home_again")
			rules.home_again();
		else if (what == "goal_rules touches")
			said = text(" -> %d", rules.touches(w[1] == "1", atoi(w[2].c_str()), atoi(w[3].c_str())));
		else if (what == "goal_rules words_for")
			said = text(" -> %d", rules.words_for(w[1] == "1", atoi(w[2].c_str()), atoi(w[3].c_str()), w[4] == "1", w[5] == "1", w[6] == "1", w[7] == "1",
			    w[8] == "1"));
		else if (kind == "goal_rules" && set_rule(rules, w[0], atoi(w[1].c_str())))
			;
		else {
			fprintf(stderr, "brain_trace: can't read: %s\n", line.c_str());
			return false;
		}
		if (kind == "trigger")
			state = text("down %d %d cooldown %d auto %d charging %d", trig.fire_down, trig.alt_down, trig.cooldown_ms, trig.auto_firing, trig.charging);
		else if (kind == "fireball")
			state = text("flying %d age %.3f", ball.flying, ball.age / 1000.0);
		else if (kind == "bolt")
			state = text("flying %d age %.3f speed %.3f", blt.flying, blt.age / 1000.0, blt.speed() / 1000.0);
		else if (kind == "pellets")
			state = "-";
		else if (kind == "staff")
			state = text("%.3f %.3f %.3f", blow.COOLDOWN / 1000.0, blow.DAMAGE / 1000.0, blow.REACH / 1000.0);
		else if (kind == "door")
			state = text("state %d waiting %d flip %d touch %d", static_cast<int>(dr.state), dr.waiting, dr.pending_flip, dr.opens_on_touch());
		else if (kind == "goal")
			state = text("state %d pending %d resetting %d", static_cast<int>(gl.state), gl.pending, gl.resetting);
		else if (kind == "hurt")
			state = text("on %d occupied %d fired %d left %.3f", vol.on, vol.occupied, vol.fired, vol.left / 1000.0);
		else if (kind == "item")
			state = text("state %d held %d moved %d pending %d lying %d %.3f home %d untouched %.3f", static_cast<int>(it.state), it.held, it.moved, it.pending,
			    it.lying, it.lie_left / 1000.0, it.going_home, it.untouched_left / 1000.0);
		else if (kind == "goal_rules" || kind == "spawns" || kind == "ray" || kind == "burst" || kind == "rite")
			state = "-";
		else if (kind == "homing")
			state = text("hunting %d wait %.3f", nose.hunting, nose.look_wait / 1000.0);
		else if (kind == "seeker")
			state = text("flying %d leaving %d age %.3f life %.3f speed %.3f", seek.flying, seek.leaving, seek.age / 1000.0, seek.life / 1000.0, seek.speed() / 1000.0);
		else if (kind == "stone")
			state = text("flying %d fading %d age %.3f", stn.flying, stn.fading, stn.age / 1000.0);
		else if (kind == "hold")
			state = text("paid %d left %.3f", hld.paid, b.sense["left"] / 1000.0);
		else if (kind == "bear")
			state = text("bear %d wait %.3f left %.3f", br.is_bear, br.wait / 1000.0, b.sense["left"] / 1000.0);
		else if (kind == "vitals")
			state = text("health %.3f of %.3f dead %d last %.3f wait %.3f", vit.health / 1000.0, vit.max_health / 1000.0, vit.is_dead, vit.last_damage / 1000.0,
			    vit.regen_wait / 1000.0);
		else if (kind == "fissure")
			state = text("phase %d age %.3f", static_cast<int>(fis.phase), fis.age / 1000.0);
		else if (kind == "charge")
			state = text("charging %d %.3f", chg.charging, chg.time / 1000.0);
		else if (kind == "clone")
			state = text("age %.3f", cln.age / 1000.0);
		else if (kind == "planter")
			state = text("building %d warned %.3f", pla.building, pla.warned_at / 1000.0);
		else if (kind == "thornplant")
			state = text("level %d growing %d shooting %d wait %.3f", tho.level, tho.growing, tho.shooting, tho.wait / 1000.0);
		else if (kind == "touch")
			state = text("fired %d rest %.3f", tch.fired, tch.rest_left / 1000.0);
		else if (kind == "train")
			state = text("at %d holding %d rolling %d cut %d waiting %d %.3f speed %.3f hurt %.3f", tr.corner, tr.holding, tr.rolling, tr.cut_short, tr.waiting,
			    tr.wait_left / 1000.0, tr.speed / 1000.0, tr.hurt_left / 1000.0);
		else if (kind == "relay")
			state = text("running %d", rel.running);
		else if (kind == "comet")
			state = text("flying %d age %.3f", com.flying, com.age / 1000.0);
		else if (kind == "status")
			state = text("poison %d burn %.3f frost %.3f dot %.3f well %d grip %.3f", ail.has(status::POISON), ail.burn_left / 1000.0, ail.frost_left / 1000.0,
			    ail.dot_wait / 1000.0, ail.well(), ail.grip() / 1000.0);
		else if (kind == "potatoc")
			state = text("a %d b %d", b.globals_[0].second, b.globals_.size() > 1 ? b.globals_[1].second : 0);
		else
			state = text("side %d step %.3f seen %.3f lost %.3f near %.3f", bot.side, bot.step_left / 1000.0, bot.seen_for / 1000.0, bot.lost_for / 1000.0,
			    bot.near_for / 1000.0);
		trace += w[0] + said + ":" + (b.did.empty() ? " -" : b.did) + " | " + state + "\n";
	}
	return true;
}

} // namespace

int main(int argc, char ** argv) {
	for (int i = 2; i < argc; i++) {
		std::string path = argv[i], trace;
		if (!play(path, trace))
			return 1;
		std::string name = path.substr(path.rfind('/') + 1);
		std::ofstream(std::string(argv[1]) + "/" + name.substr(0, name.rfind('.')) + ".trace") << trace;
	}
	return 0;
}
