@abstract
extends Weapon
## The necromancer's Grimfeast, on a body. Metres and seconds.

const COOLDOWN := 3.0
const MANA := 25.0
const RADIUS := 2.0


## True if there was one to eat.
func cast() -> bool:
	if not eat(RADIUS):
		return false
	feast()
	return true


# --- Each build's own ---

## The nearest body within radius and in the open is gone. False if there is none.
@abstract func eat(radius: float) -> bool

## The caster has all their health back, and as much over it as a spell can give.
@abstract func feast() -> void
