// Where a wizard starts, and starts again, as godot/systems/spawn_system.gd is in Godot; the map's own places are in spawns.h.
#pragma once
#include "arena.h"
#include "loop.h"
#include "mover.h"
#include "render.h"

namespace ww {

// Where a wizard may start: the map's sample cameras after its first, which are the eye heights of
// places a player can reach (convert.py's --waypoints, the game's own bots').
inline void arena::mark(int i, int32_t out[3]) {
	memcpy(out, renderer::get_camera(i).pos, 3 * sizeof *out);
	out[1] -= eye_height;
}

// Whether two places are a fair way apart for a match, 9 to 22 metres, on about the same level, and
// in sight of each other.
inline bool arena::facing(const int32_t a[3], const int32_t b[3]) {
	const int64_t d = space::distance(a, b, false), up = int64_t(a[1]) - b[1];
	return up < 3 * metre / 2 && up > -3 * metre / 2 && d >= 9 * metre && d <= 22 * metre && mover::clear_line(*walk::world(), a, b);
}

// The mark that faces the most others: the match starts there.
inline int arena::openest() {
	int best = 1, most = -1;
	for (int i = 1; i < marks(); i++) {
		int32_t a[3], b[3];
		mark(i, a);
		int n = 0;
		for (int k = 1; k < marks(); k++) {
			mark(k, b);
			n += k != i && facing(a, b);
		}
		if (n > most)
			most = n, best = i;
	}
	return best;
}

// You, on the mark you are on, toward the bot; as the map has it, in your base.
inline void arena::face_you() {
	if (bases())
		return;
	int32_t eye[3];
	player_.yaw8 = yaw_of(int64_t(rival_.pos[0]) - player_.pos[0], int64_t(rival_.pos[2]) - player_.pos[2]) << 8;
	player_.eye(eye);
	loop::place(eye, player_.yaw8 >> 8);
}

// Alive and whole: you at one of your team's spawn points, as the game has it. The bot on a mark facing you, any of
// those that do, or if none does at one of its own: it has no way across a map yet (the game's bots have
// waypoints), and on ww_wstland4 the bases are a hundred metres apart. On a map without bases, you are too.
inline void arena::spawn(wizard & w) {
	if (alone_ && w.id == bot)
		return;
	const bool home = bases();
	starts_ += w.id == you;
	int at = started_ && !(home && w.id == you) ? mark_facing(who(1 - w.id), w.side) : -1;
	started_ = true;
	w.dead = false;
	w.dead_ms = 0;
	w.ails.clear_all();
	w.born_again();
	w.health = w.is->health;
	w.mana = full;
	w.held = 0;
	w.right_hand = false;
	w.rooted_ms = 0;
	w.trig.clear();
	w.show(anims::idle);
	if (at < 0 && home)
		if (const map::entity * e = spawns_.pick(w.side)) {
			memcpy(w.pos, e->pos, sizeof w.pos);
			put(w, e->yaw);
			return;
		}
	stand(w, at < 0 ? openest_ : at);
}

// A mark facing other, any of them that doesn't hurt a wizard of side; -1 if none does.
inline int arena::mark_facing(const wizard & other, team side) {
	int at = -1, faces = 0;
	for (int i = 1; i < marks(); i++) {
		int32_t p[3];
		mark(i, p);
		if (facing(p, other.pos) && !hurts_.harms(p, side) && luck_.roll(0, faces++) == 0)
			at = i;
	}
	return at;
}

// w put on mark at, toward the other wizard.
inline void arena::stand(wizard & w, int at) {
	const wizard & other = who(1 - w.id);
	mark(at, w.pos);
	put(w, yaw_of(int64_t(other.pos[0]) - w.pos[0], int64_t(other.pos[2]) - w.pos[2]));
}

// w put where its pos is, facing yaw.
inline void arena::put(wizard & w, int yaw) {
	w.pitch8 = 0;
	w.yaw8 = yaw << 8;
	memcpy(w.was, w.pos, sizeof w.pos);
	if (w.id == you) {
		int32_t eye[3];
		w.eye(eye);
		loop::hold_still(false);
		loop::place(eye, w.yaw8 >> 8);
		loop::player(w.pos); // where it fits, if not quite there
	} else {
		rival_.body.mover = pmove::player {};
		rival_.mind.seen_for = rival_.mind.lost_for = 0;
		memcpy(rival_.foe_at, player_.pos, sizeof rival_.foe_at);
		const int32_t feet[3] = { w.pos[0], w.pos[1] - mover::body_feet, w.pos[2] };
		mover::place(rival_.body, feet);
		rival_.body.world.place(rival_.body.mover);
	}
}

} // namespace ww
