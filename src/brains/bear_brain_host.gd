extends RefCounted
## What being a bear (bear_brain.gd) asks of whoever is one: Player in Godot, a wizard in the native builds
## (native/wizardwars/duel.h).

var body


func mana_left() -> float:
	return body.mana_left()


## Takes so much mana, or what there is.
func drink_at_once(amount: float) -> void:
	body.drink_at_once(amount)


## The body, its speed and spells of a bear, or of a wizard; its health the same share of the new most as of the old.
func change(bear: bool) -> void:
	body.change(bear)
