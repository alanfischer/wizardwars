@abstract
extends Weapon
## The archmage's comet, as it is cast: whom it is for. What the comet does is comet.gd's. Metres and seconds.

const COOLDOWN := 3.0
const MANA := 45.0
const REACH := 102.4  # 4096 GS * 0.025
const FACING := 0.25  # they have to be this well before the caster: the cosine of how far to a side


## Whom it is for, of all there are, or -1. The one most nearly in the middle of the caster's view, not the nearest.
func pick() -> int:
	var best := -1
	var most := FACING
	for i in range(foes()):
		if how_far(i) <= REACH and facing(i) > most and in_sight(i):
			most = facing(i)
			best = i
	return best


# --- Each build's own ---

## How many the caster could send it after: i in the next three is one of them.
@abstract func foes() -> int

@abstract func how_far(i: int) -> float

## 1 for one right in the middle of the caster's view, 0 for one to a side: a cosine.
@abstract func facing(i: int) -> float

## Whether the map isn't in the way.
@abstract func in_sight(i: int) -> bool
