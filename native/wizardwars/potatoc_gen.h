// Made by lite-godot's tools/gdsub.py from src/brains/potatoc_brain.gd, whose host is src/brains/potatoc_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// PotatoC, the language of the maps' own scripts (potatoc entities). One copy for every build: Godot runs this
// (src/systems/potatoc.gd), and the native builds its C++ (native/wizardwars/potatoc_gen.h, made by
// extern/lite-godot/tools/gdsub.py). A port of the original's potatoc.cpp (Alan Fischer, 12/17/00), but it runs
// the text as it reads it, with no tree kept of it.
//
// An expression is split at its loosest operator, the first of those. That is the original's order with one
// correction: there `<` and `>` were as loose as `&&` and `||`, so `x<-400&&y>-1200` read as
// `x < ((-400) && (y > -1200))`. ww_golem's spawn-group check is written exactly that way, and silently broke
// (blue spawned in its forward house from map load).
//
// Two divergences from C remain, inherited and unexercised by any shipped map: `||` still ties with `&&`
// (`a&&b||c` groups as `a&&(b||c)`), and `==`/`!=` still bind tighter than `+`/`-` (`a+b==c` groups as `a+(b==c)`).
#pragma once
#include <stdint.h>

namespace potatoc {

enum Op : uint8_t {
	NONE = 0,
	EQUAL = 1,
	UNEQUAL = 2,
	TIMES = 3,
	OVER = 4,
	PLUS = 5,
	MINUS = 6,
	LESS = 7,
	MORE = 8,
	AND = 9,
	OR = 10,
	QUOTED = 11,
	COMMA = 12,
	ASSIGN = 13,
	DECLARE = 14,
};
constexpr int Op_size = 15;
constexpr const char * Op_names[] = { "NONE", "EQUAL", "UNEQUAL", "TIMES", "OVER", "PLUS", "MINUS", "LESS", "MORE", "AND", "OR", "QUOTED", "COMMA", "ASSIGN", "DECLARE" };

constexpr int32_t SPACE = 32;
constexpr int32_t TAB = 9;
constexpr int32_t NEWLINE = 10;
constexpr int32_t RETURN = 13;
constexpr int32_t BANG = 33;
constexpr int32_t HASH = 35;
constexpr int32_t AMPERSAND = 38;
constexpr int32_t QUOTE = 39;
constexpr int32_t OPEN = 40;
constexpr int32_t CLOSE = 41;
constexpr int32_t STAR = 42;
constexpr int32_t PLUS_SIGN = 43;
constexpr int32_t COMMA_SIGN = 44;
constexpr int32_t MINUS_SIGN = 45;
constexpr int32_t SLASH = 47;
constexpr int32_t ZERO = 48;
constexpr int32_t NINE = 57;
constexpr int32_t COLON = 58;
constexpr int32_t SEMICOLON = 59;
constexpr int32_t LESS_SIGN = 60;
constexpr int32_t EQUALS = 61;
constexpr int32_t MORE_SIGN = 62;
constexpr int32_t BEGIN = 91;
constexpr int32_t END = 93;
constexpr int32_t BAR = 124;

template <typename Host> struct PotatocBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	int32_t rest = 0; // where what was read last ended
	int32_t split = 0; // where next_op() found its operator
	int32_t arg_text = 0;
	int32_t arg_end = 0;
	int32_t arg_number = 0;

	// The code made into the text: no spaces but in strings, and = as : where it assigns.
	void clean() {
		bool in_quotes = false;
		int32_t was = 0;
		int32_t next = (this->raw_length() > 0 ? this->raw(0) : 0);
		for (int32_t i = 0, i_end = this->raw_length(); i < i_end; ++i) {
			int32_t c = next;
			next = (i + 1 < this->raw_length() ? this->raw(i + 1) : 0);
			if (c == QUOTE) {
				in_quotes = !in_quotes;
				this->keep(c);
			} else if (in_quotes) {
				this->keep(c);
			} else if (c == EQUALS && was != BANG && was != EQUALS && next != EQUALS) {
				this->keep(COLON);
			} else if (c != SPACE && c != TAB && c != NEWLINE && c != RETURN) {
				this->keep(c);
			}
			was = c;
		}
	}

