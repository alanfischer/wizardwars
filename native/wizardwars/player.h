// A wizard, the player's or the bot's, as src/player.gd is in Godot. What it does is in player_impl.h.
#pragma once
#include <stdint.h>
#include <string.h>

#include "ailments_gen.h"
#include "anims.h"
#include "bear_gen.h"
#include "blow_gen.h"
#include "charge_gen.h"
#include "game_consts.h"
#include "geom_util.h"
#include "hold_gen.h"
#include "player_config.h"
#include "spells.h"
#include "trigger_gen.h"
#include "walk.h"

namespace ww {

// How a class of wizard moves: pmove's numbers, at its share of the whole speed; and with less of a grip on the ground than
// 1000, less of its friction, and by that again less of a push from the feet (movement.gd's friction_scale and accel_scale).
// weight: how much of the whole gravity there is for it, of 1000.
inline pmove::config gait_of(const wizards::wizard & w, int32_t grip = 1000, int32_t weight = 1000) {
	const auto share = [](pmove::F v, int32_t of, int32_t all = 1000) { return of == all ? v : pmove::F::from_raw(static_cast<int32_t>(int64_t(v.raw) * of / all)); };
	pmove::config k = player_config();
	k.gravity = share(k.gravity, weight);
	k.friction = share(k.friction, grip);
	k.accelerate = share(k.accelerate, grip * grip, 1000000);
	k.max_speed = share(pmove::F::from_int(320), w.speed);
	k.walk_speed = pmove::F::from_raw(k.max_speed.raw / 2);
	return k;
}

// What shows of a beam: one of a wizard's, from their hand. A ray's end goes where they aim for as long as they hold it.
struct beam {
	static constexpr uint32_t zap_for = 200; // LightningboltWeapon.BEAM_FADE_TIME
	static constexpr uint32_t strike_for = 500; // SpotBoltStrike.FADE_TIME
	wizards::spell of = wizards::STAFF;
	bool met = false; // something, at its end
	uint32_t left_ms = 0; // that it has still to show
	int32_t end[3] {}, was[3] {};
};

constexpr int32_t use_range = 64 << 16; // local_player.gd's USE_RANGE

struct wizard {
	using real = int32_t;
	using blows = ::blow::rules<wizard>;
	using sickness = ailments::rules<wizard>;

	arena * world = nullptr;
	const wizards::wizard * is = &wizards::all[wizards::FIRE];
	const wizards::wizard * born = is; // and as a bear, what it was
	int id = you;
	team side = blue;
	bool dead = false;
	uint32_t dead_ms = 0;
	int32_t health = 0, mana = full;
	int kills = 0;
	int32_t pos[3] {}, was[3] {}; // the centre of its box, now and at the tick before
	int yaw8 = 0, pitch8 = 0; // where it looks, Q8, 1024 to a turn
	int held = 0; // which of what it carries it holds: 0 is the staff
	bool right_hand = false; // the next of a pair of missiles comes from it
	bool trigger_down = false;
	trigger::rules<wizard> trig;
	blows blow;
	sickness ails;
	beam ray;
	charge::rules<wizard> power; // of what it holds, if that is charged
	bool still = false; // it plants, and stands where it is
	uint32_t rooted_ms = 0; // and by a fissure of its own
	bool rooted() const { return still || rooted_ms; }
	bool holds_ray() const { return !dead && trigger_down && ray.left_ms && ray.of == weapon().is && spell().drain; }
	hold::rules<wizard> lasting; // the spell it holds, if that is one that lasts
	uint32_t sung_ms = 0; // that that is still to be heard
	bear::rules<wizard> beast;
	bool begins = false; // it is that spell's first cast since the trigger went down
	bool remains = false; // dead, there is a body of it: it didn't burst, and nobody ate it
	int32_t rests = 0; // after its last shot
	bool levitates() const { return !dead && lasting.paid && weapon().is == wizards::LEVITATE; }
	bool hidden() const { return !dead && lasting.paid && weapon().is == wizards::INVISIBILITY; }
	// What casting what it holds costs now. The bots pay for each pulse, and drink nothing besides (bot_brain.gd).
	int32_t price();
	int32_t spends = 0; // on this cast: what it costs, unless that turns out less
	anims::anim anim = anims::idle; // its body's, and for you the hand's
	uint32_t anim_ms = 0;

