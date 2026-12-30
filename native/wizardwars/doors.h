// The map's sliding doors and its buttons, its func_doors and func_buttons. When one opens, waits, shuts and
// turns back is the game's own GDScript, src/shared/door.gd, as the C++ lite-godot's gdsub.py makes of it
// (door_gen.h). This is its body, as src/entities/func_door_base.gd is in Godot: it finds who is at the door,
// and moves the engine's brush entity (brushes.h), which is drawn and walked into where it is.
//
// Left out: a button's other pictures, and one that is shot.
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
		count_ = left_out_ = 0;
		for (int i = 0; i < brushes::now.count; i++) {
			brushes::one & b = brushes::now.list[i];
			const map::entity & e = *b.is;
			const bool button = e.is("func_button"); // its flags are its own
			if (!button && !e.is("func_door"))
				continue;
			if (count_ == max) {
				left_out_++;
				continue;
			}
			door & d = door_[count_++];
			d = door {};
			d.world = this;
			d.b = &b;
			d.mind.body = &d;
			const int32_t flags = e.number("spawnflags");
			d.start_open = !button && flags & ::door::SF_START_OPEN;
			d.mind.use_only = flags & ::door::SF_USE_ONLY;
			d.mind.no_auto_return = flags & ::door::SF_NO_AUTO_RETURN;
			d.mind.always_returns = button;
			d.mind.named = *e.get("targetname");
			d.mind.team_no = e.number("team_no");
			d.mind.wait = e.thousandths("wait", button ? 1000 : 3000);
			d.mind.damage = e.thousandths("dmg");
			d.touched = button ? flags & ::door::SF_USE_ONLY : d.mind.opens_on_touch();
			d.usable = button ? !e.number("health") : d.mind.use_only;
			int32_t way[3] = {}; // Q14
			const int32_t angle = e.number("angle"), pitch = e.number("angles"); // its first number, down
			if (angle == -1 || angle == -2) {
				way[1] = angle == -1 ? 1 << 14 : -(1 << 14);
			} else {
				space::way(e.yaw, -(pitch * 1024 / 360), way);
			}
			int32_t far = -e.number("lip", button ? 4 : 0) * 65536; // how far it goes: its size that way, less its lip
			for (int k = 0; k < 3; k++)
				far += space::mul((b.shape->maxs[k] - b.shape->mins[k]) * 65536, way[k] < 0 ? -way[k] : way[k]);
			far = far < 0 || (button && flags & 1) ? 0 : far; // one that doesn't move
			for (int k = 0; k < 3; k++)
				d.open[k] = space::mul(far, way[k]);
			const int32_t speed = e.number("speed", button ? 40 : 100);
			d.far_ms = speed > 0 ? static_cast<int32_t>(int64_t(far) * 1000 / (int64_t(speed) << 16)) : 0;
			if (d.far_ms < 1)
				d.far_ms = 1;
			if (d.start_open) {
				int32_t off[3];
				d.where(off);
				brushes::put(b, off);
			}
		}
	}

	// ms of the world's time, visitors the wizards that could open one or stand in its way.
	template <int N> void tick(int32_t ms, visitor (&visitors)[N]) {
		static_assert(N <= max_visitors);
		for (int i = 0; i < count_; i++) {
			door & d = door_[i];
			uint8_t at = 0;
			for (int c = 0; c < N; c++)
				if (visitors[c].team && reach(visitors[c].pos, metre / 2 - 1).touches(d.b->mins, d.b->maxs)) // TOUCH_MARGIN, and not just touching
					at |= static_cast<uint8_t>(1 << c);
			if (d.touched)
				for (int c = 0; c < N; c++)
					if ((at & ~d.at_it) >> c & 1 && d.mind.lets_in(visitors[c].team)) // as it comes up to it, as Area3D says
						d.mind.work();
			d.at_it = at;
			d.mind.think(ms);
			if (!d.moving())
				continue;
			const int32_t was = d.at_ms;
			const int32_t to = d.mind.state == ::door::State::GOING_UP ? was + ms : was - ms;
			d.at_ms = to < 0 ? 0 : to > d.far_ms ? d.far_ms : to;
			int32_t off[3];
			d.where(off);
			if (!slid(d, off, d.at_ms, was, visitors)) // a lift takes who stands on it along
				continue;
			if (to >= d.far_ms)
				d.mind.hit_top();
			else if (to <= 0)
				d.mind.hit_bottom();
		}
	}

	// Which began to open or shut since the last asking near to pos, for its sound: its "movesnd", 0 for none.
	int heard(const int32_t pos[3]) {
		int sound = 0;
		for (int i = 0; i < count_; i++) {
			door & d = door_[i];
			if (d.set_off) {
				d.set_off = false;
				if (d.mind.always_returns)
					continue;
				int32_t middle[3];
				middle_of(d.b->shape->mins, d.b->shape->maxs, middle);
				if (space::distance(pos, middle, false) < 12 * metre)
					sound = d.b->is->number("movesnd");
			}
		}
		return sound;
	}

	// Door i, triggered by someone of side, -1 for what no team gate stops.
	void trigger(int i, int side) {
		door & d = door_[i];
		if (d.mind.lets_in(side))
			d.mind.toggle(!d.touched && !d.usable && !d.mind.always_returns); // func_door_base.gd's _is_scripted_mover
	}
	// Someone of side presses use at pos, on what they look at there: whether there is something to work.
	bool use(const int32_t pos[3], int side) {
		constexpr int32_t by = 2 << 16;
		for (int i = 0; i < count_; i++) {
			const brushes::one & b = *door_[i].b;
			bool at = door_[i].usable && b.solid;
			for (int k = 0; k < 3; k++)
				at = at && pos[k] >= b.mins[k] * 65536 - by && pos[k] <= b.maxs[k] * 65536 + by;
			if (at) {
				trigger(i, side);
				return true;
			}
		}
		return false;
	}
	bool usable(int i) const { return door_[i].usable; }
	bool touched(int i) const { return door_[i].touched && !door_[i].mind.always_returns; } // a door that whoever walks up to it opens
	int index_of(const map::entity * e) const {
		for (int i = 0; i < count_; i++)
			if (door_[i].b->is == e)
				return i;
		return -1;
	}

	int count() const { return count_; }
	int left_out() const { return left_out_; } // there was no room for
	const brushes::one & at(int i) const { return *door_[i].b; }
	int team(int i) const { return door_[i].mind.team_no; } // whom it opens to, 0 anyone
	// How far door i has opened, thousandths.
	int32_t opened(int i) const { return door_[i].at_ms * 1000 / door_[i].far_ms; }

