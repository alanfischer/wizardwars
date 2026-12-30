extends RefCounted
## What the spells that go off at once in one place (burst_brain.gd) ask of their body, while it casts: a weapon's in Godot
## (src/weapons/flamelick_weapon.gd, updraft_weapon.gd, forceblast_weapon.gd), a wizard's in the native builds
## (native/wizardwars/duel.h).

var body


## Finds where the caster's aim meets something, reach at most, and goes off there.
func land(reach: float) -> void:
	body.land(reach)


## Hurts all there within radius, the caster too.
func hurt_near(damage: float, radius: float) -> void:
	body.hurt_near(damage, radius)


## Sets all there within radius going up and out, the caster too: at speed in the middle, less further out.
func lift(speed: float, radius: float) -> void:
	body.lift(speed, radius)


## The caster, on the way they are going, by speed.
func kick(speed: float) -> void:
	body.kick(speed)


## Shoves all but the caster within radius of them away, as lift does, shots and all, and hurts those it can.
func blow(speed: float, radius: float, damage: float) -> void:
	body.blow(speed, radius, damage)
