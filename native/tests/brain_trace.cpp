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

#include "door_gen.h"
#include "duel_bot_gen.h"
#include "fireball_gen.h"
#include "goal_gen.h"
#include "hurt_gen.h"
#include "staff_gen.h"
#include "trigger_gen.h"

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
	bool fly(real dt) {
		note(text("fly %.3f", dt / 1000.0));
		return on("met");
	}
	void show_burst() { note("show_burst"); }
	void push_out(real speed, real radius) { note(text("push_out %.3f %.3f", speed / 1000.0, radius / 1000.0)); }
	void hurt_near(real damage, real radius) { note(text("hurt_near %.3f %.3f", damage / 1000.0, radius / 1000.0)); }
	void gone() { note("gone"); }
	bool meets(real reach) {
		note(text("meets %.3f", reach / 1000.0));
		return on("met");
	}
	void strike(real damage) { note(text("strike %.3f", damage / 1000.0)); }
	bool foe_seen() { return on("seen"); }
	real foe_distance() { return sense["distance"]; }
	bool can_cast() { return on("mana"); }
	void face(real dt) { note(text("face %.3f", dt / 1000.0)); }
	bool faced() { return on("faced"); }
	void go(int32_t ahead, int32_t side) { note(text("go %d %d", ahead, side)); }
	void hold(int32_t weapon, bool down) { note(text("hold %d %d", weapon, down)); }
	int32_t roll(int32_t n) { return whole("roll") % n; }
	void rise() { note("rise"); }
	void fall() { note("fall"); }
	void at_top() { note("at_top"); }
	void at_bottom() { note("at_bottom"); }
	void hurt_blocker(real damage) { note(text("hurt_blocker %.3f", damage / 1000.0)); }
	void reverse_gang() { note("reverse_gang"); }
	bool allowed() { return on("allowed"); }
	void give() {
		note("give");
		if (on("removes")) // what it does takes it away itself
			goal->remove();
	}
	void set_open(bool on) { note(text("set_open %d", on)); }
	void set_shown(bool on) { note(text("set_shown %d", on)); }
	int32_t inside() { return whole("inside"); }
	bool alive(int32_t) { return on("alive"); }
	int32_t side(int32_t who) { return whole("side") + who; }
	bool harm(int32_t who, bool entering) {
		note(text("harm %d %d", who, entering));
		return on("harmed");
	}
	void fire() { note("fire"); }
	goal::brain<body> * goal = nullptr;
};

bool play(const std::string & path, std::string & trace) {
	body b;
	std::string kind, line;
	trigger::brain<body> trig;
	fireball::brain<body> ball;
	staff::brain<body> blow;
	duel_bot::brain<body> bot;
	door::brain<body> dr;
	goal::brain<body> gl;
	hurt::brain<body> vol;
	trig.body = ball.body = blow.body = bot.body = dr.body = gl.body = vol.body = &b;
	b.goal = &gl;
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
		else if (what == "door lets_in")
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
		else {
			fprintf(stderr, "brain_trace: can't read: %s\n", line.c_str());
			return false;
		}
		if (kind == "trigger")
			state = text("down %d %d cooldown %d auto %d charging %d", trig.fire_down, trig.alt_down, trig.cooldown_ms, trig.auto_firing, trig.charging);
		else if (kind == "fireball")
			state = text("flying %d age %.3f", ball.flying, ball.age / 1000.0);
		else if (kind == "staff")
			state = text("%.3f %.3f %.3f", blow.COOLDOWN / 1000.0, blow.DAMAGE / 1000.0, blow.REACH / 1000.0);
		else if (kind == "door")
			state = text("state %d waiting %d flip %d touch %d", static_cast<int>(dr.state), dr.waiting, dr.pending_flip, dr.opens_on_touch());
		else if (kind == "goal")
			state = text("state %d pending %d resetting %d", static_cast<int>(gl.state), gl.pending, gl.resetting);
		else if (kind == "hurt")
			state = text("on %d occupied %d fired %d left %.3f", vol.on, vol.occupied, vol.fired, vol.left / 1000.0);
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
