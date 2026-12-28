extends RefCounted
## What a staff's blow (staff_brain.gd) asks of the swing: Staff in Godot, a wizard in the native
## builds (native/wizardwars/duel.h).

var body


## Whether something, a wall or a body, is within range where the swinger aims.
func meets(reach: float) -> bool:
	return body.meets(reach)


## The blow lands on it.
func strike(damage: float) -> void:
	body.strike(damage)
