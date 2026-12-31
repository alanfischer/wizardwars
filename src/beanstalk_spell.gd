@abstract
extends "planter.gd"
## The beanstalk, as it is planted: it grows for as long as the trigger is held. Metres and seconds.

const COOLDOWN := 0.5  # a segment each
const MANA := 5.0
const HEALTH := 80.0  # a segment's: one gone is all of it
const MENDS := 5.0
const MENDS_EVERY := 1.0
const SEGMENT := 1.125  # 45 GS * 0.025
const TRUNK := 0.4  # as wide as it is, and as it can be climbed
const REACH := 0.8

var building := false  # the caster stands still for it


## Whether the press casts anything. Holding on always does.
func ready() -> bool:
	return building or not stands() or again()


func cast() -> void:
	if not building:
		if plant():
			building = true
			stand_still(true)
	elif not top_stands():
		let_go()
	elif not roof_within(SEGMENT):
		grow()


## The trigger, or the caster.
func let_go() -> void:
	if building:
		building = false
		stand_still(false)


# --- Each build's own ---

@abstract func stand_still(still: bool) -> void

## Whether the segment put there last still stands.
@abstract func top_stands() -> bool

## Whether the map is over the next segment's foot, no further than height.
@abstract func roof_within(height: float) -> bool
@abstract func grow() -> void
