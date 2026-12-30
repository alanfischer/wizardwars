// The map's trigger_hurts: the bottom of ww_chasm's chasm, the doors of ww_wstland4's bases. Whom each hurts,
// and when again, is the game's own GDScript, src/shared/hurt.gd, as the C++ lite-godot's gdsub.py makes
// of it (hurt_gen.h). This is its body, as trigger_hurt.gd is in Godot.
#pragma once
#include <stdint.h>

#include "hurt_gen.h"
#include "map.h"
#include "visitor.h"

namespace hurts {

struct one {
	const map::entity * is; // null: free
	int32_t damage; // thousandths; below 0 it heals
	uint8_t was_in; // the visitors in it, a bit each
	uint8_t who[max_visitors]; // those the script asks after, by its numbers
	int num;
	visitor * visitors; // this tick's
	::hurt::rules<one> mind;

	// What hurt.gd asks for.
	int32_t inside() { return num; }
	bool alive(int32_t) { return true; } // the dead aren't there at all
	int32_t side(int32_t i) { return visitors[who[i]].team; }
	bool harm(int32_t i, bool) {
		visitor & v = visitors[who[i]];
		(damage < 0 ? v.heal : v.hurt) += damage < 0 ? -damage : damage;
		v.burnt |= damage > 0 && is->number("damagetype") & 8; // DMG_BURN; the maps have no DMG_FREEZE (16)
		return true;
	}
	void fire() { chains::fire(is->get("target"), nobody); }
};

class all {
public:
	static constexpr int max = 200, max_busy = 8;

	void find(const uint8_t * map) {
		count_ = left_out_ = 0;
		for (one & h : busy_)
			h.is = nullptr;
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++) {
			if (!e[i].is("trigger_hurt") || !e[i].shape())
				continue;
			if (count_ == max) {
				left_out_++;
				continue;
			}
			set_on(count_, !(e[i].number("spawnflags") & ::hurt::SF_START_OFF));
			all_[count_++] = &e[i];
		}
	}

	// ms on, and what that does to the wizards. A map can have a hundred and more of them, a small flame each, so a
	// mind is only kept for those with someone in: one that nobody is in is as it was at the start.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		uint8_t here = 0;
		for (int c = 0; c < N; c++)
			here |= static_cast<uint8_t>((visitors[c].team != 0) << c);
		reach at[N];
		for (int c = 0; c < N; c++)
			at[c] = reach(visitors[c].pos);
		for (int i = 0; here && i < count_; i++) {
			const map::brush & b = *all_[i]->shape();
			for (int c = 0; c < N; c++)
				if (here >> c & 1 && at[c].touches(b) && !busy(i))
					take(i);
		}
		for (one & h : busy_) {
			if (!h.is)
				continue;
			h.visitors = visitors;
			uint8_t now_in = 0;
			for (int c = 0; c < N; c++)
				if (visitors[c].team && at[c].touches(*h.is->shape()))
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
			if (!now_in && !h.mind.occupied)
				h.is = nullptr;
		}
	}

	int count() const { return count_; }
	int left_out() const { return left_out_; }
	const map::entity & at(int i) const { return *all_[i]; }
	int index_of(const map::entity * e) const {
		for (int i = 0; i < count_; i++)
			if (all_[i] == e)
				return i;
		return -1;
	}
	void toggle(int i) {
		set_on(i, !on(i));
		if (one * h = busy(i))
			h->mind.toggle();
	}
	// Whether a wizard of team would be hurt at pos.
	bool harms(const int32_t pos[3], uint8_t team) const {
		const reach r(pos);
		for (int i = 0; i < count_; i++)
			if (r.touches(*all_[i]->shape()) && on(i) && damage_of(*all_[i]) > 0 && (!team_of(i) || team_of(i) == team))
				return true;
		return false;
	}
	int team_of(int i) const { return all_[i]->number("team_no"); }

private:
	const map::entity * all_[max] {};
	uint8_t on_[(max + 7) / 8] {};
	one busy_[max_busy] {};
	int count_ = 0, left_out_ = 0;

	static int32_t damage_of(const map::entity & e) { return e.thousandths("dmg", ::hurt::rules<one>::DEFAULT_DAMAGE); }
	bool on(int i) const { return on_[i >> 3] >> (i & 7) & 1; }
	void set_on(int i, bool now) { on_[i >> 3] = static_cast<uint8_t>((on_[i >> 3] & ~(1 << (i & 7))) | now << (i & 7)); }
	one * busy(int i) {
		for (one & h : busy_)
			if (h.is == all_[i])
				return &h;
		return nullptr;
	}
	void take(int i) {
		for (one & h : busy_) {
			if (h.is)
				continue;
			const map::entity & e = *all_[i];
			h = one {};
			h.is = &e;
			h.mind.body = &h;
			h.mind.on = on(i);
			h.damage = damage_of(e);
			h.mind.team_no = team_of(i);
			h.mind.set_delay(e.thousandths("delay", h.mind.DEFAULT_DELAY));
			return;
		}
		left_out_++;
	}
};

} // namespace hurts
