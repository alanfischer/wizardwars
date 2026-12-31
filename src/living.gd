extends RefCounted
## A wizard's health, and their way back from death. Seconds.

const OVERHEAL_DRAIN := 1  # a second, of what is over their own
const RESPAWNS_IN := 5.0  # after dying


## Their health once they are healed by amount: up to their own, whole, or by some spells half as much over.
func healed(health: float, whole: float, amount: float, over: bool) -> float:
	var most := whole
	if over:
		most = whole * 3 / 2
	if health >= most:
		return health
	if health + amount > most:
		return most
	return health + amount


## And dt later: what is over their own goes again.
func drained(health: float, whole: float, dt: float) -> float:
	if health <= whole:
		return health
	var left := health - OVERHEAL_DRAIN * dt
	if left < whole:
		return whole
	return left
