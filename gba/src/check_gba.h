// The check ROM's side of lite-godot's platform_gba.cpp (GBA_CHECK, `make check`): the autopilot's
// keys, a clock that moves 1/30 s a frame, the matches logged once a second, and some frames saved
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
int goals_left_out;
int chains_left_out;
int left_out; // brush entities, or parts of them, there was no room for
// What the frames of the leg's own map cost, but for the menu's and the one that sets the match up.
struct {
	uint32_t frame_most, frames;
	uint32_t slowest, slowest_sprites, over_100ms;
	uint64_t frame_total, sprite_total, tick_total;
	uint32_t tick_most;
} cost;

bool timed() { return !game::choosing() && game::chosen() == autopilot::home_of(autopilot::leg) && game::arena().clock(); }
void keep_most(int & most, int now) { most = now > most ? now : most; }

void tick_over() {
	const uint32_t took = gba::cycles() - tick_began;
	if (!timed())
		return;
	cost.tick_total += took;
	cost.tick_most = took > cost.tick_most ? took : cost.tick_most;
}

void log_number(const char * what, uint32_t n) {
	char line[80], num[12];
	hud::cat(hud::cat(line, what), hud::utoa(n, num));
	gba::log(line);
}

uint32_t drive() {
	if (tick_no % 20 == 0) {
		char line[240];
		autopilot::describe(tick_no, line);
		gba::log(line);
	}
	const uint32_t k = autopilot::keys(tick_no++);
	tick_began = gba::cycles();
	return k;
}

void walk_hashes() {
	gba::paint_stack();
	autopilot::leg = ~*reinterpret_cast<volatile uint16_t *>(0x04000130) & 0x3FF; // the keys held as it starts (mgba_run's --keys)
	if (autopilot::leg >= autopilot::legs || !climbs::on(game_gba::places[autopilot::home_of(autopilot::leg)], [](const char * line) { gba::log(line); })) {
		gba::log("WALK_HASH no such map, hull blob rejected, or too many brush entities");
		return;
	}
	game::theirs = wizards::FIRE;
	loop::drive(drive);
	game::after_tick = tick_over;
}

// What the frames cost on the machine: the CPU from one frame shown to the next ready.
void log_sprite_time() {
	gba::log(autopilot::leg == autopilot::bouts_leg ? "BOUTS" : game::map_names[autopilot::leg]);
	log_number("FRAME us, on average: ", platform::ticks_to_us(static_cast<uint32_t>(cost.frame_total / cost.frames)));
	log_number("FRAME us, at most: ", platform::ticks_to_us(cost.frame_most));
	log_number("  of which sprites, on average: ", platform::ticks_to_us(static_cast<uint32_t>(cost.sprite_total / cost.frames)));
	log_number("  and the world's ticks: ", platform::ticks_to_us(static_cast<uint32_t>(cost.tick_total / cost.frames)));
	log_number("  at most in one tick: ", platform::ticks_to_us(cost.tick_most));
	log_number("  the slowest was frame ", cost.slowest);
	log_number("  and its sprites took ", platform::ticks_to_us(cost.slowest_sprites));
	log_number("  frames over 100 ms: ", cost.over_100ms);
	log_number("  of ", cost.frames);
	log_number("BRUSHES left out: ", static_cast<uint32_t>(left_out));
	log_number("GOALS left out: ", static_cast<uint32_t>(goals_left_out));
	log_number("CHAINS left out: ", static_cast<uint32_t>(chains_left_out));
	log_number("STACK used: ", gba::stack_used());
	log_number("STACK free: ", gba::stack_size() - gba::stack_used());
	log_number("EWRAM free: ", platform::free_ram());
}

} // namespace check

namespace platform {

uint16_t keys() { return check::tick_no >= autopilot::ticks() ? check::quit : 0; }
uint32_t ticks() { return check::clock; }

void present() {
	using namespace check;
	if (frame_no && timed()) {
		const uint32_t took = gba::cycles() - frame_began;
		cost.frame_total += took;
		cost.frames++;
		if (took > cost.frame_most) {
			cost.frame_most = took;
			cost.slowest = frame_no;
			cost.slowest_sprites = gba_sprites::mask_cycles + gba_sprites::draw_cycles;
		}
		cost.over_100ms += took > (1u << 24) / 10;
		cost.sprite_total += gba_sprites::mask_cycles + gba_sprites::draw_cycles;
	}
	gba_sprites::mask_cycles = gba_sprites::draw_cycles = 0;
	flip();
	keep_most(goals_left_out, game::arena().goals().left_out());
	keep_most(chains_left_out, game::arena().chains().left_out());
	keep_most(left_out, brushes::now.left_out);
	if (frame_no % 30 == 20) {
		log_number("SHOT match", 10000 + frame_no);
		for (int i = 0; i < 2; i++) // shown for two whole frames more, so that mgba_run saves this one
			wait_vblank();
	}
	frame_no++;
	clock += 559241; // 1/30 s of the CPU's 2^24 cycles a second
	frame_began = gba::cycles();
}

} // namespace platform
