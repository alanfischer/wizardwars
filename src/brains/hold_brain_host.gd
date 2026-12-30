extends RefCounted
## What a held spell's mana (hold_brain.gd) asks of whoever holds it: Player in Godot, a wizard in the native builds
## (native/wizardwars/duel.h).

var body


func mana_left() -> float:
	return body.mana_left()


## Takes dt seconds' worth, at so much a second, of what there is.
func drink(rate: float, dt: float) -> void:
	body.drink(rate, dt)


## There is none left: the spell is over, till the trigger is pressed anew.
func ran_dry() -> void:
	body.ran_dry()
