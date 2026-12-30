// A thornplant, in the arena: what thornplant.h says it does.
#pragma once
#include "arena.h"

namespace ww {

inline void thorns::add(walk_player::sim_t & sim) {
	body = box_of(sim, plants::SIZE, plants::HEIGHT);
	stand();
}
inline void thorns::clear(arena * in) {
	const solid was = body;
	*this = thorns {};
	body = was;
	world = in;
	hands.body = mind.body = health.body = this;
	stand();
}
inline void thorns::stand() {
	put_box(body, there ? foot : nullptr, plants::HEIGHT);
}
inline void thorns::from(int32_t at[3]) const {
	memcpy(at, foot, sizeof foot);
	at[1] += units(plants::FROM);
}
inline bool thorns::plant() {
	if (!root())
		return false;
	mind = plants {};
	mind.body = this;
	health.begin(mind.whole());
	health.regen_amount = plants::MENDS;
	health.regen_interval = plants::MENDS_EVERY;
	yaw = world->luck(0, 1023);
	shows_ms = pricks_in = 0;
	stand();
	platform::play_voice("beanstalk_grow");
	return true;
}
inline void thorns::grow() {
	health.max_health = health.health = mind.whole();
	shows_ms = 0;
}
inline int32_t thorns::how_far() {
	const wizard & by = world->who(you);
	const int32_t feet[3] = { by.pos[0], by.pos[1] - mover::body_feet, by.pos[2] };
	return space::thousandths(space::distance(feet, foot, false));
}
inline int32_t thorns::facing() {
	const wizard & by = world->who(you);
	const int32_t feet[3] = { by.pos[0], by.pos[1] - mover::body_feet, by.pos[2] };
	int32_t dir[3];
	by.look(dir);
	return cosine(feet, dir, foot);
}
inline int32_t thorns::tend(real cost) { return mind.tend(cost, world->who(you).mana); }
inline bool thorns::find(real within) {
	const wizard & w = world->who(bot);
	int32_t at[3];
	from(at);
	return !w.dead && space::distance(at, w.pos, false) < units(within) && world->open(at, w);
}
inline void thorns::shoot(real harm, real speed, bool spits) {
	wizard & w = world->who(bot);
	int32_t at[3], dir[3] {};
	from(at);
	const int64_t far = way_to(at, w.pos, dir);
	yaw = yaw_of(dir[0], dir[2]);
	shows_ms = 0;
	platform::play_voice("thornshoot");
	world->show_shot(at, w.pos, dart::thorn);
	world->hurt(w, harm, world->who(you));
	if (speed > 0 && far && !w.dead)
		world->launch(w, dir, (1 << 14) * plants::LIFT / 1000, speed);
	if (spits)
		world->spit(at, dir);
}
inline void thorns::think(real ms) {
	if (!there)
		return;
	if (ride())
		stand();
	health.think(ms);
	shows_ms += ms;
	if (mind.growing && shows_ms >= plants::GROWS_FOR)
		mind.grown();
	if (mind.shooting && shows_ms >= plants::SHOOTS_FOR)
		mind.shot();
	mind.think(ms);
	pricks_in = pricks_in > ms ? pricks_in - ms : 0;
	wizard & w = world->who(bot);
	const int32_t wide = units(plants::TOUCH_WIDE) / 2 + 16 * unit, up = w.pos[1] - foot[1];
	if (!pricks_in && !w.dead && abs(w.pos[0] - foot[0]) <= wide && abs(w.pos[2] - foot[2]) <= wide && up >= -mover::body_feet && up <= units(plants::TOUCH_HIGH) + mover::body_feet) {
		pricks_in = plants::TOUCH_EVERY;
		world->hurt(w, mind.prick(), world->who(you));
	}
}
inline void thorns::fall(const char * said) {
	if (!there)
		return;
	end(said);
	stand();
	if (said)
		platform::play_voice("beanstalk_grow");
}

} // namespace ww
