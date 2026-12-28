// The maps' own scripts, their potatoc entities. What the language means is the game's own GDScript,
// src/brains/potatoc_brain.gd, as the C++ lite-godot's gdsub.py makes of it (potatoc_gen.h). This is its body, as
// potatoc.gd is in Godot: the text while it runs, and the variables. What the functions do is chains.h's.
#pragma once
#include <stdint.h>
#include <string.h>

#include "hud.h"
#include "map.h"
#include "potatoc_gen.h"

namespace scripts {

// What a function was given: a string, ended by a zero, or a number.
struct argument {
	const char * text; // null: a number
	int32_t number;

	// As a string, a number written out into num.
	const char * words(char (&num)[12]) const {
		return text ? text : hud::itoa(number, num);
	}
	int32_t whole() const {
		if (!text)
			return number;
		const char * s = text + (*text == '-');
		int32_t n = 0;
		for (; *s >= '0' && *s <= '9'; s++)
			n = n * 10 + (*s - '0');
		return *text == '-' ? -n : n;
	}
};

// Runs them, one inside another where one sets another off. Caller has call(name, argument, argument), the functions.
template <class Caller> class runner {
public:
	static constexpr int max_text = 3072, max_globals = 24, max_own = 8, max_pieces = 24;

	void begin(Caller * caller) {
		caller_ = caller;
		globals_ = own_ = own_from_ = from_ = to_ = 0;
		short_ = false;
		cleaned_ = nullptr;
		mind_.body = this;
	}
	// The variables e's "globals" names, shared by every script: 0 at the start.
	void declare(const map::entity & e) {
		const char * s = e.get("globals");
		while (*s) {
			const int n = static_cast<int>(strcspn(s, "; "));
			if (n && find(globals_at_, 0, globals_, s, n) < 0) {
				if (globals_ < max_globals)
					globals_at_[globals_++] = { s, n, 0 };
				else
					short_ = true;
			}
			s += n + (s[n] != 0);
		}
	}

	// e's code: "code", "code1", "code2" and so on, one after another.
	void run(const map::entity & e) {
		const int from = from_, to = to_, own_from = own_from_, own = own_;
		from_ = to_;
		own_from_ = own_;
		if (from_ == 0 && &e == cleaned_) {
			to_ = cleaned_length_; // it is still there: what a volume sets off runs again and again
		} else {
			read(e);
			if (from_ == 0) {
				cleaned_ = &e;
				cleaned_length_ = to_;
			}
		}
		mind_.run();
		from_ = from, to_ = to, own_from_ = own_from, own_ = own;
	}

	// Whether there wasn't the room for one, or for its variables.
	bool short_of_room() const { return short_; }
	template <class Mix> void hash(Mix mix) const {
		for (int i = 0; i < globals_; i++)
			mix(globals_at_[i].value);
	}

	// The brain's (potatoc_brain_host.gd).
	int32_t raw(int32_t at) {
		while (at < piece_[reading_].from)
			reading_--;
		while (reading_ + 1 < pieces_ && at >= piece_[reading_ + 1].from)
			reading_++;
		return static_cast<uint8_t>(piece_[reading_].code[at - piece_[reading_].from]);
	}
	int32_t raw_length() { return code_length_; }
	void keep(int32_t letter) {
		if (to_ < max_text)
			text_[to_++] = static_cast<char>(letter);
		else
			short_ = true;
	}
	int32_t letter(int32_t at) { return static_cast<uint8_t>(text_[from_ + at]); }
	int32_t length() { return to_ - from_; }
	int32_t own(int32_t at, int32_t end) { return find(own_at_, own_from_, own_, text_ + from_ + at, end - at); }
	int32_t global(int32_t at, int32_t end) {
		const int i = find(globals_at_, 0, globals_, text_ + from_ + at, end - at);
		return i < 0 ? -1 : i + max_own;
	}
	int32_t add_own(int32_t at, int32_t end) {
		if (own_ == max_own) {
			short_ = true;
			return max_own - 1;
		}
		own_at_[own_] = { text_ + from_ + at, end - at, 0 };
		return own_++;
	}
	int32_t read(int32_t v) { return v < max_own ? own_at_[v].value : globals_at_[v - max_own].value; }
	void write(int32_t v, int32_t to) { (v < max_own ? own_at_[v] : globals_at_[v - max_own]).value = to; }
	int32_t quotient(int32_t a, int32_t b) { return a / b; }
	int32_t run_function(int32_t at, int32_t end, int32_t text_1, int32_t end_1, int32_t number_1, int32_t text_2, int32_t end_2,
	    int32_t number_2) {
		char * const text = text_ + from_;
		// Each ended by a zero for as long as it runs: over the ( after the name, and the ' or ) after a string.
		const int32_t ends[3] = { end, text_1 < 0 ? end : end_1, text_2 < 0 ? end : end_2 };
		const char were[3] = { text[ends[0]], text[ends[1]], text[ends[2]] };
		for (int32_t e : ends)
			text[e] = 0;
		const int32_t it = caller_->call(text + at, argument { text_1 < 0 ? nullptr : text + text_1, number_1 },
		    argument { text_2 < 0 ? nullptr : text + text_2, number_2 });
		for (int i = 0; i < 3; i++)
			text[ends[i]] = were[i];
		return it;
	}

private:
	// e's code, cleaned, onto the end of the text.
	void read(const map::entity & e) {
		pieces_ = code_length_ = reading_ = 0;
		for (int i = 0; i < max_pieces; i++) {
			char key[16] = "code", num[12];
			if (i)
				strcpy(key + 4, hud::utoa(static_cast<uint32_t>(i), num));
			const char * code = e.get(key);
			if (const int n = static_cast<int>(strlen(code))) {
				piece_[pieces_++] = { code, code_length_ };
				code_length_ += n;
			}
		}
		mind_.clean();
	}

	struct variable {
		const char * name;
		int length;
		int32_t value;
	};
	struct piece {
		const char * code;
		int from;
	};
	static int find(const variable * in, int from, int to, const char * name, int n) {
		for (int i = from; i < to; i++)
			if (in[i].length == n && memcmp(in[i].name, name, static_cast<size_t>(n)) == 0)
				return i;
		return -1;
	}

	Caller * caller_ = nullptr;
	variable globals_at_[max_globals] {}, own_at_[max_own] {};
	piece piece_[max_pieces] {}; // of the code being cleaned
	int globals_ = 0, own_ = 0, own_from_ = 0; // own_from_: the run's own variables are from there
	int pieces_ = 0, code_length_ = 0, reading_ = 0;
	int from_ = 0, to_ = 0; // the text of the script that is running, in text_
	const map::entity * cleaned_ = nullptr; // whose text is at the start of text_
	int cleaned_length_ = 0;
	bool short_ = false;
	::potatoc::brain<runner> mind_;
	char text_[max_text] {};
};

} // namespace scripts
