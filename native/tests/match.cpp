// A match on the PC, with the autopilot (native/wizardwars/autopilot.h) at the keys and no screen: a
// line a second of how it goes, which a GBA's must equal (gba/Makefile's check).
//
//   match LEG RESOURCES.res MAP.bin HULLS.bin ...      (which of game.h's maps, and those in order)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "autopilot.h"
#include "climbs.h"
#include "host_file.h"

namespace {

std::vector<uint8_t> pack;
renderer::pixel fb[renderer::max_cells];
uint32_t clock_us = 0, tick_no = 0;

// The worlds made while a match was on: none, whoever dies or is put somewhere.
int worlds = 0;
bool playing = false;
uint32_t made = 0;

uint32_t drive() {
	worlds += playing && !game::choosing() && walk::generation() != made;
	playing = !game::choosing();
	made = walk::generation();
	if (tick_no % 20 == 0) {
		char line[240];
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
uint32_t actions() { return tick_no >= autopilot::ticks() ? act_quit : 0; }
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
	if (argc != 3 + 2 * game::num_maps || (autopilot::leg = atoi(argv[1])) < 0 || autopilot::leg >= autopilot::legs) {
		fprintf(stderr, "usage: %s LEG RESOURCES.res (MAP.bin HULLS.bin) x %d\n", argv[0], game::num_maps);
		return 2;
	}
	pack = host::read_file(argv[2]);
	std::vector<uint8_t> blobs[2 * game::num_maps];
	game::place places[game::num_maps];
	for (int i = 0; i < game::num_maps; i++) {
		blobs[2 * i] = host::read_file(argv[3 + 2 * i]);
		blobs[2 * i + 1] = host::read_file(argv[4 + 2 * i]);
		places[i] = { game::map_names[i], { blobs[2 * i].data(), blobs[2 * i + 1].data() } };
	}
	// The walks before the game, as on the GBA (check_gba.h).
	if (!climbs::on(places[autopilot::home_of(autopilot::leg)], [](const char * line) { puts(line); }) || !game::init(places, game::num_maps)) {
		fprintf(stderr, "match: a map or hull blob was rejected, or has too many brush entities\n");
		return 1;
	}
	game::theirs = wizards::FIRE;
	loop::drive(drive);
	while (loop::frame()) {
	}
	if (worlds) {
		fprintf(stderr, "match: THE WORLD WAS MADE ANEW %d TIMES IN THE MIDDLE OF A MATCH\n", worlds);
		return 1;
	}
	if (autopilot::leg == autopilot::bouts_leg) {
		int failed = tick_no < autopilot::ticks();
		static constexpr struct {
			int bit;
			const char * said;
			wizards::element whose; // it is to do so
		} marks[] = {
			{ 1 << ailments::POISON, ", poisoned", wizards::DEATH }, { 1 << ailments::BURNING, ", burnt", wizards::FIRE }, { 1 << ailments::FROSTED, ", froze", wizards::ICE },
			{ autopilot::a_bear, ", was a bear", wizards::EARTH }, { autopilot::bit, ", bit", wizards::EARTH }, { autopilot::ate, ", ate", wizards::DEATH },
			{ autopilot::rose, ", rose", wizards::WIND }, { autopilot::cracked, ", cracked the air", wizards::FIRE }, { autopilot::doubled, ", was two", wizards::WIND },
			{ autopilot::climbed, ", climbed", wizards::NATURE }, { autopilot::stung, ", stung", wizards::NATURE },
		};
		for (int e = 0; e < wizards::elements; e++) {
			const wizards::wizard & w = wizards::all[e];
			const autopilot::bout & b = autopilot::bouts[e];
			fprintf(stderr, "match: the %s did %d harm", w.name, b.harm / 1000);
			int should = 0; // nobody else's spells do any such thing
			for (const auto & m : marks) {
				fprintf(stderr, "%s", b.seen & m.bit ? m.said : "");
				should |= m.whose == e ? m.bit : 0;
			}
			failed |= !b.harm || b.seen != should;
			for (int i = 1; i < w.slots; i++)
				if (spells::here(w.carries[i])) {
					fprintf(stderr, ", cast %s %u", spells::name_of(w.carries[i]), b.casts[i]);
					failed |= !b.casts[i];
				}
			fprintf(stderr, "\n");
		}
		if (failed)
			fprintf(stderr, "match: THE BOUTS DID NOT GO AS THEY SHOULD\n");
		return failed;
	}
	int failed = tick_no < autopilot::ticks() || game::chosen() != (autopilot::leg + 1) % game::num_maps;
	const autopilot::tried & t = autopilot::after_match[autopilot::leg];
	fprintf(stderr, "match: %s:", game::map_names[autopilot::leg]);
	switch (autopilot::leg) {
	case game::wasteland:
		fprintf(stderr, " its button set off %u,", t.chained);
		failed |= t.chained != 5; // its five lines of talk
		break;
	case game::chasm:
		fprintf(stderr, " its walls went at tick %u, its first point was %s, its guard's comet %s, the pit %s,", t.walls_gone, t.taken ? "taken" : "not taken",
		    t.burnt ? "killed" : "missed", t.sent_back ? "sent you back" : "kept you");
		// Half a second, then two of the walltimer's 15 s: the map's own script says so.
		failed |= t.walls_gone < 600 || t.walls_gone > 620 || !t.taken || !t.burnt || !t.sent_back;
		break;
	case game::two_fort:
		fprintf(stderr, " its lift took you up %d units,", t.ridden);
		failed |= t.ridden < autopilot::a_climb;
		break;
	case game::checkmate:
		fprintf(stderr, " a chess piece took you %d units, and pushed you %d,", t.ridden, t.shoved);
		failed |= t.ridden < autopilot::a_ride || t.shoved < autopilot::a_shove;
		break;
	}
	// Checkmate has no pickups; the wasteland's falls are walls of its bases, not under anything.
	fprintf(stderr, " the pickup was %s, the fall %s, the flag got to step %d of %d\n", t.took ? "taken" : "not taken",
	    !t.dropped ? "not tried" : t.fell ? "deadly" : "not deadly", t.flag, autopilot::scored);
	failed |= !t.took && autopilot::leg != game::checkmate;
	failed |= autopilot::leg == game::chasm ? !t.fell : t.flag != autopilot::scored;
	if (failed)
		fprintf(stderr, "match: %s DID NOT GO AS IT SHOULD\n", game::map_names[autopilot::leg]);
	return failed;
}
