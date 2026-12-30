extends RefCounted
## What the clone spell (clone_brain.gd) asks: ready() and cast() of the caster, think() of the likeness. CloneWeapon and WizardClone
## in Godot, a wizard and a struct in the native builds (native/wizardwars/duel.h).

var body


func on_ground() -> bool:
	return body.on_ground()


## Across the ground.
func speed() -> float:
	return body.speed()


## A likeness of the caster, the way they are going turned so many degrees to the left, and as fast.
func send(degrees: float) -> void:
	body.send(degrees)


## The caster's own way.
func turn(degrees: float) -> void:
	body.turn(degrees)


## The likeness on for dt seconds, through whatever is there.
func drift(dt: float) -> void:
	body.drift(dt)


func gone() -> void:
	body.gone()