	int32_t run() {
		return value(0, this->length(), true);
	}

	// What the text from at to end comes to, one statement after another; it stops where that is over, at rest. Unless
	// live it only reads it, to find where it ends: a block whose condition doesn't hold.
	int32_t value(int32_t at, int32_t end, bool live) {
		int32_t now = at;
		int32_t it = 0;
		while (now < end) {
			int32_t c = this->letter(now);
			if (c == QUOTE) {
				rest = past(find(now + 1, end, QUOTE), end);
				return 0;
			}
			if (is_if(now, end)) {
				bool met = value(now + 2, end, live) != 0 && live;
				it = value(rest, end, met);
				if (!met) {
					it = 0;
				}
				now = rest;
				continue;
			}
			if (is_while(now, end)) {
				int32_t top = now + 5;
				it = 0;
				while (value(top, end, live) != 0 && live) {
					it = value(rest, end, true);
				}
				value(rest, end, false);
				now = rest;
				continue;
			}
			if (c == BEGIN || c == OPEN) {
				int32_t last = partner(now, end, c, (c == BEGIN ? END : CLOSE));
				if (last < 0) {
					rest = end;
					return 0;
				}
				it = (live ? value(now + 1, last, true) : 0);
				rest = last + 1;
				return it;
			}
			Op op = next_op(now, end);
			if (op == Op::ASSIGN) {
				int32_t colon = split;
				int32_t stop = find(colon + 1, end, SEMICOLON);
				it = value(colon + 1, stop, live);
				if (live) {
					assign(now, colon, it);
				}
				now = (stop < end ? stop + 1 : colon + 1);
				if (now >= end || this->letter(now) == END) {
					rest = now;
					return it;
				}
			} else if (op == Op::DECLARE) {
				int32_t stop_at = find(now, end, SEMICOLON);
				if (live) {
					declare(now + 1, stop_at);
				}
				it = 0;
				now = past(stop_at, end);
			} else if (op != Op::NONE && op != Op::QUOTED && op != Op::COMMA) {
				return both(op, now, split, end, live);
			} else {
				int32_t open = find(now, end, OPEN);
				if (open == end) {
					rest = end;
					return variable(now, end);
				}
				int32_t closed = partner(open, end, OPEN, CLOSE);
				if (closed < 0) {
					rest = end;
					return 0;
				}
				it = (live ? invoke(now, open, closed) : 0);
				now = closed + 1;
				if (now >= end || this->letter(now) != SEMICOLON) {
					rest = now;
					return it;
				}
				now += 1;
			}
		}
		rest = now;
		return it;
	}

	// a op b: a from at, op at middle.
	int32_t both(Op op, int32_t at, int32_t middle, int32_t end, bool live) {
		int32_t right = middle + ((op == Op::EQUAL || op == Op::UNEQUAL || op == Op::AND || op == Op::OR ? 2 : 1));
		if (op == Op::OVER) {
			int32_t by = value(right, end, live);
			int32_t after = rest;
			int32_t of = value(at, middle, live && by != 0);
			rest = after;
			return (by == 0 ? 0 : this->quotient(of, by));
		}
		int32_t a = value(at, middle, live);
		bool decided = (op == Op::AND && a == 0) || (op == Op::OR && a != 0);
		int32_t b = value(right, end, live && !decided);
		switch (op) {
		case Op::EQUAL: {
			return number(a == b);
			break;
		}
		case Op::UNEQUAL: {
			return number(a != b);
			break;
		}
		case Op::LESS: {
			return number(a < b);
			break;
		}
		case Op::MORE: {
			return number(a > b);
			break;
		}
		case Op::AND: {
			return number(a != 0 && b != 0);
			break;
		}
		case Op::OR: {
			return number(a != 0 || b != 0);
			break;
		}
		case Op::PLUS: {
			return a + b;
			break;
		}
		case Op::MINUS: {
			return a - b;
			break;
		}
		case Op::TIMES: {
			return a * b;
			break;
		}
		default:
			break;
		}
		return 0;
	}

