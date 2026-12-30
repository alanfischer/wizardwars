extends RefCounted
## What the seeking (homing_brain.gd) asks of what does it: HomingBehavior in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


## Whether whom it is after is still alive, and there.
func prey_lives() -> bool:
	return body.prey_lives()


## Looks for the nearest foe in sight, sees off at most: true if there is one, and it is after them now.
func find(sees: float) -> bool:
	return body.find(sees)


func found() -> void:
	body.found()


## Its flight, turned toward them, by so many degrees a second at most.
func turn(degrees: float, dt: float) -> void:
	body.turn(degrees, dt)
