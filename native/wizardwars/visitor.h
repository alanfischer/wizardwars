// A wizard as the map's things see it (doors.h, goods.h), and what a tick of them does to it.
#pragma once
#include <stdint.h>

struct visitor {
	const int32_t * pos; // its box's centre
	uint8_t team; // 0: it isn't there, dead or flying
	bool took = false; // a pickup
	int32_t heal = 0, mana = 0, hurt = 0; // thousandths
};
constexpr int max_visitors = 8; // a bit each
