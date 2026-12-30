// The map's trigger chains: what sets off what, by "target" and "targetname", as trigger_system.gd is in Godot.
// Volumes that fire when walked into (trigger_multiple, trigger_once), what passes a trigger on or fires several in
// turn (trigger_relay, trigger_auto, multi_manager), and the map's scripts (potatoc) are here; doors, buttons,
// goals, trigger_hurts and spawn points are their own headers'. When each fires is the game's own GDScript,
// touch.gd and relay.gd, as the C++ lite-godot's gdsub.py makes of them (touch_gen.h, relay_gen.h).
//
// Left out: what only turns lights, glows, beams and sprites on and off, or fades the screen; what turns;
// func_wall's other pictures; and of a script's functions, those of the weather, the light and where things are.
#pragma once
#include <stdint.h>
#include <string.h>

#include "brushes.h"
#include "doors.h"
#include "goals.h"
#include "hurts.h"
#include "map.h"
#include "relay_gen.h"
#include "scripts.h"
#include "spawns.h"
#include "touch_gen.h"
#include "trains.h"
#include "triggers.h"
#include "visitor.h"

namespace chains {

// What the chains have the game do.
struct game {
	virtual void say(const char * words, int about) = 0; // to everyone, as the map has them
	virtual void sound(const char * path, const int32_t * at) = 0; // everywhere, if at is null
	virtual void comet(int visitor) = 0; // a spawn guard's, on whoever that is
	virtual void respawn_all() = 0;
	virtual void remove_plants() = 0;
	virtual void score(int visitor, int32_t points) = 0;
	virtual int32_t roll(int32_t from, int32_t to) = 0;

protected:
	~game() = default;
};

class all {
public:
	static constexpr int max_named = 128, max_volumes = 40, max_relays = 32, max_pending = 24;
	static constexpr int deepest = 12; // a chain can lead back to itself

	goals::all * goals = nullptr;
	doors::all * doors = nullptr;
	hurts::all * hurts = nullptr;
	trains::all * trains = nullptr;
	spawns::all * spawns = nullptr;
	game * world = nullptr;

	// The map's, as it begins; the others have found theirs.
	void find(const uint8_t * map) {
		now() = this;
		named_ = volumes_ = relays_ = pending_ = scripts_ = left_out_ = deep_ = 0;
		fired_ = 0;
		began_ = false;
		script_.begin(this);
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++)
			add(e[i]);
	}