	int32_t number(bool so) {
		return (so ? 1 : 0);
	}

	// The loosest operator before a ; or a (, the first of the loosest, and split where it is.
	Op next_op(int32_t at, int32_t end) {
		Op best = Op::NONE;
		for (int32_t i = at, i_end = end; i < i_end; ++i) {
			int32_t c = this->letter(i);
			if (c == SEMICOLON || c == OPEN) {
				return best;
			}
			Op op = op_of(c, (i + 1 < end ? this->letter(i + 1) : 0));
			if (looseness(op) > looseness(best)) {
				best = op;
				split = i;
			}
		}
		return best;
	}

	Op op_of(int32_t c, int32_t next) {
		switch (c) {
		case HASH: {
			return Op::DECLARE;
			break;
		}
		case COLON: {
			return Op::ASSIGN;
			break;
		}
		case COMMA_SIGN: {
			return Op::COMMA;
			break;
		}
		case QUOTE: {
			return Op::QUOTED;
			break;
		}
		case LESS_SIGN: {
			return Op::LESS;
			break;
		}
		case MORE_SIGN: {
			return Op::MORE;
			break;
		}
		case PLUS_SIGN: {
			return Op::PLUS;
			break;
		}
		case MINUS_SIGN: {
			return Op::MINUS;
			break;
		}
		case STAR: {
			return Op::TIMES;
			break;
		}
		case SLASH: {
			return Op::OVER;
			break;
		}
		default:
			break;
		}
		if (c == BAR && next == BAR) {
			return Op::OR;
		}
		if (c == AMPERSAND && next == AMPERSAND) {
			return Op::AND;
		}
		if (c == EQUALS && next == EQUALS) {
			return Op::EQUAL;
		}
		if (c == BANG && next == EQUALS) {
			return Op::UNEQUAL;
		}
		return Op::NONE;
	}

	int32_t looseness(Op op) {
		switch (op) {
		case Op::EQUAL:
		case Op::UNEQUAL: {
			return 1;
			break;
		}
		case Op::TIMES:
		case Op::OVER:
		case Op::PLUS:
		case Op::MINUS: {
			return 2;
			break;
		}
		case Op::LESS:
		case Op::MORE: {
			return 3;
			break;
		}
		case Op::AND:
		case Op::OR: {
			return 4;
			break;
		}
		case Op::QUOTED: {
			return 5;
			break;
		}
		case Op::COMMA: {
			return 6;
			break;
		}
		case Op::ASSIGN: {
			return 7;
			break;
		}
		case Op::DECLARE: {
			return 8;
			break;
		}
		default:
			break;
		}
		return 0;
	}

	// The function named from at to open, its arguments from there to closed: none, one or two.
	int32_t invoke(int32_t at, int32_t open, int32_t closed) {
		if (open + 1 == closed) {
			return this->run_function(at, open, closed, closed, 0, closed, closed, 0);
		}
		int32_t comma = find(open + 1, closed, COMMA_SIGN);
		argument(open + 1, comma);
		int32_t words = arg_text;
		int32_t words_end = arg_end;
		int32_t first = arg_number;
		if (comma == closed) {
			return this->run_function(at, open, words, words_end, first, closed, closed, 0);
		}
		argument(comma + 1, closed);
		return this->run_function(at, open, words, words_end, first, arg_text, arg_end, arg_number);
	}

