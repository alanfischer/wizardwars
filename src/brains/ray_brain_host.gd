extends RefCounted
## What the spells that are a beam (ray_brain.gd) ask of their body, while it casts: a weapon's in Godot (src/weapons/ray_weapon.gd,
## lightningbolt_weapon.gd), a wizard's in the native builds (native/wizardwars/duel.h).

var body


## Hurts whom the beam met, as harm of the beam's kind.
func strike(damage: float) -> void:
	body.strike(damage)


## Heals them.
func mend(health: float) -> void:
	body.mend(health)


## Heals the caster.
func feed(health: float) -> void:
	body.feed(health)
