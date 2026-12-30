extends RefCounted
## What planting (planter_brain.gd) asks of whoever does it: BeanstalkWeapon and ThornplantWeapon in Godot, a wizard in the native
## builds (native/wizardwars/duel.h). The plant is the one of theirs that the spell is for.

var body


## Seconds, on any clock that is past 0.
func now() -> float:
	return body.now()


## Whether they have one already.
func stands() -> bool:
	return body.stands()


func warn() -> void:
	body.warn()


func take_down() -> void:
	body.take_down()


## A new one ahead of them; false if there is no ground there.
func plant() -> bool:
	return body.plant()


func stand_still(still: bool) -> void:
	body.stand_still(still)


## Whether the segment put there last still stands.
func top_stands() -> bool:
	return body.top_stands()


## Whether the map is over the next segment's foot, no further than height.
func roof_within(height: float) -> bool:
	return body.roof_within(height)


func grow() -> void:
	body.grow()


## From their feet to its foot, and the cosine of how far that is from their aim.
func how_far() -> float:
	return body.how_far()


func facing() -> float:
	return body.facing()


## It is growing, or as big as it gets and whole.
func wants_nothing() -> bool:
	return body.wants_nothing()


## It is hurt, and not growing.
func mendable() -> bool:
	return body.mendable()


## Makes the most of it that they can (thornplant_brain.gd's tend); returns the mana that took.
func tend(cost: float) -> float:
	return body.tend(cost)
