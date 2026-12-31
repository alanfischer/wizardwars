// How the match looks, as godot/effects/ is in Godot: a frame's sprites, and the lights of all that flies, burns and strikes.
#pragma once
#include "arena.h"
#include "draw_list.h"
#include "loop.h"
#include "sprites.h"

namespace ww {

// A spot bolt's, from the sky.
inline int strike_of(const beam & r, sprites::item * out, int n) {
	constexpr int parts = 8;
	const int level = static_cast<int>(r.left_ms * 256 / beam::strike_for);
	uint32_t dice = static_cast<uint32_t>(r.end[0] ^ r.end[2]);
	for (int k = 0; k <= parts; k++) {
		int32_t at[3] = { r.end[0], r.end[1] + metre * 50 / parts * k, r.end[2] };
		for (int i = 0; k && i < 3; i += 2) {
			dice = dice * 1664525 + 1013904223;
			at[i] += static_cast<int32_t>(dice >> 16) % 1600 * (metre / 1000) - 800 * (metre / 1000); // BEAM_JITTER, 0.8 m
		}
		out[n++] = k < parts ? sprites::beam_item(at, metre / 10, 0xFFEC, level) : sprites::beam_end_item(at);
	}
	out[n++] = sprites::spot_item(r.end, metre, 0xFFEC, true, level);
	return n;
}

// A fissure: a crooked line of the dark, that grows long and then wide.
inline int rift_of(const rift & r, int32_t a, sprites::item * out, int n) {
	if (!r.flying)
		return n;
	const int32_t now = r.mind.age + a / 1311; // 50 ms a tick
	const bool widens = r.mind.phase != fissure::LENGTHENS;
	const int32_t in = now < 1000 ? now : 1000;
	const int32_t far = widens ? 1000 : 350 + in * 65 / 100, wide = widens ? 60 + in * 240 / 1000 : 60;
	const int32_t right[3] = { -r.way[2], 0, r.way[0] };
	static constexpr int8_t crook[] = { 0, 4, -10, 6, 10, -4, 0 };
	for (int k = 0; k < 7; k++) {
		int32_t at[3];
		for (int i = 0; i < 3; i++)
			at[i] = r.pos[i] + along(r.way[i], far * (k - 3) / 3) + along(right[i], crook[k] * 10);
		out[n++] = sprites::spot_item(at, units(k % 6 ? wide : wide / 2), 0);
	}
	return n;
}

// A dart's light and the trail behind it, or where it hit.
inline int light_of(const dart & d, int32_t a, sprites::item * out, int n) {
	// Its glow's colour, and its middle's: the sprites' and the beams' in the game.
	static constexpr uint16_t colours[][2] = { { 0x5C9F, 0xFFFF }, { 0x26C6, 0xCFF9 }, { 0x91FF, 0xFFFF }, { 0x033F, 0xAEFF }, { 0x4622, 0xCFEB }, { 0x9BE5, 0xDE12 }, { 0x2642, 0x47E6 },
		                                         { 0xFC00, 0xFF2C }, { 0x7E9F, 0xDF7F }, { 0xFFFF, 0xFFFF }, { 0xB000, 0xF9A6 }, { 0x9BE5, 0xDE12 } };
	const uint16_t glow = colours[d.as][0], core = colours[d.as][1];
	const int size = d.as == dart::ice || d.pellet() ? 1 : 2;
	int32_t at[3];
	if (d.flying) {
		space::between(d.was, d.pos, a, at);
		const int32_t behind[3] = { at[0] - d.vel[0] / 64, at[1] - d.vel[1] / 64, at[2] - d.vel[2] / 64 };
		if (d.age_ms >= 50)
			out[n++] = sprites::spot_item(behind, size * metre / 9, glow, true, 150);
		out[n++] = sprites::spot_item(at, size * metre / 6, glow, true);
		out[n++] = sprites::spot_item(at, size * metre / 14, core);
	} else if (d.burst) {
		const int32_t gone = static_cast<int32_t>(d.age_ms * 256 / dart::burst_for);
		if (d.puff()) { // it opens as it goes; and a gust goes up
			at[0] = d.pos[0], at[2] = d.pos[2];
			at[1] = d.pos[1] + (d.as == dart::gust ? metre / 256 * gone : 0);
			out[n++] = sprites::spot_item(at, metre * 3 / 5 + metre * 4 / 5 / 256 * gone, glow, true, 256 - gone);
			if (gone < 128)
				out[n++] = sprites::spot_item(at, metre * 2 / 5, core, true, 256 - 2 * gone);
			return n;
		}
		out[n++] = sprites::spot_item(d.pos, size * (metre / 8 + metre / 1024 * gone), glow, true, 256 - gone);
		const int32_t on = static_cast<int32_t>((d.age_ms << 16) / 150) + a / 3; // a pellet's light takes three ticks
		if (d.pellet() && on < 1 << 16) {
			space::between(d.hand, d.pos, on, at);
			out[n++] = sprites::spot_item(at, metre / 16, core);
		}
	}
	return n;
}

// A light at at, a glow round a bright middle: in the colours of team, or for none of them glow and core.
inline int light_of(const int32_t at[3], int32_t team, uint16_t glow, uint16_t core, sprites::item * out, int n) {
	if (team == blue)
		glow = 0x32BF, core = 0xBE1F;
	else if (team == red)
		glow = 0xF9A6, core = 0xFDF7;
	out[n++] = sprites::spot_item(at, metre * 2 / 5, glow, true, 130);
	out[n++] = sprites::spot_item(at, metre / 8, core);
	return n;
}

// A fireball's light and the trail behind it, or its burst, times as big.
inline int fire_of(const shots::shot & b, int times, int32_t a, sprites::item * out, int n) {
	int32_t at[3];
	if (b.flying) { // animglow01's
		space::between(b.was, b.pos, a, at);
		for (int k = 2; k > 0; k--) {
			const int32_t behind[3] = { at[0] - b.vel[0] / 40 * k, at[1] - b.vel[1] / 40 * k, at[2] - b.vel[2] / 40 * k };
			if (b.age_ms >= 50)
				out[n++] = sprites::spot_item(behind, times * metre / 4, 0xFB00, true, 200 - 70 * k);
		}
		out[n++] = sprites::spot_item(at, times * metre * 2 / 5, 0xFC80, true);
		out[n++] = sprites::spot_item(at, times * metre / 6, 0xFFF4);
	} else if (b.burst) { // zerogxplode's: it opens, then fades
		const int32_t grown = static_cast<int32_t>(b.age_ms * 256 / ball::burst_for);
		out[n++] = sprites::spot_item(b.pos, times * (metre * 4 / 5 + metre * 6 / 5 / 256 * grown), 0xFC00, true, 256 - grown);
		if (grown < 128)
			out[n++] = sprites::spot_item(b.pos, times * metre * 3 / 5, 0xFF2C, true, 256 - 2 * grown);
	}
	return n;
}

// A burst's light at at.
inline dart & arena::show_puff(const int32_t at[3], dart::look as) {
	dart & d = shots::free_of(darts_);
	d.flying = false;
	d.burst = true;
	d.as = as;
	memcpy(d.pos, at, sizeof d.pos);
	memcpy(d.was, at, sizeof d.was);
	return d;
}

inline int arena::visible(const int32_t eye[3], int32_t a, sprites::item * out) const {
	// The pickups the map has only a model for: a light where each is and a glow round it, in the colour of the
	// team it is for.
	int n = 0;
	for (int i = 0; i < goals_.count() && n < 2 * max_lights; i++) {
		const goals::goal & p = goals_.at(i);
		if (!p.shown || p.brush || !p.mind.by_touch)
			continue;
		int32_t at[3];
		p.in.middle(at);
		n = light_of(at, p.team_no, 0x3E79, 0xCFFF, out, n);
	}
	// The flags, grails here, each with a light of its team's colour over it; one that isn't a grail, the light alone.
	int32_t foot[goals::all::max_items][3];
	for (int i = 0; i < goals_.num_items(); i++) {
		const goals::item & t = goals_.item_at(i);
		space::between(t.was, t.pos, a, foot[i]);
		if (!t.shown || t.carrier == you) // yours trails at your back
			continue;
		const int32_t at[3] = { foot[i][0], foot[i][1] + metre * 8 / 5, foot[i][2] };
		n = light_of(at, t.owned_by, 0xFE60, 0xFFF4, out, n);
	}
	// The bodies, by how far they are.
	sprites::draw_list<wizards + goals::all::max_items + max_hunters + max_boulders + 3> list(eye); // and your plants, and your likeness
	for (int i = 0; i < goals_.num_items(); i++)
		if (goals_.item_at(i).shown && is_grail(goals_.item_at(i)))
			list.add(grail_, 0, 0, foot[i]);
	for (const hunter & h : hunters_)
		if (const int sheet = h.mind.kind == seeker::SKULL ? skull_ : bird_; h.flying && sheet >= 0) {
			int32_t at[3];
			space::between(h.was, h.pos, a, at);
			at[1] -= h.mind.kind == seeker::SKULL ? skulls_middle : birds_middle;
			list.add(sheet, [&] { return sprites::column_of(sheet, anims::idle, h.age_ms, false); }, yaw_of(h.way[0], h.way[2]), at);
		}
	for (const boulder & b : boulders_)
		if (b.flying && stone_ >= 0) {
			int32_t at[3];
			space::between(b.was, b.pos, a, at);
			at[1] += units(rolling_stone::rules<boulder>::GIRTH) - stones_middle;
			list.add(stone_, [&] { return sprites::column_of(stone_, anims::idle, b.age_ms, false); }, yaw_of(b.vel[0], b.vel[2]), at);
		}
	if (sheet_ >= 0 && !alone_ && (!rival_.dead || rival_.remains)) {
		int32_t feet[3];
		space::between(rival_.was, rival_.pos, a, feet);
		feet[1] -= mover::body_feet;
		list.add(sheet_, sprites::column_of(sheet_, rival_.anim, rival_.anim_ms, rival_.anim >= anims::staff), rival_.yaw8 >> 8, feet);
	}
	if (const likeness & l = double_of_you_; l.there && double_ >= 0 && (l.mind.age < likeness_rules::WHOLE_FOR || clock_ms_ / 50 % 2)) { // it flickers as it goes
		int32_t feet[3];
		space::between(l.was, l.pos, a, feet);
		feet[1] -= mover::body_feet;
		list.add(double_, [&] { return sprites::column_of(double_, anims::run, static_cast<uint32_t>(l.mind.age)); }, l.yaw, feet);
	}
	if (const int sheet = thorns_sheet_[thorns_.mind.level]; thorns_.there && sheet >= 0)
		list.add(sheet, [&] { return sprites::column_of(sheet, thorns_.shows(), static_cast<uint32_t>(thorns_.shows_ms), thorns_.shows() != anims::idle); }, thorns_.yaw, thorns_.foot);
	// The stalk's segments that may be in view, [low, high): looking up at it, its foot is behind you. What is in view of a line is
	// all in one piece.
	const auto segment = [this](int k, int32_t at[3]) {
		memcpy(at, stalk_.foot, sizeof stalk_.foot);
		at[1] += units(k * stalk::rules::SEGMENT);
		return sprites::in_view(stalks_, at);
	};
	int32_t lowest[3];
	int low = 0, high = stalk_.there && stalks_ >= 0 ? stalk_.tall : 0;
	while (low < high && !segment(low, lowest))
		low++;
	for (int32_t at[3]; low < high && !segment(high - 1, at);)
		high--;
	if (low < high)
		list.add(stalks_, 0, 0, lowest);
	const int listed = list.onto(out + n);
	n += listed;
	// The stalk is as good as at one distance from bottom to top: its segments go where it does.
	for (int i = n - listed; i < n; i++)
		if (low < high && out[i].sheet == stalks_) {
			memmove(out + i + high - low, out + i + 1, sizeof *out * static_cast<unsigned>(n - i - 1));
			const sprites::item one = out[i];
			for (int k = low; k < high; k++) {
				sprites::item & o = out[i + k - low] = one;
				segment(k, o.feet);
				o.dir = static_cast<uint8_t>((one.dir + 3 * k) % sprites::dirs); // each turned another way
			}
			n += high - low - 1;
			break;
		}
	n = rift_of(rifts_[0], a, out, n);
	for (int i = 0; i < wizards; i++)
		n = beam_of(who(i), eye, a, out, n);
	// What ails the bot, a light on it: fire's, poison's, frost's.
	static constexpr uint16_t ailing[] = { 0, 0x4FE6, 0xFC40, 0x7E7F };
	for (int s = ailments::POISON; s <= ailments::FROSTED; s++)
		if (rival_.ailing(s)) {
			int32_t at[3];
			space::between(rival_.was, rival_.pos, a, at);
			at[1] += (s - ailments::BURNING) * metre / 2;
			out[n++] = sprites::spot_item(at, metre * 2 / 5, ailing[s], true, 170);
		}
	for (const ball & b : balls_)
		n = fire_of(b, 1, a, out, n);
	for (const meteor & m : comets_)
		n = fire_of(m, 2, a, out, n);
	for (const hunter & h : hunters_)
		if (h.burst)
			n = fire_of(h, 1, a, out, n);
		else if (h.flying && h.mind.kind == seeker::SKULL && h.age_ms >= 50) { // its trail
			const int32_t behind[3] = { h.was[0] - h.vel[0] / 32, h.was[1] - h.vel[1] / 32, h.was[2] - h.vel[2] / 32 };
			out[n++] = sprites::spot_item(behind, metre / 4, 0x9A7C, true, 120); // PLAIN_COLOR
		}
	for (const dart & d : darts_)
		if (n + 4 <= max_visible) // a dart's three, and the hand
			n = light_of(d, a, out, n);
	const int hand = player_.beast.is_bear ? bears_hand_ : hand_[player_.held];
	if (hand >= 0 && !player_.dead && !player_.hidden()) {
		sprites::item & o = out[n++];
		o = sprites::item {};
		o.sheet = static_cast<int16_t>(hand);
		const bool busy = player_.acting();
		const bool charging = player_.power.charging; // (render_sprites.gd)
		const anims::anim charge = player_.power.time < charge::rules<wizard>::WHOLE_AT ? anims::run : anims::staff;
		o.column = static_cast<int16_t>(sprites::column_of(hand, charging ? charge : busy ? player_.anim : anims::idle,
		    charging ? static_cast<uint32_t>(player_.power.time) : busy ? player_.anim_ms : 0, busy && !charging));
	}
	return n;
}

// w's beam, from its hand: yours is in your view's lower half.
inline int arena::beam_of(const wizard & w, const int32_t eye[3], int32_t a, sprites::item * out, int n) const {
	const beam & r = w.ray;
	if (w.power.charging && r.met) { // where it would strike: from yellow to red, and at the end it flashes
		using charges = charge::rules<wizard>;
		int32_t at[3];
		space::between(r.was, r.end, a, at);
		const int32_t t = w.power.time, left = t < charges::BACKFIRES_AT ? charges::BACKFIRES_AT - t : 0;
		const uint16_t green = static_cast<uint16_t>((t >= charges::FLASHES_AT && t / 100 % 2 ? 0 : 57) * left / charges::BACKFIRES_AT);
		out[n++] = sprites::spot_item(at, metre / 5, static_cast<uint16_t>(0xF800 | green << 5 | green / 19));
	}
	if (!r.left_ms)
		return n;
	if (r.of == wizards::SPOTBOLT)
		return strike_of(r, out, n);
	const bool zap = r.of == wizards::LIGHTNINGBOLT;
	const uint16_t colour = zap ? 0xFFEC : r.of == wizards::FREEZE_RAY ? 0x841F : r.of == wizards::LIFE_RAY ? 0x033F : 0xC800; // as each weapon has it
	const int level = zap ? static_cast<int>(r.left_ms * 256 / beam::zap_for) : 256;
	int32_t from[3], to[3], dir[3];
	const int yaw = (w.id == you ? loop::aim().yaw8 : w.yaw8) >> 8, pitch = (w.id == you ? loop::aim().pitch8 : w.pitch8) >> 8;
	space::way(yaw, pitch, dir);
	const int32_t right[3] = { -space::way_z(yaw), 0, space::way_x(yaw) };
	int32_t up[3];
	space::way(yaw, pitch + 256, up);
	if (w.id == you) {
		memcpy(from, eye, sizeof from);
	} else {
		space::between(w.was, w.pos, a, from);
		from[1] += eye_height / 2;
	}
	const int32_t out_by = 700, right_by = w.id == you ? 140 : 250, down_by = w.id == you ? 260 : 0;
	for (int i = 0; i < 3; i++)
		from[i] += along(dir[i], out_by) + along(right[i], right_by) - along(up[i], down_by);
	space::between(r.was, r.end, a, to);
	// Lightning crackles; and a stretch is hidden whole or not at all, by where its middle is.
	const int parts = zap ? 6 : w.id == you ? 1 : 4;
	const int32_t step[3] = { (to[0] - from[0]) / parts, (to[1] - from[1]) / parts, (to[2] - from[2]) / parts };
	uint32_t dice = clock_ms_ * 2654435761u ^ w.id;
	for (int k = 0; k <= parts; k++) {
		int32_t at[3];
		for (int i = 0; i < 3; i++) {
			at[i] = from[i] + step[i] * k;
			if (zap && k && k < parts) {
				dice = dice * 1664525 + 1013904223;
				at[i] += static_cast<int32_t>(dice >> 16) % 12000 * 65 - 6000 * 65; // BEAM_JITTER, 0.15 m
			}
		}
		out[n++] = k < parts ? sprites::beam_item(at, metre * 6 / 100, colour, level) : sprites::beam_end_item(at);
	}
	if (r.met)
		out[n++] = sprites::spot_item(to, metre / 4, colour, true, level);
	return n;
}

} // namespace ww
