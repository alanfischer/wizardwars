extends RefCounted
## What a fireball's rules (fireball_brain.gd) ask of the ball itself: Fireball in Godot, a struct in
## the native builds (native/wizardwars/duel.h).

var body


## On for dt seconds, straight; true if it met something, and it is there now.
func fly(dt: float) -> bool:
	return body.fly(dt)


## Its burst, to see and hear.
func show_burst() -> void:
	body.show_burst()


## Everyone in the open within radius of it, its caster too, thrown away from it: at speed right
## beside it, less the further off, nothing at radius.
func push_out(speed: float, radius: float) -> void:
	body.push_out(speed, radius)


## The same people hurt, all of them alike.
func hurt_near(damage: float, radius: float) -> void:
	body.hurt_near(damage, radius)


func gone() -> void:
	body.gone()
