// See game.h: what Wizard Wars does in lite-godot's frame loop, as app.h asks. On the GBA this file's
// variables are in EWRAM (gba.ld).
#include "game.h"

#include "app.h"

namespace {

constinit duel::arena duel_now;
sprites::item shown[duel::arena::max_visible]; // this frame's sprites, for sprites_ahead()

bool every(const char *) { return true; }

} // namespace

namespace game {

bool init(const loop::level & map) {
	loop::start();
	loop::show_help();
	if (!loop::load(map))
		return false;
	loop::load_sheets(every, anims::count);
	loop::begin("WASTELAND");
	duel_now.enter();
	loop::started();
	return true;
}

const duel::arena & arena() { return duel_now; }
void (*after_tick)() = nullptr;

} // namespace game

namespace app {

void tick() { duel_now.tick(walk::tick_us / 1000); }
void attack() {} // the duel has the trigger, held as well as pressed
void ticked() {
	if (game::after_tick)
		game::after_tick();
}

bool screen() { return false; }
void screen_tick(uint32_t) {}
void screen_frame(uint32_t) {}

const sprites::item * sprites(const int32_t eye[3], int32_t a, int & n) {
	n = duel_now.visible(eye, a, shown);
	return shown;
}

int caption(caption::rows & out, int rows_max) { return duel_now.caption(out, rows_max); }

} // namespace app
