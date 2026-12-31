// Plays scenarios through the C++ that lite-godot's gdsub.py makes of the game's shared scripts (src/shared/*.gd),
// on a stage that answers what each scenario says is sensed and writes down what the script has it do: the trace
// shared_trace.gd writes for the GDScript. ./run.sh compares them. The scripts' actors are shared_actors.py's.
//
//   shared_trace out_dir scenario.scenario...
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "headers.h" // every script's

namespace {

using words = std::vector<std::string>;

int32_t thousandths(const std::string & s) { return static_cast<int32_t>(lround(atof(s.c_str()) * 1000.0)); }

template <typename... T> std::string text(const char * f, T... v) {
	char buf[200];
	snprintf(buf, sizeof buf, f, v...);
	return buf;
}

// One of the shared scripts, on a stage.
struct actor {
	virtual ~actor() = default;
	virtual bool play(const words & w, std::string & said) = 0; // a line of a scenario's; false if the script has no such thing
	virtual std::string constants() = 0;
	virtual std::string shown() = 0; // its variables
};

struct stage {
	using real = int32_t;
	std::map<std::string, real> sense { { "armed", 1000 } };
	std::string did;
	void note(const std::string & what) { did += " " + what + ";"; }
	std::unique_ptr<actor> playing;
	void has_it(const words & w) { // the script do something itself, as it asks for something
		std::string said;
		playing->play(w, said);
	}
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
	bool fly(real dt) { // whether it met something
		note(text("fly %.3f", dt / 1000.0));
		return on("met");
	}
	bool met_someone() { return on("someone"); }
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
		if (on("removes")) // what it does takes it away itself
			has_it({ "remove", "1" });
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
	int32_t outputs() { return whole("outputs"); }
	real delay_of(int32_t) { return sense["delay"]; }
	void fire(int32_t output) {
		note(text("fire %d", output));
		if (on("again")) { // it leads back to the relay
			sense["again"] = 0;
			has_it({ "set_off" });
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
	void lift(real speed, real up, real radius) { note(text("lift %.3f %.3f %.3f", speed / 1000.0, up / 1000.0, radius / 1000.0)); }
	void kick(real speed, real from) { note(text("kick %.3f %.3f", speed / 1000.0, from / 1000.0)); }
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
	real asks() { return sense["asks"]; }
	real drain() { return sense["drain"]; }
	bool ready() { return on("ready"); }
	bool perform() {
		note("perform");
		return on("performed");
	}
	real spent() { return sense["spent"]; }
	void spend(real amount) { drink_at_once(amount); }
	// What a bot carries, turned about by what is sensed.
	real range_of(int32_t i) { return (i * 7 + whole("ranges")) % 5 * 6000; }
	bool affordable(int32_t i) { return (i * 5 + whole("purse")) % 3 != 0; }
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
	void set_code(const std::string & to) {
		code = to;
		kept.clear();
		own_.clear();
	}
	std::string shown() {
		std::string s = kept.empty() ? "" : " " + kept;
		for (const auto & v : globals_)
			s += text(" %s %d", v.first.c_str(), v.second);
		return s;
	}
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
	bool there() { return on("there"); }
	void attach() { note("attach"); }
	void detach() { note("detach"); }
	void lay() { note("lay"); }
	void place_home() { note("place_home"); }
	void came_home(bool quiet) { note(text("came_home %d", quiet)); }
	// The rules': an answer for each number, turned about by what is sensed.
	bool answer(const char * what, int32_t n) {
		note(text("%s %d", what, n));
		return (n + whole("answers")) % 2 != 0;
	}
	bool anyone() { return on("anyone"); }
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

#include "actors.h"

bool play(const std::string & path, std::string & trace) {
	stage on;
	std::string line;
	std::ifstream in(path);
	while (std::getline(in, line)) {
		std::istringstream split(line);
		words w;
		for (std::string s; split >> s;)
			w.push_back(s);
		if (w.empty() || w[0][0] == '#')
			continue;
		on.did.clear();
		std::string said;
		if (w[0] == "script" && (on.playing = actor_of(w[1], on)))
			trace += line + ":" + on.playing->constants() + "\n";
		else if (w[0] == "sense")
			on.sense[w[1]] = thousandths(w[2]);
		else if (w[0] == "global") // PotatoC's
			on.globals_.push_back({ w[1], 0 });
		else if (w[0] == "code")
			on.set_code(line.substr(5));
		else if (!on.playing || !on.playing->play(w, said)) {
			fprintf(stderr, "shared_trace: can't read: %s\n", line.c_str());
			return false;
		} else
			trace += w[0] + said + ":" + (on.did.empty() ? " -" : on.did) + " |" + on.playing->shown() + on.shown() + "\n";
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
