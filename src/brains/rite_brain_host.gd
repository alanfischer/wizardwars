extends RefCounted
## What the spells about a death (rite_brain.gd) ask of their body, while it casts: a weapon's in Godot
## (src/weapons/sacrifice_weapon.gd, grimfeast_weapon.gd), a wizard's in the native builds (native/wizardwars/duel.h).

var body


func show_ring() -> void:
	body.show_ring()


## How many foes are within radius of the caster: i in the next four is one of them.
func foes_near(radius: float) -> int:
	return body.foes_near(radius)


## Health for one of them, past their most, and an end to all that ails them.
func bless(i: int, health: float) -> void:
	body.bless(i, health)


func blind(i: int) -> void:
	body.blind(i)


func life_of(i: int) -> float:
	return body.life_of(i)


func wound(i: int, damage: float) -> void:
	body.wound(i, damage)


## The caster dies of it, and leaves a body.
func perish() -> void:
	body.perish()


## The nearest body within radius and in the open is gone. False if there is none.
func eat(radius: float) -> bool:
	return body.eat(radius)


## The caster has all their health back, and as much over it as a spell can give.
func feast() -> void:
	body.feast()