	// A string, in brackets or not, or what it comes to.
	void argument(int32_t at, int32_t end) {
		int32_t from = at;
		int32_t c = (at < end ? this->letter(at) : 0);
		if ((c == OPEN && partner(at, end, OPEN, CLOSE) > 0) || (c == BEGIN && partner(at, end, BEGIN, END) > 0)) {
			from = at + 1;
		}
		if (from < end && this->letter(from) == QUOTE) {
			arg_text = from + 1;
			arg_end = find(from + 1, end, QUOTE);
			arg_number = 0;
			return;
		}
		int32_t it = value(at, end, true);
		arg_text = -1;
		arg_end = -1;
		arg_number = it;
	}

	// A variable's value, or a number written out; 0 for anything else.
	int32_t variable(int32_t at, int32_t end) {
		int32_t here = place(at, end);
		if (here >= 0) {
			return this->read(here);
		}
		int32_t it = 0;
		for (int32_t i = at, i_end = end; i < i_end; ++i) {
			if (this->letter(i) < ZERO || this->letter(i) > NINE) {
				return 0;
			}
			it = it * 10 + this->letter(i) - ZERO;
		}
		return it;
	}

	int32_t place(int32_t at, int32_t end) {
		int32_t mine = this->own(at, end);
		return (mine >= 0 ? mine : this->global(at, end));
	}

	// One that was never declared is this run's own, and lost with it.
	void assign(int32_t at, int32_t end, int32_t to) {
		int32_t here = place(at, end);
		this->write((here >= 0 ? here : this->add_own(at, end)), to);
	}

	void declare(int32_t at, int32_t end) {
		int32_t here = this->own(at, end);
		this->write((here >= 0 ? here : this->add_own(at, end)), 0);
	}

	bool is_if(int32_t at, int32_t end) {
		return at + 1 < end && this->letter(at) == 105 && this->letter(at + 1) == 102;
	}

	bool is_while(int32_t at, int32_t end) {
		return at + 4 < end && this->letter(at) == 119 && this->letter(at + 1) == 104 && this->letter(at + 2) == 105 && this->letter(at + 3) == 108 && this->letter(at + 4) == 101;
	}

	// Where c is next, from at; end if it isn't there.
	int32_t find(int32_t at, int32_t end, int32_t c) {
		for (int32_t i = at, i_end = end; i < i_end; ++i) {
			if (this->letter(i) == c) {
				return i;
			}
		}
		return end;
	}

	int32_t past(int32_t at, int32_t end) {
		return (at < end ? at + 1 : end);
	}

	// Where what opens at at is closed again; -1 if it isn't.
	int32_t partner(int32_t at, int32_t end, int32_t open, int32_t closing) {
		int32_t deep = 0;
		for (int32_t i = at, i_end = end; i < i_end; ++i) {
			if (this->letter(i) == open) {
				deep += 1;
			} else if (this->letter(i) == closing) {
				deep -= 1;
				if (deep == 0) {
					return i;
				}
			}
		}
		return -1;
	}
};

// The host, as src/brains/potatoc_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t raw(int32_t at) { return body->raw(at); }
	int32_t raw_length() { return body->raw_length(); }
	void keep(int32_t letter_) { body->keep(letter_); }
	int32_t letter(int32_t at) { return body->letter(at); }
	int32_t length() { return body->length(); }
	int32_t own(int32_t at, int32_t end) { return body->own(at, end); }
	int32_t global(int32_t at, int32_t end) { return body->global(at, end); }
	int32_t add_own(int32_t at, int32_t end) { return body->add_own(at, end); }
	int32_t read(int32_t variable) { return body->read(variable); }
	void write(int32_t variable, int32_t value_) { body->write(variable, value_); }
	int32_t quotient(int32_t a, int32_t b) { return body->quotient(a, b); }
	int32_t run_function(int32_t at, int32_t end, int32_t text_1, int32_t end_1, int32_t number_1, int32_t text_2, int32_t end_2, int32_t number_2) { return body->run_function(at, end, text_1, end_1, number_1, text_2, end_2, number_2); }
};

// The script on a body: PotatocBrain<host<Body>>.
template <typename Body> using brain = PotatocBrain<host<Body>>;

} // namespace potatoc
