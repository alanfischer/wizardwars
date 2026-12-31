// The spells that are there at once, rays and lightning, as godot/systems/beam_system.gd is in Godot. How they look is in effects.h.
#pragma once
#include "arena.h"
#include "lightning_bolt_gen.h"
#include "platform.h"
#include "ray_gen.h"

namespace ww {

// w's spot bolt as it charges, and where it would strike now.
inline void arena::charge_on(wizard & w, uint32_t ms) {
	using charges = charge::rules<wizard>;
	w.power.think(static_cast<int32_t>(ms), charges::BACKFIRES_AT);
	if (!w.power.charging)
		return;
	memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
	w.take_aim(INT32_MAX);
	aim_beam(w, charges::RANGE);
	if (w.power.time <= static_cast<int32_t>(ms))
		memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
	if (w.power.time >= charges::CRACKLES_AT && !w.sung_ms) {
		platform::play_voice("lightningzap");
		w.sung_ms = 500;
	}
}

// One pulse of a ray of w's: there at once.
inline void arena::pulse(wizard & w, ray::Kind kind, harm does) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by;
		int on;
		harm does;
		void strike(real damage) { world.wound(on, damage, by, does); }
		void mend(real health) { world.who(on).heal(health, true); } // a friend
		void feed(real health) { by.heal(health, true); }
	};
	using rays = ray::rules<body>;
	const int met = throw_beam(w, rays::REACH, w.spell().show_ms);
	if (met == nobody)
		return;
	body what { *this, w, met, does };
	on<ray::rules>(what).land(kind, met < wizards && w.side == who(met).side, false); // it is all one box: there is no head to it
}

// A bolt of lightning of w's: there at once too.
inline void arena::zap(wizard & w) {
	struct body {
		using real = int32_t;
		arena & world;
		wizard & by;
		int on;
		void strike(real damage) { world.wound(on, damage, by, harm::LIGHTNING); }
	};
	using bolts = lightning_bolt::rules<body>;
	body what { *this, w, throw_beam(w, bolts::REACH, beam::zap_for) };
	if (what.on == nobody)
		return;
	on<lightning_bolt::rules>(what).land(false);
}

// A beam of what w holds, to show for so long. Whom it met.
inline int arena::throw_beam(wizard & w, int32_t reach, uint32_t show_ms) {
	const int met = aim_beam(w, reach);
	if (!w.ray.left_ms || w.ray.of != w.weapon().is)
		memcpy(w.ray.was, w.ray.end, sizeof w.ray.was);
	w.ray.of = w.weapon().is;
	w.ray.left_ms = show_ms;
	return met;
}

// Where w's aim meets something, reach off at most: there w's beam ends. Whom it met.
inline int arena::aim_beam(wizard & w, int32_t reach) {
	int32_t dir[3];
	int met;
	w.ray.met = trace_aim(w, reach, dir, w.ray.end, met);
	return met;
}

// w's beam, ms on: a ray that is held goes where w looks; any other is over soon.
inline void arena::hold_ray(wizard & w, uint32_t ms) {
	beam & r = w.ray;
	if (!r.left_ms)
		return;
	const bool held = w.holds_ray();
	r.left_ms = r.left_ms > ms && (held || r.of == wizards::LIGHTNINGBOLT || r.of == wizards::SPOTBOLT) ? r.left_ms - ms : 0;
	if (!held)
		return;
	using rays = ray::rules<wizard>;
	memcpy(r.was, r.end, sizeof r.was);
	w.take_aim(INT32_MAX);
	aim_beam(w, rays::REACH);
}

} // namespace ww
