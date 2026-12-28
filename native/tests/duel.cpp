// The duel on the PC, with the autopilot (native/wizardwars/autopilot.h) at the keys and no screen: a
// line a second of how it goes, which a GBA's must equal (gba/Makefile's check).
//
//   duel MAP.bin HULLS.bin RESOURCES.res
#include <stdio.h>
#include <string.h>
#include <vector>

#include "autopilot.h"
#include "climbs.h"
#include "host_file.h"

namespace {

std::vector<uint8_t> pack;
renderer::pixel fb[renderer::max_cells];
uint32_t clock_us = 0, tick_no = 0;

uint32_t drive() {
	if (tick_no % 20 == 0) {
		char line[200];
		autopilot::describe(tick_no, line);
		puts(line);
	}
	return autopilot::keys(tick_no++);
}

} // namespace

namespace platform {
renderer::pixel * frame() { return fb; }
void set_palette(const uint16_t *) {}
int num_views() { return 1; }
const view & view_of(int) {
	static const view v { 80, 60, 120, "HALF" };
	return v;
}
void show_view(int) {}
void sprites_ahead(const sprites::item *, int) {}
void frame_drawn() {}
void present() { clock_us += 33333; }
uint32_t actions() { return tick_no >= autopilot::ticks ? act_quit : 0; }
const char * help(int, bool) { return nullptr; }
uint32_t ticks() { return clock_us; }
uint32_t ticks_to_us(uint32_t t) { return t; }
uint8_t * texture_ram(uint32_t & size) {
	size = 0;
	return nullptr;
}
const uint8_t * resource_index() { return pack.data(); }
const uint8_t * load_resource(const resources::entry & e) { return pack.data() + e.offset; }
void free_resource(const uint8_t *) {}
uint32_t free_ram() { return UINT32_MAX; }
void fast_clock(bool) {}
int clock_mhz() { return 0; }
void play_music(const char *) {}
void play_voice(const char *) {}
void show_picture(const resources::image *, int) {}
} // namespace platform

int main(int argc, char ** argv) {
	if (argc != 4) {
		fprintf(stderr, "usage: %s MAP.bin HULLS.bin RESOURCES.res\n", argv[0]);
		return 2;
	}
	const std::vector<uint8_t> map = host::read_file(argv[1]), hulls = host::read_file(argv[2]);
	pack = host::read_file(argv[3]);
	// The climbs before the game, as on the GBA (check_gba.h).
	const bool walks = walk::init(map.data(), hulls.data());
	if (walks)
		climbs::all(map.data(), [](const char * line) { puts(line); });
	if (!walks || !game::init({ map.data(), hulls.data() })) {
		fprintf(stderr, "duel: a map or hull blob was rejected\n");
		return 1;
	}
	loop::drive(drive);
	while (loop::frame()) {
	}
	return 0;
}