	void eye(int32_t out[3]) const {
		memcpy(out, pos, sizeof pos);
		out[1] += eye_height;
	}
	const wizards::weapon & weapon() const { return is->carries[held]; }
	const spells::spell & spell() const { return spells::of(weapon()); }
	// The way it looks, Q14.
	void look(int32_t dir[3]) const { space::way(yaw8 >> 8, pitch8 >> 8, dir); }
	// Its aim, Q14, as it was taken when it last fired: the way it looks; but yours, on a machine where looking up and down is
	// slow, finds the other wizard if you more or less face them, however high or low they are.
	void aim(int32_t dir[3]) const { space::way(aim_yaw, aim_pitch, dir); }
	bool take_aim(int32_t range); // at someone in that range: whether it found them
	void lob(int32_t speed, int32_t gravity); // higher, for what falls to come down on the other wizard
	int aim_yaw = 0, aim_pitch = 0;
	bool aimed = false; // at the other wizard
	void across(int32_t right[3], int32_t up[3]) const;
	void show(anims::anim a) {
		anim = a;
		anim_ms = 0;
	}
	// A one-off animation of a, till it is over.
	bool acting() const { return anim == (held ? anims::cast : anims::staff) && anim_ms < spell().show_ms; }
	void pick_next(int step) { // the next of those it has, or the one before (-1)
		int to = held;
		do
			to = (to + step + is->slots) % is->slots;
		while (!spells::here(is->carries[to]));
		pick(to);
	}
	void pick(int what) { // another spell: the trigger starts afresh, as LocalPlayer.set_weapon's does
		if (what == held)
			return;
		held = what;
		trig.reset();
		over();
		show(anims::idle);
	}
	void over(); // the spell it held
	void born_again() { // as it was before anything became of it
		is = born;
		beast.clear();
		over();
		remains = false;
	}

	// More health, and with it an end to all that ails it (player.gd's heal).
	void heal(int32_t by, bool over = false) {
		if (by <= 0 || dead)
			return;
		health = lives().healed(health, is->health, by, over);
		ails.clear_all();
	}

	// What ails it, or whether anything does. (gdsub.py's methods are none of them const.)
	bool ailing(int status) const { return const_cast<sickness &>(ails).has(status); }
	bool ailing() const { return !const_cast<sickness &>(ails).well(); }

	// What ailments.gd asks for.
	void hurt(real damage);
	real life() const { return health; }
	bool living() const { return !dead; }
	void ended(int32_t) {}
	// What trigger.gd asks for.
	bool armed() const { return !dead; }
	bool charges() const { return id == you && weapon().is == wizards::SPOTBOLT; } // the bots let go at once (bot_brain.gd)
	bool repeats() const { return spell().repeats; }
	int32_t rest_ms() const { return rests; }
	int32_t pull(bool secondary, real charge);
	bool charge_up() {
		if (mana < price())
			return false;
		power.begin();
		return true;
	}
	real charge_down() {
		const real share = power.charging ? power.share_at(power.time) : -1;
		power.clear();
		return share;
	}
	void backfire(); // what charge.gd asks for
	real charged = 0; // the share this cast has
	void hold_over() {
		right_hand = false;
		over();
	}
	bool swing();
	// What hold.gd and bear.gd ask for.
	real mana_left() const { return mana; }
	void drink(real rate, real dt) { drink_at_once(rate * dt / 1000); }
	void drink_at_once(real amount) { mana = mana > amount ? mana - amount : 0; }
	void ran_dry() { trig.let_go(); }
	void change(bool to_bear);
	// What blow.gd asks for.
	bool meets(real reach);
	void strike(real damage);
	int struck = nobody; // whom the staff met, or it was the map
};

} // namespace ww