	// ms on. The visitors are those the others are ticked with.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		count_ = N;
		visitors_ = visitors;
		if (!began_) { // once all there is to fire is there
			began_ = true;
			for (int i = 0; i < relays_; i++)
				if (relay_[i].is->is("trigger_auto"))
					relay_[i].by_whom(nobody, [](relay & r) { r.mind.set_off(); });
		}
		// Those that are due, in the order they were set off; what they set off in turn isn't, yet.
		for (int i = 0; i < pending_; i++)
			pend_[i].left -= ms;
		for (int i = 0; i < pending_;) {
			if (pend_[i].left > 0) {
				i++;
				continue;
			}
			const pending p = pend_[i];
			memmove(&pend_[i], &pend_[i + 1], static_cast<size_t>(--pending_ - i) * sizeof *pend_);
			relay_[p.relay].by_whom(p.by, [&](relay & r) { r.mind.due(p.output); });
			i = 0;
		}
		triggers::set near = triggers_near(visitors);
		for (int i = 0; i < volumes_; i++) {
			volume & v = volume_[i];
			v.mind.think(ms);
			for (int c = 0; near.has(v.number) && c < N && v.mind.ready_again(); c++)
				if (visitors[c].team && reach(visitors[c].pos).touches(triggers::box_of(v.number))) {
					v.work(c, visitors[c].team);
					near = triggers_near(visitors); // it may have moved someone
				}
		}
	}

	// All that is named so, n letters of it, set off by visitor by, or nobody.
	void fire(const char * name, int n, int by, how type) {
		if (!n || deep_ == deepest)
			return;
		deep_++;
		fired_++;
		const uint16_t h = hash_of(name, n);
		for (int i = 0; i < named_; i++)
			if (name_[i].hash == h && strncmp(name_[i].is->get("targetname"), name, static_cast<size_t>(n)) == 0 && !name_[i].is->get("targetname")[n])
				set_off(name_[i], by, type);
		deep_--;
	}

	// The minds' and the maps' scripts' way in.
	static all *& now() {
		static constinit all * it = nullptr;
		return it;
	}

	bool scores() const { return scripts_ > 0; } // the scripts keep the teams' scores
	uint32_t fired() const { return fired_; }
	// What of the map there was no room for: its and the others', but for the goals'.
	int left_out() const {
		return left_out_ + script_.short_of_room() + triggers::left_out() + (doors ? doors->left_out() + hurts->left_out() + trains->left_out() + spawns->left_out() : 0);
	}
	int volumes() const { return volumes_; }
	const map::entity & volume_at(int i) const { return *volume_[i].is; }
	template <class Mix> void hash(Mix mix) const {
		mix(fired_);
		script_.hash(mix);
		for (int i = 0; i < pending_; i++)
			mix(pend_[i].relay), mix(pend_[i].left);
		for (int i = 0; i < volumes_; i++)
			if (volume_[i].mind.rest_left > 0)
				mix(i), mix(volume_[i].mind.rest_left);
	}

	// A script's function: potatoc_entity.gd's.
	int32_t call(const char * name, const scripts::argument & a, const scripts::argument & b) {
		char num[12];
		auto is = [&](const char * f) { return strcmp(name, f) == 0; };
		auto to_all = [&](how type) {
			const char * target = a.words(num);
			fire(target, static_cast<int>(strlen(target)), nobody, type);
		};
		if (is("Trigger"))
			to_all(toggle);
		else if (is("TurnOn"))
			to_all(on);
		else if (is("TurnOff"))
			to_all(off);
		else if (is("Say"))
			world->say(a.words(num), nobody);
		else if (is("PlaySound"))
			world->sound(a.words(num), nullptr);
		else if (is("APTeam"))
			return user_ == nobody ? 0 : visitors_[user_].side;
		else if (is("APClass"))
			return user_ == nobody ? 0 : visitors_[user_].element;
		else if (is("MaxPlayers"))
			return count_;
		else if (is("Random"))
			return world->roll(a.whole(), b.whole());
		else if (is("RespawnPlayer"))
			world->respawn_all();
		else if (is("RemovePlants"))
			world->remove_plants();
		else if (is("GivePoints") && user_ != nobody)
			world->score(user_, a.whole());
		else if (is("GiveTeamPoints") && a.whole() > 0 && a.whole() < 5)
			goals->score[a.whole()] += b.whole();
		else if (is("RemSG") || is("ResSG"))
			spawns->set_group(a.whole(), is("ResSG"));
		else if (is("Activate"))
			goals->tell(a.whole(), goal_rules::ACTIVATE, user_);
		else if (is("Remove"))
			goals->tell(a.whole(), goal_rules::REMOVE, user_);
		else if (is("Restore"))
			goals->tell(a.whole(), goal_rules::RESTORE, user_);
		else if (is("IsActive"))
			return goals->state_of(a.whole()) == goal_rules::ACTIVE;
		else if (is("IsInactive"))
			return goals->state_of(a.whole()) == goal_rules::INACTIVE;
		else if (is("IsRemoved"))
			return goals->state_of(a.whole()) == goal_rules::REMOVED;
		return 0;
	}

