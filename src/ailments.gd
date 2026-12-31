@abstract
extends RefCounted
## What fire, poison and frost leave behind on one wizard: how long, how hard, and when it is over. Seconds.

enum Status { NONE, POISON, BURNING, FROSTED }  # GameConsts.StatusType's
enum Harm { PHYSICAL, FIRE, ICE, LIGHTNING, DEATH }  # and the first of GameConsts.DamageType's

const DOT_INTERVAL := 0.5
const DOT_DAMAGE := 1.0  # each interval, of the burn and of the poison: 2 a second
const BURN_TIME := 5.0
const POISON_LEAVES := 1.0  # it never kills: it is over with this much health left
const FROST_TIME := 1.0  # a hit's, on top of what is left of the last
const FROST_MOST := 4.0
const FROST_GRIP := 0.15  # of the ground's friction, and of what the feet can do on it

var poisoned := false  # till it is healed
var burn_left := 0.0
var frost_left := 0.0
var dot_wait := 0.0


## What a blow leaves behind, by what it hurts with: one of Status.
func left_by(harm: int) -> int:
	match harm:
		Harm.DEATH:
			return Status.POISON
		Harm.FIRE:
			return Status.BURNING
		Harm.ICE:
			return Status.FROSTED
	return Status.NONE


## Comes down with status, a hit's. This and each of these: true if it is new.
func fall_ill(status: int) -> bool:
	match status:
		Status.POISON:
			return poison()
		Status.BURNING:
			return burn()
		Status.FROSTED:
			return frost(FROST_TIME)
	return false


func poison() -> bool:
	var fresh := not poisoned
	poisoned = true
	return fresh


func burn() -> bool:
	var fresh := burn_left <= 0.0
	burn_left = BURN_TIME
	return fresh


func frost(seconds: float) -> bool:
	var fresh := frost_left <= 0.0
	frost_left += seconds
	if frost_left > FROST_MOST:
		frost_left = FROST_MOST
	return fresh


func has(status: int) -> bool:
	match status:
		Status.POISON:
			return poisoned
		Status.BURNING:
			return burn_left > 0.0
		Status.FROSTED:
			return frost_left > 0.0
	return false


func well() -> bool:
	return not poisoned and burn_left <= 0.0 and frost_left <= 0.0


func grip() -> float:
	return FROST_GRIP if frost_left > 0.0 else 1.0


## Over, by something else's doing. True if there was any.
func clear(status: int) -> bool:
	if not has(status):
		return false
	match status:
		Status.POISON:
			poisoned = false
		Status.BURNING:
			burn_left = 0.0
		Status.FROSTED:
			frost_left = 0.0
	return true


## A heal's, or death's.
func clear_all() -> void:
	poisoned = false
	burn_left = 0.0
	frost_left = 0.0
	dot_wait = 0.0


## dt on. rules: whether this is where it is decided, and not a client's own guess at its frost.
func think(dt: float, rules: bool) -> void:
	if rules and burn_left > 0.0:
		burn_left -= dt
		if burn_left <= 0.0:
			burn_left = 0.0
			ended(Status.BURNING)
	if frost_left > 0.0:
		frost_left -= dt
		if frost_left <= 0.0:
			frost_left = 0.0
			if rules:
				ended(Status.FROSTED)
	if not rules or (not poisoned and burn_left <= 0.0):
		if frost_left <= 0.0:
			dot_wait = 0.0
		return
	dot_wait += dt
	if dot_wait < DOT_INTERVAL:
		return
	dot_wait -= DOT_INTERVAL
	if burn_left > 0.0:
		hurt(DOT_DAMAGE)
	if not poisoned or not living():
		return
	var spare := life() - POISON_LEAVES
	if spare > DOT_DAMAGE:
		hurt(DOT_DAMAGE)
		return
	if spare > 0.0:
		hurt(spare)
	poisoned = false
	ended(Status.POISON)


# --- Each build's own ---

@abstract func hurt(damage: float) -> void
@abstract func life() -> float
@abstract func living() -> bool

## status is over by itself.
@abstract func ended(status: int) -> void
