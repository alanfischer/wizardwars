@abstract
extends RefCounted
## Which of what it carries a bot fights with. Metres.


## The spell for a foe so far off: of those it has the mana for, the one for the least range that will do, or else for the
## longest. 0, its staff, if there is none.
func choose(distance: float) -> int:
	var best := 0
	var best_range := 0.0
	for i in range(count()):
		var reach := range_of(i)
		if reach <= 0.0 or not affordable(i):
			continue
		if best_range <= 0.0 or (reach > best_range if best_range < distance else reach >= distance and reach < best_range):
			best = i
			best_range = reach
	return best


# --- Each build's own ---

@abstract func count() -> int

## From how far that one is good, 0 for one that is no use in a fight.
@abstract func range_of(i: int) -> float

@abstract func affordable(i: int) -> bool