private:
	struct door;
	using rules = ::door::rules<door>;
	struct door : slider {
		all * world;
		int32_t open[3]; // how far it goes, Q16 map units
		int32_t far_ms, at_ms; // how long that takes, and how much of it it has gone
		uint8_t at_it; // the visitors at it, a bit each
		bool start_open;
		bool touched, usable; // walking up to it works it; the use key does
		bool set_off; // since last heard()
		rules mind;

		// Where at_ms has it, from where the map does.
		void where(int32_t off[3]) const {
			const int32_t gone = start_open ? far_ms - at_ms : at_ms;
			for (int k = 0; k < 3; k++)
				off[k] = space::part(open[k], gone, far_ms);
		}
		bool moving() const { return mind.state == ::door::State::GOING_UP || mind.state == ::door::State::GOING_DOWN; }
		// What door.gd asks for.
		void rise() { set_off = true; }
		void fall() { set_off = true; }
		void at_top() { chains::fire(b->is->get("target"), nobody); }
		void at_bottom() {}
		void reverse_gang() {
			const char * name = b->is->get("targetname");
			for (int i = 0; *name && i < world->count_; i++) {
				door & d = world->door_[i];
				if (&d != this && !d.mind.always_returns && d.mind.wait >= 0 && strcmp(d.b->is->get("targetname"), name) == 0)
					d.mind.reverse();
			}
		}
	};
	door door_[max] {};
	int count_ = 0, left_out_ = 0;
};

} // namespace doors
