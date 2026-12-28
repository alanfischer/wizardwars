extends RefCounted
## What the maps' scripting language (potatoc_brain.gd) asks of its body: PotatoC in Godot, a script of a map's in
## the native builds (native/wizardwars/scripts.h). The body holds the text and the variables, and has the
## functions a script can call. A piece of the text, a name or a string, is from a place in it to another, the
## second not in it. A variable goes by a number of the body's, from 0.

var body
var text := PackedByteArray()  # here, not the body's, for it is read a letter at a time


## The code as the map has it, a letter's number at each place.
func raw(at: int) -> int:
	return body.raw(at)


func raw_length() -> int:
	return body.raw_length()


## Adds a letter to the text, the code cleaned.
func keep(letter_: int) -> void:
	text.append(letter_)


## The text, a letter's number at each place.
func letter(at: int) -> int:
	return text[at]


func length() -> int:
	return text.size()


## This run's variable of that name, or a global one; -1 if there is none.
func own(at: int, end: int) -> int:
	return body.own(at, end)


func global(at: int, end: int) -> int:
	return body.global(at, end)


## A new one of this run's own, by that name.
func add_own(at: int, end: int) -> int:
	return body.add_own(at, end)


func read(variable: int) -> int:
	return body.read(variable)


func write(variable: int, value_: int) -> void:
	body.write(variable, value_)


## a over b, toward zero. (Here, for GDScript warns of a whole division.)
func quotient(a: int, b: int) -> int:
	return body.quotient(a, b)


## The game's function of that name, with two arguments: each a string, from text to end, or with text -1 a number.
func run_function(at: int, end: int, text_1: int, end_1: int, number_1: int, text_2: int, end_2: int, number_2: int) -> int:
	return body.run_function(at, end, text_1, end_1, number_1, text_2, end_2, number_2)
