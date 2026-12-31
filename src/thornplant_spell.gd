@abstract
extends "planter.gd"
## The thornplant, as it is planted, and tended after that. What it does itself is thornplant.gd's. Metres and seconds.

const COOLDOWN := 1.0
const MANA := 75.0
const TENDS_FROM := 3.0  # this near it, and more or less looking at it
const TENDS_FACING := 0.5
const MENDS_FROM := 1.0  # to mend a hurt one a little mana does a little


## Whether the press casts anything.
func ready() -> bool:
	if not stands():
		return true
	if not tends():
		return again()
	if wants_nothing():
		warn()
		return false
	return true


## The mana it takes to cast at all, though it may then cost less.
func price() -> float:
	return MENDS_FROM if stands() and tends() and mendable() else MANA


## Returns what it cost.
func cast() -> float:
	if stands() and tends():
		warned_at = -1.0
		return tend(MANA)
	if plant():
		warned_at = -1.0
	return MANA


## Whether the caster is at their plant.
func tends() -> bool:
	return how_far() <= TENDS_FROM and facing() >= TENDS_FACING


# --- Each build's own ---

## From their feet to its foot, and the cosine of how far that is from their aim.
@abstract func how_far() -> float
@abstract func facing() -> float

## It is growing, or as big as it gets and whole.
@abstract func wants_nothing() -> bool

## It is hurt, and not growing.
@abstract func mendable() -> bool

## Makes the most of it that they can (thornplant.gd's tend); returns the mana that took.
@abstract func tend(cost: float) -> float
