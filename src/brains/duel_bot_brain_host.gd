extends RefCounted
## What the duelling bot (duel_bot_brain.gd) sees and does: its wizard in the native builds
## (native/wizardwars/duel.h).

var body


## Whether its foe is alive and in plain view.
func foe_seen() -> bool:
	return body.foe_seen()


## Whether the foe has made themselves invisible.
func foe_hidden() -> bool:
	return body.foe_hidden()


## How far off the foe is, metres.
func foe_distance() -> float:
	return body.foe_distance()


## Whether it has a spell, and the mana for it.
func can_cast() -> bool:
	return body.can_cast()


## Whether that spell bursts, and hurts its caster too.
func bursts() -> bool:
	return body.bursts()


## From how far that spell is good, metres (Weapon.bot_range).
func spell_range() -> float:
	return body.spell_range()


## Turns toward the foe, or where it last saw them.
func face(dt: float) -> void:
	body.face(dt)


## Whether it faces them.
func faced() -> bool:
	return body.faced()


## Walks: ahead 1, 0 or -1, and side 1 to its right, 0 or -1.
func go(ahead: int, side: int) -> void:
	body.go(ahead, side)


## Holds its staff (0) or its spell (1), the trigger down or not.
func hold(weapon: int, down: bool) -> void:
	body.hold(weapon, down)


## A number from 0 to n - 1.
func roll(n: int) -> int:
	return body.roll(n)
