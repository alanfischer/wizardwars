// See game.h: what Wizard Wars does in lite-godot's frame loop, as app.h asks. On the GBA this file's
// variables are in EWRAM (gba.ld).
#include "game.h"

#include <string.h>

#include "app.h"
#include "hud.h"

namespace {

constinit duel::arena duel_now;
sprites::item shown[duel::arena::max_visible]; // this frame's sprites, for sprites_ahead()

const game::place * places;
int num_places;
int now; // the map loaded: the menu's, or the duel's
bool in_menu;
uint32_t menu_ticks;

bool every(const char *) { return true; }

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

void play() {
	in_menu = false;
	loop::begin(places[now].name);
	loop::show_help();
	duel_now.enter(places[now].level.map);
}

void centred(renderer::pixel * fb, int y, const char * line) {
	hud::text(fb, (hud::columns - static_cast<int>(strlen(line)) * 4) / 2, y, line);
}

} // namespace

namespace game {

bool init(const place * maps, int count) {
	places = maps;
	num_places = count;
	loop::start();
	if (!show(0))
		return false;
	loop::load_sheets(every, anims::count);
	open_menu();
	loop::started();
	return true;
}

const duel::arena & arena() { return duel_now; }
bool choosing() { return in_menu; }
int chosen() { return now; }
void (*after_tick)() = nullptr;

} // namespace game

namespace app {

void tick() {
	if (loop::pressed() & platform::act_menu)
		open_menu();
	else
		duel_now.tick(walk::tick_us / 1000);
}
void attack() {} // the duel has the trigger, held as well as pressed
void ticked() {
	if (game::after_tick)
		game::after_tick();
}

// The menu: the map to play, seen from its start, turning.
bool screen() { return in_menu; }
void screen_tick(uint32_t pressed) {
	using namespace platform;
	menu_ticks++;
	const int step = pressed & (act_turn_right | act_strafe_right) ? 1 : pressed & (act_turn_left | act_strafe_left) ? num_places - 1 : 0;
	if (step)
		show((now + step) % num_places); // no blob of the ROM's is rejected: `make check` loads each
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
	centred(fb, 8, "WIZARD WARS");
	centred(fb, rows / 2 - 5, places[now].name);
	centred(fb, rows - 28, "LEFT RIGHT  ANOTHER MAP");
	centred(fb, rows - 14, "A PLAY  SELECT START BACK");
	platform::present();
}

const sprites::item * sprites(const int32_t eye[3], int32_t a, int & n) {
	n = duel_now.visible(eye, a, shown);
	return shown;
}

int caption(caption::rows & out, int rows_max) { return duel_now.caption(out, rows_max); }

} // namespace app
