// The map's words, for the HUD: a message token's from the game's own table (messages_gen.h), or the text the
// map has itself, as GoalMessages.translate (godot/entities/goal_messages.gd) makes them. The font is upper case.
#pragma once
#include <string.h>

#include "messages_gen.h"

namespace words {

// raw's words into out, of size characters: who is "%s"'s.
inline void say(const char * raw, const char * who, char * out, int size) {
	if (*raw == '#')
		for (const messages::token & t : messages::tokens)
			if (strcmp(raw, t.name) == 0) {
				raw = t.words;
				break;
			}
	const bool token = *raw == '#'; // one the table hasn't
	raw += token;
	char * p = out, * const end = out + size - 1;
	auto put = [&](const char * s) {
		while (*s && p < end)
			*p++ = *s++;
	};
	auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
	while (*raw && p < end) {
		if (raw[0] == '\\' && raw[1] == 'n') {
			raw += 2;
			if (p > out && p[-1] != ' ')
				*p++ = ' ';
		} else if (raw[0] == '%' && raw[1] == 's') {
			raw += 2;
			put(who);
		} else if (lower(raw[0]) == 'f' && lower(raw[1]) == 'l' && lower(raw[2]) == 'a' && lower(raw[3]) == 'g') {
			raw += 4;
			put("grail"); // what the game calls it
		} else {
			*p++ = token && *raw == '_' ? ' ' : *raw;
			raw++;
		}
	}
	while (p > out && p[-1] == ' ')
		p--;
	*p = 0;
}

} // namespace words
