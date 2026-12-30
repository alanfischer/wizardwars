// The map's trains, its func_trains, along their path_corners. When one sets off, for where, how fast and how long it
// waits is the game's own GDScript, src/shared/train.gd, as the C++ lite-godot's gdsub.py makes of it
// (train_gen.h). This is its body, as src/entities/func_train.gd is in Godot: it slides the engine's brush entity, with
// whoever stands on it (pushers.h).
//
// Left out: its sounds. No map here gives a train any.
#pragma once
#include <stdint.h>
#include <string.h>

#include "brushes.h"
#include "map.h"
#include "space.h"
#include "train_gen.h"
#include "visitor.h"

namespace trains {

class all {
public:
	static constexpr int max = 8, max_corners = 40;

	// The map's, as it begins: brushes::find has been asked.
	void find(const uint8_t * map) {
		count_ = corners_ = left_out_ = 0;
		began_ = false;
		int n;
		const map::entity * e = map::entities(map, n);
		for (int i = 0; i < n; i++) {
			if (!e[i].is("path_corner"))
				continue;
			if (corners_ == max_corners) {
				left_out_++;
				continue;
			}
			corner_[corners_++] = { &e[i], false };
		}
		for (int i = 0; i < brushes::now.count; i++) {
			brushes::one & b = brushes::now.list[i];
			if (!b.is->is("func_train"))
				continue;
			if (count_ == max) {
				left_out_++;
				continue;
			}
			const map::entity & is = *b.is;
			const int32_t flags = is.number("spawnflags");
			b.solid = !(flags & ::train::SF_TRAIN_PASSABLE);
			train & t = train_[count_++];
			t = train {};
			t.world = this;
			t.b = &b;
			t.mind.body = &t;
			t.mind.speed = is.number("speed", 100) * mm_a_unit;
			t.mind.crush = is.thousandths("dmg", 2000);
			t.mind.holding = flags & ::train::SF_TRAIN_WAIT_RETRIGGER || (*is.get("targetname") && !(flags & ::train::SF_TRAIN_START_ON));
			t.mind.begin(named(is.get("target")));
		}
	}

	// ms on, and who that moves.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		if (!began_) { // once all there is to fire is there
			began_ = true;
			for (int i = 0; i < count_; i++)
				train_[i].mind.start();
		}
		for (int i = 0; i < count_; i++) {
			train & t = train_[i];
			t.mind.think(ms);
			if (!t.mind.rolling)
				continue;
			const int32_t was = t.gone_ms;
			t.gone_ms = was + ms < t.far_ms ? was + ms : t.far_ms;
			int32_t off[3];
			for (int k = 0; k < 3; k++)
				off[k] = t.from[k] + space::part(t.to[k] - t.from[k], t.gone_ms, t.far_ms);
			if (slid(t, off, t.gone_ms, was, visitors) && t.gone_ms == t.far_ms)
				t.mind.arrive(true);
		}
	}

	void trigger(int i, chains::how how) { train_[i].mind.set_off(how); }
	int count() const { return count_; }
	const brushes::one & at(int i) const { return *train_[i].b; }
	int index_of(const map::entity * e) const {
		for (int i = 0; i < count_; i++)
			if (train_[i].b->is == e)
				return i;
		return -1;
	}
	bool rolling(int i) const { return train_[i].mind.rolling; }
	int left_out() const { return left_out_; }

private:
	static constexpr int32_t mm_a_unit = 25; // 40 units to the metre
	struct corner {
		const map::entity * is;
		bool spent; // one that fires once has
	};
	struct train : slider {
		all * world;
		int32_t from[3], to[3]; // the leg it is on: Q16 map units from where the map has it
		int32_t gone_ms, far_ms; // how much of it, of how long
		::train::rules<train> mind;

		const map::entity & at(int32_t c) const { return *world->corner_[c].is; }
		// Its middle goes to the corner.
		void there(int32_t c, int32_t off[3]) const {
			int32_t middle[3];
			middle_of(b->shape->mins, b->shape->maxs, middle);
			for (int k = 0; k < 3; k++)
				off[k] = at(c).pos[k] - middle[k];
		}
		// What train.gd asks for.
		int32_t after(int32_t c) { return c < 0 ? -1 : world->named(at(c).get("target")); }
		int32_t speed_from(int32_t c) { return at(c).number("speed") * mm_a_unit; }
		int32_t wait_at(int32_t c) { return at(c).thousandths("wait"); }
		bool holds_at(int32_t c) { return at(c).number("spawnflags") & ::train::SF_CORNER_WAIT_RETRIGGER; }
		bool teleports_to(int32_t c) { return at(c).number("spawnflags") & ::train::SF_CORNER_TELEPORT; }
		void put(int32_t c) {
			int32_t off[3];
			there(c, off);
			brushes::put(*b, off);
		}
		void slide_to(int32_t c, int32_t speed) {
			for (int k = 0; k < 3; k++)
				from[k] = b->at[k] - b->is->pos[k];
			there(c, to);
			const int64_t far = space::distance(from, to, false), a_second = int64_t(speed) * (65536 / mm_a_unit);
			gone_ms = 0;
			far_ms = a_second > 0 ? static_cast<int32_t>(far * 1000 / a_second) : 0;
			far_ms = far_ms < 1 ? 1 : far_ms;
		}
		void halt() {}
		void settle() {}
		void reached(int32_t c) {
			corner & here = world->corner_[c];
			if (here.spent)
				return;
			here.spent = at(c).number("spawnflags") & ::train::SF_CORNER_FIRE_ONCE;
			chains::fire(at(c).get("message"), nobody);
		}
	};
	int named(const char * name) const {
		for (int i = 0; *name && i < corners_; i++)
			if (strcmp(corner_[i].is->get("targetname"), name) == 0)
				return i;
		return -1;
	}

	train train_[max] {};
	corner corner_[max_corners] {};
	int count_ = 0, corners_ = 0, left_out_ = 0;
	bool began_ = false;
};

} // namespace trains
