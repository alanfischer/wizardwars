// See game.h: what Wizard Wars does in lite-godot's frame loop, as app.h asks. On the GBA this file's
// variables are in EWRAM (gba.ld).
#include "game.h"

#include <string.h>

#include "app.h"
#include "hud.h"

namespace {

constinit ww::arena arena_now;
sprites::item shown[ww::arena::max_visible]; // this frame's sprites, for sprites_ahead()

const game::place * places;
int num_places;
int now; // the map loaded: the menu's, or the match's
bool in_menu;
uint32_t menu_ticks;

// Map i loaded, for the menu to show. False if its blob is rejected.
bool show(int i) {
	now = i;
	if (!loop::load(places[i].level))
		return false;
	loop::begin(nullptr);
	return true;
}

void open_menu() {
	in_menu = true;
	menu_ticks = 0;
	loop::begin(nullptr); // on its feet, at the map's start
}

// Whether wizard e has spell s, and is there.
bool has(wizards::element e, wizards::spell s) {
	for (int i = 0; e < wizards::elements && i < wizards::all[e].slots; i++)
		if (wizards::all[e].carries[i].is == s)
			return true;
	return false;
}

// Whether a sheet is one the match shows: the grail, the bot's body and yours, for a likeness of you, your hands, your plants and what flies or rolls. Their names are as
// wizards::wizard::sheet says, but in lower case.
bool shown_here(const char * name) {
	const auto starts = [name](const char * with) {
		const char * c = name;
		for (; *with; with++, c++)
			if (*c != *with && *c != *with + 32)
				return false;
		return *c == 0 || (*c >= '1' && *c <= '9');
	};
	const auto either = [](wizards::spell s) { return has(game::yours, s) || has(game::theirs, s); };
	if (starts("Skull") || starts("Bird") || starts("Stone"))
		return either(starts("Skull") ? wizards::SKULL : starts("Bird") ? wizards::BIRD : wizards::ROLLING_STONE);
	if (starts("Stalk") || starts("Thorn"))
		return has(game::yours, starts("Stalk") ? wizards::BEANSTALK : wizards::THORNPLANT);
	if (starts(wizards::bear.sheet))
		return has(game::yours, wizards::BEAR_SPELL);
	return starts("Grail") || starts(wizards::all[game::yours].sheet) || (game::theirs < wizards::elements && starts(wizards::all[game::theirs].sheet));
}

void play() {
	in_menu = false;
	loop::load_sheets(shown_here, anims::count);
	loop::begin(places[now].name);
	loop::show_help();
	arena_now.enter(places[now].level.map, game::yours, game::theirs);
}

} // namespace

namespace game {

bool init(const place * maps, int count) {
	places = maps;
	num_places = count;
	loop::start();
	if (!show(0))
		return false;
	open_menu();
	loop::started();
	return true;
}

const ww::arena & arena() { return arena_now; }
bool choosing() { return in_menu; }
int chosen() { return now; }
wizards::element yours = wizards::FIRE, theirs = wizards::elements;
void (*after_tick)() = nullptr;

} // namespace game

namespace app {

void tick() {
	if (loop::pressed() & platform::act_menu)
		open_menu();
	else
		arena_now.tick(walk::tick_us / 1000);
}
void attack() {} // the match has the trigger, held as well as pressed
void ticked() {
	if (game::after_tick)
		game::after_tick();
}

// The menu: the map to play, seen from its start, turning, and who.
bool screen() { return in_menu; }
void screen_tick(uint32_t pressed) {
	using namespace platform;
	menu_ticks++;
	const auto on = [pressed](uint32_t next, uint32_t before, int from, int of) {
		return (from + (pressed & next ? 1 : pressed & before ? of - 1 : 0)) % of;
	};
	game::yours = static_cast<wizards::element>(on(act_back, act_forward, game::yours, wizards::elements));
	game::theirs = static_cast<wizards::element>(on(act_strafe_right, act_strafe_left, game::theirs, wizards::elements + 1));
	const int to = on(act_turn_right, act_turn_left, now, num_places);
	if (to != now)
		show(to); // no blob of the ROM's is rejected: `make check` loads each
	else if (pressed & (act_rise | act_attack | act_fly))
		play();
}
void screen_frame(uint32_t) {
	renderer::pixel * const fb = platform::frame();
	renderer::camera c = renderer::get_camera(0);
	c.yaw = static_cast<int>(c.yaw + menu_ticks) & 1023;
	renderer::set_sky_time(menu_ticks);
	renderer::aim(c);
	platform::sprites_ahead(shown, 0);
	renderer::render(fb);
	platform::frame_drawn();
	const int rows = renderer::view_rows();
	char line[32];
	int middle = rows / 2 - 5;
	const char * const keys[] = { "LEFT RIGHT MAP  UP DOWN YOU", "L R AGAINST  A PLAY" };
#ifdef HUD_STRIP
	if (platform::has_strip()) {
		middle += 9;
		for (int i = 0; i < platform::strip_lines; i++)
			platform::strip_text(i, keys[i]);
	} else
#endif
	{
		hud::centred(fb, middle + 22, keys[0]);
		hud::centred(fb, middle + 33, keys[1]);
	}
	hud::centred(fb, middle - 32, "WIZARD WARS");
	hud::centred(fb, middle - 16, places[now].name);
	hud::cat(hud::cat(line, "YOU  "), wizards::all[game::yours].name);
	hud::centred(fb, middle - 4, line);
	hud::cat(hud::cat(line, "AGAINST  "), game::theirs < wizards::elements ? wizards::all[game::theirs].name : "NOBODY");
	hud::centred(fb, middle + 8, line);
	platform::present();
}

const sprites::item * sprites(const int32_t eye[3], int32_t a, int & n) {
	n = arena_now.visible(eye, a, shown);
	return shown;
}

int caption(caption::rows & out, int rows_max) { return arena_now.caption(out, rows_max); }

} // namespace app