private:
	enum kind : uint8_t { a_door, a_wall, a_goal, a_hurt, a_volume, a_relay, a_script, a_comet, a_sound, some_words, a_spawn, a_train };
	struct named {
		const map::entity * is;
		uint16_t hash; // of its targetname
		kind what;
		uint8_t at; // among its kind
	};
	struct volume {
		all * world;
		const map::entity * is;
		uint8_t number; // triggers.h's
		int8_t by;
		::touch::rules<volume> mind;

		void work(int who, int side) {
			by = static_cast<int8_t>(who);
			mind.work(side);
		}
		// What touch.gd asks for.
		void fire() {
			world->fire(is->get("target"), by);
			// What the map tells the team whose ground this is.
			if (const char * said = is->get("netname_owners_team_broadcast"); *said)
				for (int i = 0; i < world->count_; i++)
					if (world->visitors_[i].side == is->number("owned_by"))
						world->visitors_[i].told = said, world->visitors_[i].told_of = by;
		}
	};
	struct relay {
		all * world;
		const map::entity * is;
		int8_t by;
		bool several; // a multi_manager, not a relay
		::relay::rules<relay> mind;

		template <class Tell> void by_whom(int who, Tell tell) {
			const int8_t before = by;
			by = static_cast<int8_t>(who);
			tell(*this);
			by = before;
		}
		// What relay.gd asks for.
		int32_t outputs() {
			if (!several)
				return 1;
			int n = 0;
			for (int i = 0; i < is->num_keys; i++)
				n += fires(key(i));
			return n;
		}
		int32_t delay_of(int32_t output) { return several ? is->thousandths(key(place(output))) : is->thousandths("delay"); }
		void fire(int32_t output) {
			if (!several) {
				world->fire(is->get("target"), by);
				return;
			}
			const char * name = key(place(output));
			const int n = static_cast<int>(strcspn(name, "#")); // "door#1" is the door again, "door#off" turns it off
			world->fire(name, n, by, strcmp(name + n, "#off") == 0 ? off : strcmp(name + n, "#on") == 0 ? on : toggle);
		}
		void fire_later(int32_t output, int32_t left) {
			if (world->pending_ == max_pending) {
				world->left_out_++;
				return;
			}
			world->pend_[world->pending_++] = { left, static_cast<uint8_t>(this - world->relay_), static_cast<uint8_t>(output), by };
		}

		// A multi_manager's keys are what it fires, but for these (multi_manager.gd's RESERVED_KEYS, map_world.gd's).
		static bool fires(const char * k) {
			static constexpr const char * kept[] = { "classname", "targetname", "origin", "angles", "angle", "spawnflags", "model", "target",
				"team_no", "playerclass", "goal_no", "goal_group", "goal_state", "items_allowed", "maxammo_shells", "maxammo_nails",
				"maxammo_rockets", "maxammo_cells" };
			for (const char * other : kept)
				if (strcmp(k, other) == 0)
					return false;
			return true;
		}
		const char * key(int i) const { return is->key(i); }
		// The key of the output-th soonest.
		int place(int output) const {
			for (int i = 0; i < is->num_keys; i++) {
				if (!fires(key(i)))
					continue;
				const int32_t mine = is->thousandths(key(i));
				int sooner = 0;
				for (int k = 0; k < is->num_keys; k++)
					if (k != i && fires(key(k))) {
						const int32_t theirs = is->thousandths(key(k));
						sooner += theirs < mine || (theirs == mine && k < i);
					}
				if (sooner == output)
					return i;
			}
			return 0;
		}
	};
	struct pending {
		int32_t left;
		uint8_t relay, output;
		int8_t by;
	};

	named name_[max_named] {};
	volume volume_[max_volumes] {};
	relay relay_[max_relays] {};
	pending pend_[max_pending] {}; // set off, their time not come, the longest waiting first
	scripts::runner<all> script_;
	visitor * visitors_ = nullptr; // this tick's
	int count_ = 0;
	int named_ = 0, volumes_ = 0, relays_ = 0, pending_ = 0, scripts_ = 0, left_out_ = 0, deep_ = 0;
	int user_ = nobody; // who set off the script that is running
	uint32_t fired_ = 0;
	bool began_ = false;

	void fire(const char * name, int by) { fire(name, static_cast<int>(strlen(name)), by, toggle); }
	static uint16_t hash_of(const char * s, int n) {
		uint32_t h = 2166136261u;
		for (int i = 0; i < n; i++)
			h = (h ^ static_cast<uint8_t>(s[i])) * 16777619u;
		return static_cast<uint16_t>(h ^ h >> 16);
	}

	void add(const map::entity & e) {
		int at = 0;
		kind what;
		if (e.is("trigger_multiple") || e.is("trigger_once")) {
			const int number = triggers::number_of(&e);
			if (number < 0) // it is no piece of the map; or there was no room, which triggers.h says
				return;
			if (volumes_ == max_volumes) {
				left_out_++;
				return;
			}
			volume & v = volume_[at = volumes_++];
			v = volume {};
			v.world = this;
			v.is = &e;
			v.number = static_cast<uint8_t>(number);
			v.mind.body = &v;
			v.mind.team_no = e.number("team_no");
			v.mind.set_wait(e.thousandths("wait"));
			v.mind.once = e.is("trigger_once");
			what = a_volume;
		} else if (e.is("trigger_relay") || e.is("trigger_auto") || e.is("multi_manager")) {
			if (relays_ == max_relays) {
				left_out_++;
				return;
			}
			relay & r = relay_[at = relays_++];
			r = relay {};
			r.world = this;
			r.is = &e;
			r.by = nobody;
			r.several = e.is("multi_manager");
			r.mind.body = &r;
			r.mind.threaded = !r.several || (e.number("spawnflags") & 1);
			what = a_relay;
		} else if (e.is("potatoc")) {
			script_.declare(e);
			scripts_++;
			what = a_script;
		} else if (e.is("trigger_comet")) {
			what = a_comet;
		} else if (e.is("ambient_generic")) {
			if (!(e.number("spawnflags") & (16 | 32))) // one that sounds from the start, which here none does
				return;
			what = a_sound;
		} else if (e.is("game_text")) {
			what = some_words;
		} else if ((at = doors->index_of(&e)) >= 0) {
			what = a_door;
		} else if ((at = trains->index_of(&e)) >= 0) {
			what = a_train;
		} else if ((at = goals->index_of(&e)) >= 0) {
			what = a_goal;
		} else if ((at = hurts->index_of(&e)) >= 0) {
			what = a_hurt;
		} else if ((at = spawns->index_of(&e)) >= 0) {
			what = a_spawn;
		} else if (e.is("func_wall_toggle") && brushes::of_entity(&e)) {
			at = static_cast<int>(brushes::of_entity(&e) - brushes::now.list);
			what = a_wall;
		} else {
			return;
		}
		const char * name = e.get("targetname");
		if (!*name)
			return;
		if (named_ == max_named) {
			left_out_++;
			return;
		}
		name_[named_++] = { &e, hash_of(name, static_cast<int>(strlen(name))), what, static_cast<uint8_t>(at) };
	}

	void set_off(const named & t, int by, how type) {
		const int side = by == nobody ? ::door::ANY_SIDE : visitors_[by].side; // of what no team gate stops (Teams.side_at_gate)
		switch (t.what) {
		case a_door:
			doors->trigger(t.at, side);
			break;
		case a_wall: {
			brushes::one & b = brushes::now.list[t.at];
			brushes::show(b, type == toggle ? !b.shown : type == on);
			break;
		}
		case a_train:
			trains->trigger(t.at, type);
			break;
		case a_goal:
			goals->trigger(t.at, by);
			break;
		case a_hurt:
			hurts->toggle(t.at);
			break;
		case a_volume:
			volume_[t.at].work(by, side);
			break;
		case a_relay:
			relay_[t.at].by_whom(by, [](relay & r) { r.mind.set_off(); });
			break;
		case a_script: {
			const int before = user_;
			user_ = by;
			script_.run(*t.is);
			user_ = before;
			break;
		}
		case a_comet:
			if (by != nobody)
				world->comet(by);
			break;
		case a_sound:
			world->sound(t.is->get("message"), t.is->number("spawnflags") & 1 ? nullptr : t.is->pos);
			break;
		case some_words:
			world->say(t.is->get("message"), nobody);
			fire(t.is->get("target"), nobody);
			break;
		case a_spawn:
			spawns->turn(t.at, type == toggle ? !spawns->active(t.at) : type == on);
			break;
		}
	}
};

// visitor.h's: how the map's other things set theirs off.
inline void fire(const char * target, int by) {
	if (all::now() && *target)
		all::now()->fire(target, static_cast<int>(strlen(target)), by, toggle);
}

} // namespace chains
