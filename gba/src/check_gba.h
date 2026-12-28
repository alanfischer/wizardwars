// The check ROM's side of lite-godot's platform_gba.cpp (GBA_CHECK, `make check`): the autopilot's
// keys, a clock that moves 1/30 s a frame, the duels logged once a second, and some frames saved
// ("SHOT name", for lite-godot's mgba_run.c). Included by platform_gba.cpp alone.
#pragma once
#include "autopilot.h"
#include "brushes.h"
#include "climbs.h"
#include "hud.h"
#include "walk.h"

namespace check {

constexpr uint16_t quit = 0x8000;
uint32_t clock = 0, tick_no = 0, frame_no = 0;
uint32_t frame_began;
uint32_t tick_began;
int left_out; // brush entities, or parts of them, there was no room for
// What each map's frames cost, but for the menu's and the one that sets the duel up.
struct tally {
	uint32_t frame_most, frames;
	uint32_t slowest, slowest_sprites, over_100ms;
	uint64_t frame_total, sprite_total, tick_total;
	uint32_t tick_most;
} tallies[game::num_maps];

bool timed() { return !game::choosing() && game::arena().clock(); }

void tick_over() {
	const uint32_t took = gba::cycles() - tick_began;
	if (!timed())
		return;
	tally & t = tallies[game::chosen()];
	t.tick_total += took;
	t.tick_most = took > t.tick_most ? took : t.tick_most;
}

void log_number(const char * what, uint32_t n) {
	char line[80], num[12];
	hud::cat(hud::cat(line, what), hud::utoa(n, num));
	gba::log(line);
}

uint32_t drive() {
	if (tick_no % 20 == 0) {
		char line[200];
		autopilot::describe(tick_no, line);
		gba::log(line);
	}
	const uint32_t k = autopilot::keys(tick_no++);
	tick_began = gba::cycles();
	return k;
}

void walk_hashes() {
	if (!climbs::on_each(game_gba::places, game::num_maps, [](const char * line) { gba::log(line); })) {
		gba::log("WALK_HASH hull blob rejected, or too many brush entities");
		return;
	}
	loop::drive(drive);
	game::after_tick = tick_over;
}

// What the frames cost on the machine: the CPU from one frame shown to the next ready.
void log_sprite_time() {
	for (int i = 0; i < game::num_maps; i++) {
		const tally & t = tallies[i];
		gba::log(game::map_names[i]);
		log_number("FRAME us, on average: ", platform::ticks_to_us(static_cast<uint32_t>(t.frame_total / t.frames)));
		log_number("FRAME us, at most: ", platform::ticks_to_us(t.frame_most));
		log_number("  of which sprites, on average: ", platform::ticks_to_us(static_cast<uint32_t>(t.sprite_total / t.frames)));
		log_number("  and the world's ticks: ", platform::ticks_to_us(static_cast<uint32_t>(t.tick_total / t.frames)));
		log_number("  at most in one tick: ", platform::ticks_to_us(t.tick_most));
		log_number("  the slowest was frame ", t.slowest);
		log_number("  and its sprites took ", platform::ticks_to_us(t.slowest_sprites));
		log_number("  frames over 100 ms: ", t.over_100ms);
		log_number("  of ", t.frames);
	}
	log_number("BRUSHES left out: ", static_cast<uint32_t>(left_out));
	log_number("EWRAM free: ", platform::free_ram());
}

} // namespace check

namespace platform {

uint16_t keys() { return check::tick_no >= autopilot::ticks ? check::quit : 0; }
uint32_t ticks() { return check::clock; }

void present() {
	using namespace check;
	if (frame_no && timed()) {
		tally & t = tallies[game::chosen()];
		const uint32_t took = gba::cycles() - frame_began;
		t.frame_total += took;
		t.frames++;
		if (took > t.frame_most) {
			t.frame_most = took;
			t.slowest = frame_no;
			t.slowest_sprites = gba_sprites::mask_cycles + gba_sprites::draw_cycles;
		}
		t.over_100ms += took > (1u << 24) / 10;
		t.sprite_total += gba_sprites::mask_cycles + gba_sprites::draw_cycles;
	}
	gba_sprites::mask_cycles = gba_sprites::draw_cycles = 0;
	flip();
	left_out = brushes::now.left_out > left_out ? brushes::now.left_out : left_out;
	if (frame_no % 30 == 20) {
		log_number("SHOT duel", 10000 + frame_no);
		for (int i = 0; i < 2; i++) // shown for two whole frames more, so that mgba_run saves this one
			wait_vblank();
	}
	frame_no++;
	clock += 559241; // 1/30 s of the CPU's 2^24 cycles a second
	frame_began = gba::cycles();
}

} // namespace platform
