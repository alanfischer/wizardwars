// A trigger_hurt that is moved hurts whoever is where it is now, and nobody where it was; and put back, as before. Each of a
// map's: moved_hurts MAP.bin.
#include <stdio.h>

#include "host_file.h"
#include "hurts.h"

namespace chains {
void fire(const char *, int) {}
} // namespace chains

int main(int, char ** argv) {
	const std::vector<uint8_t> map = host::read_file(argv[1]);
	static hurts::all all;
	int tried = 0, fails = 0;
	triggers::find(map.data());
	for (int k = 0; k < triggers::count(); k++) {
		all.find();
		if (!all.is(k) || triggers::at(k).number("spawnflags") & ::hurt::SF_START_OFF)
			continue;
		// Whether one who stands there for two seconds is hurt, or healed, by k: with all the others out of the way, below the map.
		const uint8_t team = static_cast<uint8_t>(all.team_of(k) ? all.team_of(k) : 1);
		const auto hurts_at = [&](const int32_t pos[3]) {
			visitor v[1] = { { pos, team } };
			for (int ms = 0; ms < 2000; ms += 50)
				all.tick(50, v);
			return v[0].hurt + v[0].heal > 0;
		};
		int32_t here[3], there[3];
		const int32_t off[3] = { 9000 << 16, 500 << 16, -9000 * 65536 }, back[3] = {}; // where there are none
		middle_of(triggers::box_of(k).mins, triggers::box_of(k).maxs, here);
		for (int i = 0; i < 3; i++)
			there[i] = here[i] + off[i];
		const bool before = hurts_at(here) && !hurts_at(there);
		triggers::move(k, off);
		const bool moved = hurts_at(there);
		// Where it was, only if another is there too.
		triggers::set near;
		const reach r(here);
		triggers::touching(r.lo, r.hi, near);
		bool another = false;
		near.each([&](int i) { another = another || all.is(i); });
		const bool left = another || !hurts_at(here);
		triggers::move(k, back);
		const bool again = hurts_at(here) && !hurts_at(there);
		tried++;
		if (!before || !moved || !left || !again) {
			printf("trigger %d: before %d, moved %d, left %d, back %d\n", k, before, moved, left, again);
			fails++;
		}
	}
	printf("the trigger_hurts: %d of %d hurt where they are moved to, not where they were\n", tried - fails, tried);
	return fails || !tried;
}
