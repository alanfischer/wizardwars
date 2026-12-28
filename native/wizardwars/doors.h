// The map's sliding doors, its func_doors. When one opens, waits, shuts and turns back is the game's own
// GDScript, src/brains/door_brain.gd, as the C++ lite-godot's gdsub.py makes of it (door_gen.h). This is its
// body, as src/entities/func_door_base.gd is in Godot: it finds who is at the door, and moves the
// engine's brush entity (brushes.h), which is drawn and walked into where it is.
//
// Left out: doors a trigger opens (the map's scripts aren't run) or the use key does; those stay shut.
#pragma once
#include <stdint.h>
#include <string.h>

#include "brushes.h"
#include "door_gen.h"
#include "map.h"
#include "mover.h"
#include "platform.h"
#include "space.h"
#include "visitor.h"

namespace doors {

using space::metre;

class all {
public:
	static constexpr int max = 24;

	// The map's, as it begins: brushes::find has been asked.
	void find() {
		count_ = 0;
		for (int i = 0; i < brushes::now.count && count_ < max; i++) {
			brushes::one & b = brushes::now.list[i];
			const map::entity & e = *b.is;
			if (!e.is("func_door"))
				continue;
			door & d = door_[count_++];
			d = door {};
			d.b = &b;
			d.mind.body = &d;
			d.start_open = e.number("spawnflags") & 1;
			d.mind.use_only = e.number("spawnflags") & 256;
			d.mind.no_auto_return = e.number("spawnflags") & 32;
			d.mind.named = *e.get("targetname");
			d.mind.team_no = e.number("team_no");
			d.mind.wait = e.thousandths("wait", 3000);
			d.mind.damage = e.thousandths("dmg");
			int32_t way[3] = {}; // Q14
			const int32_t angle = e.number("angle");
			if (angle == -1 || angle == -2) {
				way[1] = angle == -1 ? 1 << 14 : -(1 << 14);
			} else {
				way[0] = space::way_x(e.yaw);
				way[2] = space::way_z(e.yaw);
			}
			int32_t far = -e.number("lip") * 65536; // how far it goes: its size that way, less its lip
			for (int k = 0; k < 3; k++)
				far += space::mul((b.shape->maxs[k] - b.shape->mins[k]) * 65536, way[k] < 0 ? -way[k] : way[k]);
			far = far < 0 ? 0 : far;
			for (int k = 0; k < 3; k++)
				d.open[k] = space::mul(far, way[k]);
			const int32_t speed = e.number("speed", 100);
			d.far_ms = speed > 0 ? static_cast<int32_t>(int64_t(far) * 1000 / (int64_t(speed) << 16)) : 0;
			if (d.far_ms < 1)
				d.far_ms = 1;
			if (d.start_open)
				put(d, 0);
		}
	}

	// ms of the world's time, visitors the wizards that could open one or stand in its way.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		for (int i = 0; i < count_; i++) {
			door & d = door_[i];
			uint8_t at = 0;
			for (int c = 0; c < N; c++)
				if (visitors[c].team && near(visitors[c].pos, d.b->mins, d.b->maxs, metre / 2)) // TOUCH_MARGIN
					at |= static_cast<uint8_t>(1 << c);
			if (d.mind.opens_on_touch())
				for (int c = 0; c < N; c++)
					if ((at & ~d.at_it) >> c & 1 && d.mind.lets_in(visitors[c].team)) // as it comes up to it, as Area3D says
						d.mind.work();
			d.at_it = at;
			d.mind.think(ms);
			if (!d.moving())
				continue;
			const int32_t was = d.at_ms;
			const int32_t to = d.mind.state == ::door::State::GOING_UP ? was + ms : was - ms;
			put(d, to < 0 ? 0 : to > d.far_ms ? d.far_ms : to);
			d.in_way = nullptr;
			for (visitor & c : visitors) // over a unit into it: beside it isn't in its way
				if (c.team && near(c.pos, d.b->mins, d.b->maxs, -(1 << 16)))
					d.in_way = &c;
			if (d.in_way) {
				put(d, was);
				d.mind.blocked();
				d.in_way = nullptr;
			} else if (to >= d.far_ms) {
				d.mind.hit_top();
			} else if (to <= 0) {
				d.mind.hit_bottom();
			}
		}
	}

	// Which began to open or shut since the last asking near to pos, for its sound: its "movesnd", 0 for none.
	int heard(const int32_t pos[3]) {
		int sound = 0;
		for (int i = 0; i < count_; i++) {
			door & d = door_[i];
			if (d.set_off) {
				d.set_off = false;
				const map::brush & s = *d.b->shape;
				const int32_t middle[3] = { (s.mins[0] + s.maxs[0]) << 15, (s.mins[1] + s.maxs[1]) << 15, (s.mins[2] + s.maxs[2]) << 15 };
				if (space::distance(pos, middle, false) < 12 * metre)
					sound = d.b->is->number("movesnd");
			}
		}
		return sound;
	}

	int count() const { return count_; }
	const brushes::one & at(int i) const { return *door_[i].b; }
	int team(int i) const { return door_[i].mind.team_no; } // whom it opens to, 0 anyone
	// How far door i has opened, thousandths.
	int32_t opened(int i) const { return door_[i].at_ms * 1000 / door_[i].far_ms; }

private:
	struct door;
	using brain = ::door::DoorBrain<::door::host<door>>;
	struct door {
		brushes::one * b;
		int32_t open[3]; // how far it goes, Q16 map units
		int32_t far_ms, at_ms; // how long that takes, and how much of it it has gone
		visitor * in_way; // who is, while its brain is told
		uint8_t at_it; // the visitors at it, a bit each
		bool start_open;
		bool set_off; // since last heard()
		brain mind;

		bool moving() const { return mind.state == ::door::State::GOING_UP || mind.state == ::door::State::GOING_DOWN; }
		// The brain's (door_brain_host.gd).
		void rise() { set_off = true; }
		void fall() { set_off = true; }
		void at_top() {}
		void at_bottom() {}
		void hurt_blocker(int32_t damage) {
			if (in_way)
				in_way->hurt += damage;
		}
		void reverse_gang() {} // one with a targetname never moves here
	};
	door door_[max] {};
	int count_ = 0;

	static void put(door & d, int32_t at_ms) {
		d.at_ms = at_ms;
		const int32_t gone = d.start_open ? d.far_ms - at_ms : at_ms;
		int32_t off[3];
		for (int k = 0; k < 3; k++)
			off[k] = static_cast<int32_t>(int64_t(d.open[k]) * gone / d.far_ms);
		brushes::move(*d.b, off);
	}

	// Whether a wizard's box at pos comes within margin of a box of whole units.
	static bool near(const int32_t pos[3], const int16_t mins[3], const int16_t maxs[3], int32_t margin) {
		for (int k = 0; k < 3; k++) {
			const int32_t half = (k == 1 ? mover::body_feet : 16 << 16) + margin;
			if (pos[k] + half <= mins[k] * 65536 || pos[k] - half >= maxs[k] * 65536)
				return false;
		}
		return true;
	}
};

} // namespace doors
