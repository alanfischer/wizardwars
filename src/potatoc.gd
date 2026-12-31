@abstract
extends RefCounted
## PotatoC, the language of the maps' own scripts (potatoc entities). A port of the original's potatoc.cpp (Alan Fischer,
## 12/17/00), but it runs the text as it reads it, with no tree kept of it.  An expression is split at its loosest operator, the
## first of those. That is the original's order with one correction: there `<` and `>` were as loose as `&&` and `||`, so
## `x<-400&&y>-1200` read as `x < ((-400) && (y > -1200))`. ww_golem's spawn-group check is written exactly that way, and
## silently broke (blue spawned in its forward house from map load).  Two divergences from C remain, inherited and unexercised
## by any shipped map: `||` still ties with `&&` (`a&&b||c` groups as `a&&(b||c)`), and `==`/`!=` still bind tighter than
## `+`/`-` (`a+b==c` groups as `a+(b==c)`).

enum Op { NONE, EQUAL, UNEQUAL, TIMES, OVER, PLUS, MINUS, LESS, MORE, AND, OR, QUOTED, COMMA, ASSIGN, DECLARE }

# Letters, by number.
const SPACE := 32
const TAB := 9
const NEWLINE := 10
const RETURN := 13
const BANG := 33
const HASH := 35
const AMPERSAND := 38
const QUOTE := 39
const OPEN := 40
const CLOSE := 41
const STAR := 42
const PLUS_SIGN := 43
const COMMA_SIGN := 44
const MINUS_SIGN := 45
const SLASH := 47
const ZERO := 48
const NINE := 57
const COLON := 58
const SEMICOLON := 59
const LESS_SIGN := 60
const EQUALS := 61
const MORE_SIGN := 62
const BEGIN := 91
const END := 93
const BAR := 124

var rest := 0  # where what was read last ended
var split := 0  # where next_op() found its operator
# The argument read last, as run_function() has them.
var arg_text := 0
var arg_end := 0
var arg_number := 0


## The code made into the text: no spaces but in strings, and = as : where it assigns.
func clean() -> void:
	var in_quotes := false
	var was := 0
	var next := raw(0) if raw_length() > 0 else 0
	for i in range(raw_length()):
		var c := next
		next = raw(i + 1) if i + 1 < raw_length() else 0
		if c == QUOTE:
			in_quotes = not in_quotes
			keep(c)
		elif in_quotes:
			keep(c)
		elif c == EQUALS and was != BANG and was != EQUALS and next != EQUALS:
			keep(COLON)
		elif c != SPACE and c != TAB and c != NEWLINE and c != RETURN:
			keep(c)
		was = c


func run() -> int:
	return value(0, length(), true)


## What the text from at to end comes to, one statement after another; it stops where that is over, at rest. Unless
## live it only reads it, to find where it ends: a block whose condition doesn't hold.
func value(at: int, end: int, live: bool) -> int:
	var now := at
	var it := 0
	while now < end:
		var c := letter(now)
		if c == QUOTE:
			rest = past(find(now + 1, end, QUOTE), end)
			return 0
		if is_if(now, end):
			var met := value(now + 2, end, live) != 0 and live
			it = value(rest, end, met)
			if not met:
				it = 0
			now = rest
			continue
		if is_while(now, end):
			var top := now + 5
			it = 0
			while value(top, end, live) != 0 and live:
				it = value(rest, end, true)
			value(rest, end, false)
			now = rest
			continue
		if c == BEGIN or c == OPEN:
			var last := partner(now, end, c, END if c == BEGIN else CLOSE)
			if last < 0:
				rest = end
				return 0
			it = value(now + 1, last, true) if live else 0
			rest = last + 1
			return it
		var op := next_op(now, end)
		if op == Op.ASSIGN:
			var colon := split
			var stop := find(colon + 1, end, SEMICOLON)
			it = value(colon + 1, stop, live)
			if live:
				assign(now, colon, it)
			now = stop + 1 if stop < end else colon + 1
			if now >= end or letter(now) == END:
				rest = now
				return it
		elif op == Op.DECLARE:
			var stop_at := find(now, end, SEMICOLON)
			if live:
				declare(now + 1, stop_at)
			it = 0
			now = past(stop_at, end)
		elif op != Op.NONE and op != Op.QUOTED and op != Op.COMMA:
			return both(op, now, split, end, live)
		else:
			var open := find(now, end, OPEN)
			if open == end:
				rest = end
				return variable(now, end)
			var closed := partner(open, end, OPEN, CLOSE)
			if closed < 0:
				rest = end
				return 0
			it = invoke(now, open, closed) if live else 0
			now = closed + 1
			if now >= end or letter(now) != SEMICOLON:
				rest = now
				return it
			now += 1
	rest = now
	return it


## a op b: a from at, op at middle.
func both(op: Op, at: int, middle: int, end: int, live: bool) -> int:
	var right := middle + (2 if op == Op.EQUAL or op == Op.UNEQUAL or op == Op.AND or op == Op.OR else 1)
	if op == Op.OVER:
		var by := value(right, end, live)
		var after := rest
		var of := value(at, middle, live and by != 0)
		rest = after
		return 0 if by == 0 else quotient(of, by)
	var a := value(at, middle, live)
	var decided := (op == Op.AND and a == 0) or (op == Op.OR and a != 0)
	var b := value(right, end, live and not decided)
	match op:
		Op.EQUAL: return number(a == b)
		Op.UNEQUAL: return number(a != b)
		Op.LESS: return number(a < b)
		Op.MORE: return number(a > b)
		Op.AND: return number(a != 0 and b != 0)
		Op.OR: return number(a != 0 or b != 0)
		Op.PLUS: return a + b
		Op.MINUS: return a - b
		Op.TIMES: return a * b
	return 0


