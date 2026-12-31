@abstract
extends Weapon
## A staff's blow.

const COOLDOWN := 0.5
const DAMAGE := 30.0
const REACH := 1.6  # metres: 64 of GoldSrc's units


## True if it hit something.
func swing(reach: float, damage: float) -> bool:
	if not meets(reach):
		return false
	strike(damage)
	return true


# --- Each build's own ---

## Whether something, a wall or a body, is within range where the swinger aims.
@abstract func meets(reach: float) -> bool

## The blow lands on it.
@abstract func strike(damage: float) -> void
