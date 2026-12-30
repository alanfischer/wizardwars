extends RefCounted
## What the health of a thing (vitals_brain.gd) asks of it: HealthBehavior's in Godot, a plant's in the native builds
## (native/wizardwars/duel.h).

var body


## Its health is gone: once.
func felled() -> void:
	body.felled()