func number(so: bool) -> int:
	return 1 if so else 0


## The loosest operator before a ; or a (, the first of the loosest, and split where it is.
func next_op(at: int, end: int) -> Op:
	var best := Op.NONE
	for i in range(at, end):
		var c := letter(i)
		if c == SEMICOLON or c == OPEN:
			return best
		var op := op_of(c, letter(i + 1) if i + 1 < end else 0)
		if looseness(op) > looseness(best):
			best = op
			split = i
	return best


func op_of(c: int, next: int) -> Op:
	match c:
		HASH: return Op.DECLARE
		COLON: return Op.ASSIGN
		COMMA_SIGN: return Op.COMMA
		QUOTE: return Op.QUOTED
		LESS_SIGN: return Op.LESS
		MORE_SIGN: return Op.MORE
		PLUS_SIGN: return Op.PLUS
		MINUS_SIGN: return Op.MINUS
		STAR: return Op.TIMES
		SLASH: return Op.OVER
	if c == BAR and next == BAR:
		return Op.OR
	if c == AMPERSAND and next == AMPERSAND:
		return Op.AND
	if c == EQUALS and next == EQUALS:
		return Op.EQUAL
	if c == BANG and next == EQUALS:
		return Op.UNEQUAL
	return Op.NONE


func looseness(op: Op) -> int:
	match op:
		Op.EQUAL, Op.UNEQUAL: return 1
		Op.TIMES, Op.OVER, Op.PLUS, Op.MINUS: return 2
		Op.LESS, Op.MORE: return 3
		Op.AND, Op.OR: return 4
		Op.QUOTED: return 5
		Op.COMMA: return 6
		Op.ASSIGN: return 7
		Op.DECLARE: return 8
	return 0


## The function named from at to open, its arguments from there to closed: none, one or two.
func invoke(at: int, open: int, closed: int) -> int:
	if open + 1 == closed:
		return run_function(at, open, closed, closed, 0, closed, closed, 0)
	var comma := find(open + 1, closed, COMMA_SIGN)
	argument(open + 1, comma)
	var words := arg_text
	var words_end := arg_end
	var first := arg_number
	if comma == closed:
		return run_function(at, open, words, words_end, first, closed, closed, 0)
	argument(comma + 1, closed)
	return run_function(at, open, words, words_end, first, arg_text, arg_end, arg_number)


## A string, in brackets or not, or what it comes to.
func argument(at: int, end: int) -> void:
	var from := at
	var c := letter(at) if at < end else 0
	if (c == OPEN and partner(at, end, OPEN, CLOSE) > 0) or (c == BEGIN and partner(at, end, BEGIN, END) > 0):
		from = at + 1
	if from < end and letter(from) == QUOTE:
		arg_text = from + 1
		arg_end = find(from + 1, end, QUOTE)
		arg_number = 0
		return
	var it := value(at, end, true)
	arg_text = -1
	arg_end = -1
	arg_number = it


## A variable's value, or a number written out; 0 for anything else.
func variable(at: int, end: int) -> int:
	var here := place(at, end)
	if here >= 0:
		return read(here)
	var it := 0
	for i in range(at, end):
		if letter(i) < ZERO or letter(i) > NINE:
			return 0
		it = it * 10 + letter(i) - ZERO
	return it


func place(at: int, end: int) -> int:
	var mine := own(at, end)
	return mine if mine >= 0 else global(at, end)


## One that was never declared is this run's own, and lost with it.
func assign(at: int, end: int, to: int) -> void:
	var here := place(at, end)
	write(here if here >= 0 else add_own(at, end), to)


func declare(at: int, end: int) -> void:
	var here := own(at, end)
	write(here if here >= 0 else add_own(at, end), 0)


func is_if(at: int, end: int) -> bool:
	return at + 1 < end and letter(at) == 105 and letter(at + 1) == 102


func is_while(at: int, end: int) -> bool:
	return at + 4 < end and letter(at) == 119 and letter(at + 1) == 104 and letter(at + 2) == 105 and letter(at + 3) == 108 \
			and letter(at + 4) == 101


## Where c is next, from at; end if it isn't there.
func find(at: int, end: int, c: int) -> int:
	for i in range(at, end):
		if letter(i) == c:
			return i
	return end


func past(at: int, end: int) -> int:
	return at + 1 if at < end else end


## Where what opens at at is closed again; -1 if it isn't.
func partner(at: int, end: int, open: int, closing: int) -> int:
	var deep := 0
	for i in range(at, end):
		if letter(i) == open:
			deep += 1
		elif letter(i) == closing:
			deep -= 1
			if deep == 0:
				return i
	return -1


# --- Each build's own ---

## The code as the map has it, a letter's number at each place.
@abstract func raw(at: int) -> int

@abstract func raw_length() -> int

## Adds a letter to the text, the code cleaned.
@abstract func keep(letter_: int) -> void

## The text, a letter's number at each place.
@abstract func letter(at: int) -> int

@abstract func length() -> int

## This run's variable of that name, or a global one; -1 if there is none.
@abstract func own(at: int, end: int) -> int

@abstract func global(at: int, end: int) -> int

## A new one of this run's own, by that name.
@abstract func add_own(at: int, end: int) -> int

@abstract func read(named: int) -> int
@abstract func write(named: int, to: int) -> void

## a over b, toward zero. (Here, for GDScript warns of a whole division.)
@abstract func quotient(a: int, b: int) -> int

## The game's function of that name, with two arguments: each a string, from text to end, or with text -1 a number.
@abstract func run_function(at: int, end: int, text_1: int, end_1: int, number_1: int, text_2: int, end_2: int, number_2: int) -> int
