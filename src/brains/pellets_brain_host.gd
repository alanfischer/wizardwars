extends RefCounted
## What a shotgun spell's rules (pellets_brain.gd) ask of whoever casts it: PelletWeapon in Godot, a wizard in the
## native builds (native/wizardwars/duel.h).

var body


## Any number from -most to most.
func stray(most: float) -> float:
	return body.stray(most)


## One pellet, at once as far as reach along the aim, but for right and up of it a metre out: what it met is hurt. False if that
## was nothing that can be.
func pellet(right: float, up: float, reach: float, damage: float) -> bool:
	return body.pellet(right, up, reach, damage)


## Where that pellet met a wall, the first body within radius of it and in the open, hurt.
func splash(radius: float, damage: float) -> void:
	body.splash(radius, damage)
