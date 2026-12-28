// The check ROM's side of lite-godot's platform_gba.cpp (GBA_CHECK, `make check`): the autopilot's
// keys, a clock that moves 1/30 s a frame, the duel logged once a second, and some frames saved
// ("SHOT name", for lite-godot's mgba_run.c). Included by platform_gba.cpp alone.
#pragma once
#include "autopilot.h"
#include "climbs.h"
#include "hud.h"
#include "walk.h"

namespace check {

constexpr uint16_t quit = 0x8000;
uint32_t clock = 0, tick_no = 0, frame_no = 0;
uint32_t frame_began, frame_cycles, frame_most, frames;
uint32_t slowest, slowest_sprites, over_100ms;
uint64_t frame_total, sprite_total, tick_total;
uint32_t tick_began, tick_most;

void tick_over() {
	const uint32_t took = gba::cycles() - tick_began;
	tick_total += took;
	tick_most = took > tick_most ? took : tick_most;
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
	if (!walk::init(map_blob, map_hulls)) {
		gba::log("WALK_HASH hull blob rejected");
		return;
	}
	const uint64_t h = walk::script_hash(1200);
	char line[40], * p = hud::cat(line, "WALK_HASH map ");
	for (int k = 60; k >= 0; k -= 4)
		*p++ = "0123456789abcdef"[(h >> k) & 15];
	*p = 0;
	gba::log(line);
	climbs::all(map_blob, [](const char * climb) { gba::log(climb); });
	loop::drive(drive);
	game::after_tick = tick_over;
}

// What the frames cost on the machine: the CPU from one frame shown to the next ready.
void log_sprite_time() {
	log_number("FRAME us, on average: ", platform::ticks_to_us(static_cast<uint32_t>(frame_total / frames)));
	log_number("FRAME us, at most: ", platform::ticks_to_us(frame_most));
	log_number("  of which sprites, on average: ", platform::ticks_to_us(static_cast<uint32_t>(sprite_total / frames)));
	log_number("  and the world's ticks: ", platform::ticks_to_us(static_cast<uint32_t>(tick_total / frames)));
	log_number("  at most in one tick: ", platform::ticks_to_us(tick_most));
	log_number("  the slowest was frame ", slowest);
	log_number("  and its sprites took ", platform::ticks_to_us(slowest_sprites));
	log_number("  frames over 100 ms: ", over_100ms);
	log_number("  of ", frames);
	log_number("EWRAM free: ", platform::free_ram());
}

} // namespace check

namespace platform {

uint16_t keys() { return check::tick_no >= autopilot::ticks ? check::quit : 0; }
uint32_t ticks() { return check::clock; }

void present() {
	using namespace check;
	if (frame_no) {
		const uint32_t took = gba::cycles() - frame_began;
		frame_total += took;
		frames++;
		if (took > frame_most) {
			frame_most = took;
			slowest = frame_no;
			slowest_sprites = gba_sprites::mask_cycles + gba_sprites::draw_cycles;
		}
		over_100ms += took > (1u << 24) / 10;
	}
	sprite_total += gba_sprites::mask_cycles + gba_sprites::draw_cycles;
	gba_sprites::mask_cycles = gba_sprites::draw_cycles = 0;
	flip();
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
