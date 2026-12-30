@abstract
extends Node3D
## The phytomancer's thornplant: it grows, then shoots at whoever it sees, harder and further the more has been made of it; the
## biggest spits a spore after that. Metres and seconds.

const LEVELS := 3
const MENDS := 3.0
const MENDS_EVERY := 2.0
const TOUCH_EVERY := 1.0  # it pricks whoever touches it
const TOUCH_WIDE := 1.2  # or its foot, so far across and up
const TOUCH_HIGH := 1.4
const GROWS_FOR := 10.0  # its animations, where there is none to say so
const SHOOTS_FOR := 0.8
const FROM := 0.6  # over its foot: it sees and shoots from there
const LIFT := 0.4  # its push is up this much as it is away
const SIZE := 0.8  # its box, across and up
const HEIGHT := 1.2

var level := 0
var growing := true
var shooting := false
var wait := 0.0


func whole() -> float:
	match level:
		0:
			return 100.0
		1:
			return 200.0
	return 300.0


func damage() -> float:
	match level:
		0:
			return 13.0
		1:
			return 15.0
	return 20.0


func rests() -> float:
	match level:
		0:
			return 0.5
		1:
			return 0.375
	return 0.25


func reach() -> float:
	match level:
		0:
			return 12.8
		1:
			return 19.2
	return 22.4


func prick() -> float:
	match level:
		0:
			return 10.0
		1:
			return 11.0
	return 13.0


func push() -> float:
	match level:
		0:
			return 0.0
		1:
			return 3.0
	return 7.0


func think(dt: float) -> void:
	wait -= dt
	if wait > 0.0 or shooting or growing:
		return
	wait = rests()
	if find(reach()):
		shooting = true
		shoot(damage(), push(), level == LEVELS - 1)


## Its animations' ends.
func grown() -> void:
	growing = false


func shot() -> void:
	shooting = false


## As big as it gets, and whole; or not to be touched yet.
func wants_nothing() -> bool:
	return growing or (level == LEVELS - 1 and missing() <= 0.0)


func mendable() -> bool:
	return not growing and missing() > 0.0


## For a caster with so much mana: the next level, if that is cost or more; else what is missing of its health, a point of mana for
## a point. Returns what it took.
func tend(cost: float, mana: float) -> float:
	if growing:
		return 0.0
	if level < LEVELS - 1 and mana >= cost:
		level += 1
		growing = true
		shooting = false
		grow()
		return cost
	var by := missing()
	if by > mana:
		by = mana
	if by <= 0.0:
		return 0.0
	mend(by)
	return by


# --- Each build's own ---

## The nearest foe it sees within so far: false if there is none.
@abstract func find(within: float) -> bool

## At that one, at once: harm, a push so fast, and perhaps a spore on its way.
@abstract func shoot(harm: float, speed: float, spits: bool) -> void

## It is of its next level now, and whole.
@abstract func grow() -> void

## Of its health.
@abstract func missing() -> float

@abstract func mend(amount: float) -> void
