extends RefCounted
## What a bolt's rules (bolt_brain.gd) ask of the bolt itself: Bolt in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


## On for dt seconds, straight; true if it met something, and it is there now.
func fly(dt: float) -> bool:
	return body.fly(dt)


## What it met, hurt, if it can be.
func strike(damage: float) -> void:
	body.strike(damage)


## The view of whom it met, rocked, if they are no friend.
func rock() -> void:
	body.rock()


## What it met, used, as if its caster had walked up to it.
func press() -> void:
	body.press()


## Its end against something, to see and hear.
func show_hit() -> void:
	body.show_hit()


func gone() -> void:
	body.gone()
