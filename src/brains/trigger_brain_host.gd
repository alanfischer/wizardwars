extends RefCounted
## What the trigger (trigger_brain.gd) asks of whoever holds it. FireControl answers in Godot; the
## native builds' wizards answer in C++ (native/wizardwars/duel.h), from the host gdsub writes of this.

var body


## Whether there is a weapon to fire.
func armed() -> bool:
	return body.armed()


## Whether the weapon charges while held, and fires on its release.
func charges() -> bool:
	return body.charges()


## Whether it fires again and again while held.
func repeats() -> bool:
	return body.repeats()


## How long after a shot the next can come.
func rest_ms() -> int:
	return body.rest_ms()


## One shot: a trigger_brain.gd Shot.
func pull(secondary: bool, charge: float) -> int:
	return body.pull(secondary, charge)


## Starts charging; false if it can't.
func charge_up() -> bool:
	return body.charge_up()


## The charge to fire with; below 0 if there was none.
func charge_down() -> float:
	return body.charge_down()


## A repeating weapon's hold is over.
func hold_over() -> void:
	body.hold_over()
