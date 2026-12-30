extends RefCounted
## What a fissure (fissure_brain.gd) asks of its body: Fissure in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


func show_widening() -> void:
	body.show_widening()


## The end of it, for all its caster's foes within radius too.
func go_off(damage: float, radius: float) -> void:
	body.go_off(damage, radius)
