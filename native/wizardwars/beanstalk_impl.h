// A beanstalk, in the arena: what beanstalk.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline void stalk::add(walk_player::sim_t & sim) {
	for (int k = 0; k < bodies; k++)
		body[k] = box_of(sim, rules::TRUNK, rules::SEGMENT << k);
	stack();
}
// As new, but for its bodies: those stay in the simulator, out of the way.
inline void stalk::clear(arena * in) {
	static_cast<plant_root &>(*this) = plant_root {};
	tall = 0; // its parts begin as they grow
	hands = rules {};
	world = in;
	hands.body = this;
	stack();
}
inline void stalk::stack() {
	int32_t at[3] = { foot[0], foot[1], foot[2] };
	for (int k = 0; k < bodies; k++) {
		const int32_t high = rules::SEGMENT << k;
		const bool in = there && tall >> k & 1;
		put_box(body[k], in ? at : nullptr, high);
		if (in)
			at[1] += units(high);
	}
	ladders::pole & p = walk::pole();
	memcpy(p.foot, foot, sizeof foot);
	p.tall = there ? units(tall * rules::SEGMENT - rules::SEGMENT / 10) : 0; // a little short of the top, to stand on (beanstalk.gd)
	p.reach = units(rules::REACH) / 2;
}
inline bool stalk::plant() {
	if (!root())
		return false;
	tall = 0;
	grow();
	platform::play_voice("beanstalk_grow");
	return true;
}
inline void stalk::grow() {
	if (tall == most)
		return;
	vitals::rules<stalk> & p = parts[tall++];
	p.body = this;
	p.begin(rules::HEALTH);
	p.regen_amount = rules::MENDS;
	p.regen_interval = rules::MENDS_EVERY;
	stack();
}
inline void stalk::stand_still(bool still) { world->who(you).still = still; }
inline bool stalk::roof_within(real height) {
	const int32_t from[3] = { foot[0], foot[1] + units(tall * rules::SEGMENT), foot[2] };
	int32_t to[3] = { from[0], from[1] + units(height), from[2] };
	return mover::probe_level(*walk::world(), from, to);
}
inline void stalk::think(real ms) {
	if (ride())
		stack();
	for (int i = 0; there && i < tall; i++)
		parts[i].think(ms);
}
inline int32_t stalk::weakest() const {
	int32_t least = rules::HEALTH;
	for (int i = 0; i < tall; i++)
		least = parts[i].health < least ? parts[i].health : least;
	return least;
}
inline void stalk::fall(const char * said) {
	if (!there)
		return;
	end(said);
	stack();
}

} // namespace ww
