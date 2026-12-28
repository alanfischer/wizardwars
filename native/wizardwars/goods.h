// What a map does to whoever touches it: its pickups (info_tfgoal and i_t_g, which give health and mana:
// ww_chasm's crystals, ww_wstland4's backpacks), and its trigger_hurts (the bottom of ww_chasm's chasm).
// Whom each is for, when, and when again is the game's own GDScript, src/brains/goal_brain.gd and
// hurt_brain.gd, as the C++ lite-godot's gdsub.py makes of them (goal_gen.h, hurt_gen.h). These are their
// bodies, as info_tfgoal.gd and trigger_hurt.gd are in Godot. A goal that wants a flag carried, or that gives neither
// health nor mana, is left out.
#pragma once
#include <stdint.h>

#include "goal_gen.h"
#include "hurt_gen.h"
#include "map.h"
#include "mover.h"
#include "space.h"
#include "visitor.h"

namespace goods {

using space::metre;

struct box {
	int32_t lo[3], hi[3]; // Q16 map units

	void of(const map::brush & b) {
		for (int i = 0; i < 3; i++) {
			lo[i] = b.mins[i] * 65536;
			hi[i] = b.maxs[i] * 65536;
		}
	}
	// Whether a wizard, its box's centre at pos, touches it.
	bool touches(const int32_t pos[3]) const {
		constexpr int32_t wide = 16 << 16; // hull 1's, half across
		for (int i = 0; i < 3; i++) {
			const int32_t half = i == 1 ? mover::body_feet : wide;
			if (pos[i] + half < lo[i] || pos[i] - half > hi[i])
				return false;
		}
		return true;
	}
};

struct pickup {
	box in;
	int32_t health, mana; // what it gives, thousandths
	bool brush; // where the map has something to see (ww_chasm's crystals), else a model (ww_wstland4's backpacks)
	bool open, shown;
	visitor * visitors; // this tick's
	int by; // which of them set it off
	goal::brain<pickup> mind;

	bool there() const { return shown; }
	void middle(int32_t out[3]) const {
		for (int i = 0; i < 3; i++)
			out[i] = in.lo[i] / 2 + in.hi[i] / 2;
	}

	// The brain's (goal_brain_host.gd).
	bool allowed() { return mind.is_for(visitors[by].team); }
	void give() {
		visitors[by].heal += health;
		visitors[by].mana += mana;
		visitors[by].took = true;
	}
	void set_open(bool on) { open = on; }
	void set_shown(bool on) { shown = on; }
};

struct hurt {
	box in;
	int32_t damage; // thousandths; below 0 it heals
	uint8_t was_in; // the visitors in it, a bit each
	uint8_t who[max_visitors]; // those the brain is told of, by its numbers
	int num;
	visitor * visitors; // this tick's
	::hurt::brain<hurt> mind;

	// The brain's (hurt_brain_host.gd).
	int32_t inside() { return num; }
	bool alive(int32_t) { return true; } // the dead aren't there at all
	int32_t side(int32_t i) { return visitors[who[i]].team; }
	bool harm(int32_t i, bool) {
		visitor & v = visitors[who[i]];
		(damage < 0 ? v.heal : v.hurt) += damage < 0 ? -damage : damage;
		return true;
	}
	void fire() {} // the map's scripts aren't run
};

class all {
public:
	static constexpr int max_pickups = 24, max_hurts = 8;

	void find(const uint8_t * map) {
		pickups_ = hurts_ = 0;
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++) {
			if (e[i].is("i_t_g") || e[i].is("info_tfgoal"))
				add_pickup(e[i]);
			else if (e[i].is("trigger_hurt") && e[i].shape() && hurts_ < max_hurts && !(e[i].number("spawnflags") & 1)) { // 1: off at the start
				hurt & h = hurt_[hurts_++];
				h = hurt {};
				h.mind.body = &h;
				h.in.of(*e[i].shape());
				h.damage = e[i].thousandths("dmg", 10000);
				h.mind.team_no = e[i].number("team_no");
				const int32_t delay = e[i].thousandths("delay", 500);
				h.mind.delay = delay > 0 ? delay : 500;
			}
		}
	}

	// ms on, and what that does to the wizards.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		for (int i = 0; i < pickups_; i++) {
			pickup & p = pickup_[i];
			p.visitors = visitors;
			for (int c = 0; c < N && p.open && p.mind.touchable(); c++)
				if (visitors[c].team && p.in.touches(visitors[c].pos)) {
					const int before = p.by;
					p.by = c;
					if (!p.mind.activate())
						p.by = before;
				}
			p.mind.think(ms);
		}
		for (int i = 0; i < hurts_; i++) {
			hurt & h = hurt_[i];
			h.visitors = visitors;
			uint8_t now_in = 0;
			for (int c = 0; c < N; c++)
				if (visitors[c].team && h.in.touches(visitors[c].pos))
					now_in |= static_cast<uint8_t>(1 << c);
			for (int c = 0; c < N; c++)
				if ((now_in & ~h.was_in) >> c & 1) {
					h.who[0] = static_cast<uint8_t>(c);
					h.num = 1;
					h.mind.enter(0);
				}
			if (h.was_in && !now_in)
				h.mind.empty();
			h.was_in = now_in;
			h.num = 0;
			for (int c = 0; c < N; c++)
				if (now_in >> c & 1)
					h.who[h.num++] = static_cast<uint8_t>(c);
			h.mind.think(ms);
		}
	}

	int count() const { return pickups_; }
	const pickup & at(int i) const { return pickup_[i]; }
	int num_hurts() const { return hurts_; }
	const hurt & hurt_at(int i) const { return hurt_[i]; }

private:
	pickup pickup_[max_pickups] {};
	hurt hurt_[max_hurts] {};
	int pickups_ = 0, hurts_ = 0;

	void add_pickup(const map::entity & e) {
		const int32_t health = e.number("health") + e.number("ammo_medikit");
		const int32_t mana = e.number("ammo_shells") + e.number("ammo_nails") + e.number("ammo_cells") + e.number("ammo_rockets");
		// Touched to be taken (goal_activation 1, or none said), and there from the start (goal_state 2 or none).
		const int32_t how = e.number("goal_activation", e.number("g_a")), state = e.number("goal_state");
		if ((health <= 0 && mana <= 0) || (how && !(how & 1)) || (state && state != 2) || e.number("items_allowed") || pickups_ == max_pickups)
			return;
		pickup & p = pickup_[pickups_++];
		p = pickup {};
		p.mind.body = &p;
		p.open = p.shown = true;
		if (e.shape()) {
			p.in.of(*e.shape());
			p.brush = true;
		} else { // a model: touched from a metre away, as info_tfgoal.gd has it
			for (int i = 0; i < 3; i++) {
				p.in.lo[i] = e.pos[i] - metre;
				p.in.hi[i] = e.pos[i] + metre;
			}
		}
		p.health = health * 1000;
		p.mana = mana * 1000;
		p.mind.team_no = e.number("team_no");
		p.mind.wait = e.thousandths("wait");
		p.mind.delay = e.thousandths("delay_time");
		p.mind.rest = e.thousandths("active_time");
	}
};

} // namespace goods
