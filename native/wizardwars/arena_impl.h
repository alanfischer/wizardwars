// The match, from its start and a tick at a time: what of arena.h is in no file of its own.
#pragma once
#include "arena.h"
#include "hud.h"
#include "loop.h"
#include "mover.h"
#include "sprites.h"
#include "words.h"

namespace ww {

inline void arena::enter(const uint8_t * map, wizards::element yours, wizards::element theirs) {
	spawns_.find(map);
	goals_.spawns = &spawns_;
	goals_.find(map);
	triggers::find(map);
	hurts_.find();
	brushes::find(map);
	doors_.find();
	trains_.find(map);
	chains_.goals = &goals_, chains_.doors = &doors_, chains_.hurts = &hurts_, chains_.trains = &trains_, chains_.spawns = &spawns_;
	chains_.world = this;
	chains_.find(map);
	luck_ = space::dice {};
	player_ = wizard {};
	rival_ = rival {};
	stalk_ = stalk {}; // their bodies were in the last match's world
	thorns_ = thorns {};
	clear();
	respawn_all_ = false;
	starts_ = 0;
	clock_ms_ = said_ms_ = quiet_ms_ = told_ms_ = 0;
	player_.id = you;
	rival_.id = bot;
	player_.side = blue;
	rival_.side = red;
	player_.is = &wizards::all[yours];
	rival_.is = &wizards::all[theirs < wizards::elements ? theirs : wizards::FIRE];
	for (wizard * w : { &player_, static_cast<wizard *>(&rival_) }) {
		w->world = this;
		w->trig.body = w->blow.body = w->ails.body = w->lasting.body = w->beast.body = w->power.body = w;
		w->born = w->is;
	}
	rival_.mind.body = rival_.spells_of.body = &rival_;
	sheet_ = sprites::sheet_of(rival_.is->sheet);
	grail_ = sprites::sheet_of("Grail");
	skull_ = sprites::sheet_of("Skull");
	bird_ = sprites::sheet_of("Bird");
	stone_ = sprites::sheet_of("Stone");
	bears_hand_ = sprites::sheet_of("Bear1");
	double_ = sprites::sheet_of(player_.is->sheet);
	stalks_ = sprites::sheet_of("Stalk");
	for (int i = 0; i < thornplant::LEVELS; i++) {
		char name[] = "Thorn1";
		name[5] = static_cast<char>(name[5] + i);
		thorns_sheet_[i] = sprites::sheet_of(name);
	}
	for (int i = 0; i < player_.is->slots; i++) {
		char name[16], num[12];
		hud::cat(hud::cat(name, player_.is->sheet), hud::itoa(i + 1, num));
		hand_[i] = sprites::sheet_of(name);
	}
	started_ = alone_ = false;
	openest_ = openest();
	// The bodies, into the world loop::begin made: for as long as the match lasts, moved wherever they are wanted.
	mover::add(rival_.body, *walk::world(), rival_.pos);
	if (player_.born->sheet == wizards::all[wizards::NATURE].sheet) {
		stalk_.add(*walk::world()->sim);
		thorns_.add(*walk::world()->sim);
	}
	spawn(player_);
	spawn(rival_);
	face_you();
	alone_ = theirs == wizards::elements;
	if (alone_) {
		rival_.dead = true;
		mover::park(rival_.body);
	}
}

inline void arena::tick(uint32_t ms) {
	clock_ms_ += ms;
	said_ms_ = said_ms_ > ms ? said_ms_ - ms : 0;
	told_ms_ = told_ms_ > ms ? told_ms_ - ms : 0;
	// You: where the engine walked you, and the keys.
	memcpy(player_.was, player_.pos, sizeof player_.pos);
	memcpy(rival_.was, rival_.pos, sizeof rival_.pos);
	loop::player(player_.pos);
	player_.yaw8 = loop::aim().yaw8;
	player_.pitch8 = loop::aim().pitch8;
	if (loop::pressed() & (platform::act_item_next | platform::act_item_prev))
		player_.pick_next(loop::pressed() & platform::act_item_next ? 1 : -1);
	player_.trigger_down = !loop::flying() && (loop::held() & platform::act_attack);
	touch_map([&](visitor(&at)[wizards]) {
		chains_.tick(static_cast<int32_t>(ms), at);
		doors_.tick(static_cast<int32_t>(ms), at);
		trains_.tick(static_cast<int32_t>(ms), at);
		if (loop::pressed() & platform::act_use && at[you].team)
			use();
	});
	if (const int sound = doors_.heard(player_.pos))
		platform::play_voice(sound == 1 ? "door1" : "door2");

	if (!rival_.dead) {
		rival_.mind.think(static_cast<int32_t>(ms));
		if (!player_.dead && !player_.hidden() && (quiet_ms_ += ms) >= quiet_for) { // it can't find its way to you: it comes back facing you
			quiet_ms_ = 0;
			if (const int at = mark_facing(player_, rival_.side); at >= 0)
				stand(rival_, at);
		}
		walk_rival();
	}
	touch_map([&](visitor(&at)[wizards]) {
		goals_.tick(static_cast<int32_t>(ms), at);
		hurts_.tick(static_cast<int32_t>(ms), at);
	});
	for (int i = 0; i < wizards; i++) {
		wizard & w = who(i);
		if (!w.dead) {
			if (i == you ? walk::body().in_water : rival_.body.mover.in_water) // water, on all the maps there are
				w.ails.clear(ailments::BURNING);
			w.ails.think(static_cast<int32_t>(ms), true);
		}
		w.anim_ms += ms;
		w.health = lives().drained(w.health, w.is->health, static_cast<int32_t>(ms));
		w.sung_ms = w.sung_ms > ms ? w.sung_ms - ms : 0;
		w.rooted_ms = w.rooted_ms > ms ? w.rooted_ms - ms : 0;
		w.trig.think(w.trigger_down, false, static_cast<int32_t>(ms));
		hold_ray(w, ms);
		w.lasting.think(static_cast<int32_t>(ms), w.spell().drain);
		charge_on(w, ms);
		if (!w.dead)
			w.beast.think(static_cast<int32_t>(ms));
		if (w.dead && (w.dead_ms += ms) >= respawn_ms)
			spawn(w);
	}
	fly(balls_, ms);
	fly(darts_, ms);
	fly(comets_, ms);
	fly(hunters_, ms);
	fly(boulders_, ms);
	fly(rifts_, ms);
	if (double_of_you_.there)
		double_of_you_.mind.think(static_cast<int32_t>(ms));
	stalk_.think(static_cast<int32_t>(ms));
	thorns_.think(static_cast<int32_t>(ms));
	walk::how() = gait_of(*player_.is, player_.ails.grip(), player_.levitates() ? casting::rules<wizard>::LEVITATE_GRAVITY : 1000);
	if (player_.rooted())
		walk::how().max_speed = walk::how().walk_speed = pmove::F {};
	rival_.gait = gait_of(*rival_.is, rival_.ails.grip());
}

inline uint64_t arena::hash() const {
	uint64_t h = 14695981039346656037ull;
	auto mix = [&](int64_t v) __attribute__((noinline)) { // unrolled at each use this took 3 KB of the stack, more than the game does
		for (int i = 0; i < 8; i++, v >>= 8)
			h = (h ^ static_cast<uint8_t>(v)) * 1099511628211ull;
	};
	for (int i = 0; i < wizards; i++) {
		const wizard & w = who(i);
		for (int k = 0; k < 3; k++)
			mix(w.pos[k]);
		mix(w.yaw8), mix(w.pitch8), mix(w.health), mix(w.mana), mix(w.dead_ms), mix(w.kills), mix(w.held), mix(w.trig.cooldown_ms);
		if (w.ray.left_ms)
			mix(w.ray.end[0]), mix(w.ray.end[1]), mix(w.ray.end[2]), mix(w.ray.left_ms);
		if (w.lasting.paid || w.beast.is_bear || w.remains)
			mix(w.lasting.paid), mix(w.beast.is_bear), mix(w.beast.wait), mix(w.remains);
		if (w.ailing())
			mix(w.ails.poisoned), mix(w.ails.burn_left), mix(w.ails.frost_left), mix(w.ails.dot_wait);
	}
	for (int i = 0; i < goals_.count(); i++)
		if (!goals_.at(i).shown)
			mix(i), mix(goals_.at(i).mind.reset_left);
	for (int i = 0; i < goals_.num_items(); i++) {
		const goals::item & t = goals_.item_at(i);
		if (t.mind.moved)
			mix(i), mix(t.pos[0]), mix(t.pos[1]), mix(t.pos[2]), mix(t.carrier), mix(t.mind.lie_left);
	}
	mix(goals_.score[blue]), mix(goals_.score[red]);
	chains_.hash(mix);
	for (int i = 0; i < brushes::now.count; i++)
		if (brushes::now.list[i].is->is("func_wall_toggle"))
			mix(brushes::now.list[i].shown);
	for (int i = 0; i < trains_.count(); i++)
		for (int32_t v : trains_.at(i).at)
			mix(v);
	for (int i = 0; i < spawns_.count(); i++)
		mix(spawns_.active(i));
	for (const meteor & m : comets_)
		if (m.flying || m.burst)
			mix(m.pos[0]), mix(m.pos[1]), mix(m.pos[2]), mix(m.age_ms);
	for (int i = 0; i < doors_.count(); i++)
		if (doors_.opened(i))
			mix(i), mix(doors_.opened(i));
	for (const ball & b : balls_)
		if (b.flying || b.burst)
			mix(b.pos[0]), mix(b.pos[1]), mix(b.pos[2]), mix(b.age_ms);
	for (const dart & d : darts_)
		if (d.flying || d.burst)
			mix(d.pos[0]), mix(d.pos[1]), mix(d.pos[2]), mix(d.age_ms);
	for (const hunter & h : hunters_)
		if (h.flying || h.burst)
			mix(h.pos[0]), mix(h.pos[1]), mix(h.pos[2]), mix(h.age_ms), mix(h.mind.leaving);
	for (const boulder & b : boulders_)
		if (b.flying)
			mix(b.pos[0]), mix(b.pos[1]), mix(b.pos[2]), mix(b.vel[1]), mix(b.age_ms);
	if (const rift & r = rifts_[0]; r.flying)
		mix(r.pos[0]), mix(r.pos[1]), mix(r.pos[2]), mix(r.age_ms);
	if (const likeness & l = double_of_you_; l.there)
		mix(l.pos[0]), mix(l.pos[2]), mix(l.mind.age), mix(rival_.fooled);
	if (player_.power.charging)
		mix(player_.power.time);
	if (stalk_.there)
		mix(stalk_.foot[0]), mix(stalk_.foot[1]), mix(stalk_.foot[2]), mix(stalk_.tall), mix(stalk_.weakest());
	if (thorns_.there)
		mix(thorns_.foot[0]), mix(thorns_.foot[1]), mix(thorns_.foot[2]), mix(thorns_.mind.level), mix(thorns_.health.health), mix(thorns_.shows_ms);
	return h;
}

// What the map's chains have it do (chains.h's game).
inline void arena::say(const char * said, int about) {
	words::say(said, about == you ? "You" : "The bot", told_, sizeof told_);
	told_ms_ = told_for;
}

// By its file's name in the resource pack, where that has it; from somewhere, as far as you would hear it.
inline void arena::sound(const char * path, const int32_t * at) {
	if (at && space::distance(player_.pos, at, false) > 768 * int64_t(unit))
		return;
	const char * from = strrchr(path, '/');
	from = from ? from + 1 : path;
	char name[16] {};
	for (int i = 0; i < 15 && from[i] && from[i] != '.'; i++)
		name[i] = from[i];
	platform::play_voice(name);
}

inline void arena::comet(int on) {
	for (const meteor & m : comets_)
		if (m.flying && m.owner == nobody && m.hunted == on)
			return;
	if (!who(on).dead)
		drop_comet(on, nobody);
}

inline void arena::remove_plants() {
	stalk_.felled();
	thorns_.fall();
}

// You, the use key pressed: what you look at, if it is near.
inline void arena::use() {
	int32_t from[3], dir[3], to[3];
	player_.eye(from);
	player_.look(dir);
	for (int i = 0; i < 3; i++)
		to[i] = from[i] + space::mul(use_range, dir[i]);
	if (mover::probe_level(*walk::world(), from, to))
		doors_.use(to, player_.side);
}

template <class Shot, int N> inline void arena::clear(Shot (&all)[N]) {
	for (Shot & s : all)
		s = Shot {};
}

// Nothing flies, and nothing of yours stands or runs about.
inline void arena::clear() {
	clear(balls_);
	clear(darts_);
	clear(comets_);
	clear(hunters_);
	clear(boulders_);
	clear(rifts_);
	player_.still = false;
	double_of_you_ = likeness {};
	double_of_you_.world = this;
	double_of_you_.mind.body = double_of_you_.spell.body = &double_of_you_;
	stalk_.clear(this);
	thorns_.clear(this);
}

// Not inline: what its shots need of the stack would be the whole tick's, a cast's too.
template <class Shot, int N> __attribute__((noinline)) void arena::fly(Shot (&all)[N], uint32_t ms) {
	for (Shot & s : all) {
		memcpy(s.was, s.pos, sizeof s.was);
		s.age_ms += ms;
		if constexpr (requires { s.roll(0); })
			s.roll(static_cast<int32_t>(ms));
		if (s.flying)
			s.mind.think(static_cast<int32_t>(ms));
		else if (s.burst && s.age_ms >= Shot::burst_for)
			s.burst = false;
	}
}

// What the map does to the wizards where they stand: tick(visitors) is its things' tick.
template <class Tick> inline void arena::touch_map(Tick tick) {
	visitor at[wizards];
	for (int i = 0; i < wizards; i++) {
		wizard & w = who(i);
		at[i] = visitor { w.pos, static_cast<uint8_t>(w.dead || (i == you && loop::flying()) ? none : w.side), w.side, static_cast<uint8_t>(w.born - wizards::all + 1), w.yaw8 >> 8 };
		at[i].moves = i == you ? pushers::pushed { &walk::body(), walk::world() } : pushers::pushed { &rival_.body.mover, &rival_.body.world };
		at[i].put = w.pos;
	}
	goals_.meet(at);
	tick(at);
	for (int i = 0; i < wizards; i++) {
		wizard & w = who(i);
		w.heal(at[i].heal);
		w.mana = w.mana + at[i].mana > full ? full : w.mana + at[i].mana;
		w.kills += at[i].points;
		if (i == you && at[i].told)
			say(at[i].told, at[i].told_of);
		if (at[i].took)
			platform::play_voice("pickup");
		if (at[i].hurt)
			hurt(w, at[i].hurt, w, at[i].burnt ? harm::FIRE : harm::PHYSICAL);
		if (at[i].sent_back)
			spawn(w);
	}
	if (respawn_all_) {
		respawn_all_ = false;
		clear();
		spawn(player_);
		spawn(rival_);
	}
}

inline void arena::walk_rival() {
	pmove::player & p = rival_.body.mover;
	walk_player::tick(p, rival_.step, rival_.body.world, rival_.gait);
	for (int i = 0; i < 3; i++)
		rival_.pos[i] = p.origin[i].raw;
	if (rival_.acting())
		return;
	const bool moving = space::length(p.velocity[0].raw, p.velocity[2].raw) > metre;
	if (rival_.anim != (moving ? anims::run : anims::idle))
		rival_.show(moving ? anims::run : anims::idle);
}

} // namespace ww
