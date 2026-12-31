@abstract
extends "res://godot/entities/func_door_base.gd"
## A func_train: where it goes next along its corners, how fast, when it waits, and what setting it off does (GoldSrc's
## CFuncTrain). Metres and seconds.

enum Order { OFF, ON, TOGGLE }  # as TriggerSystem.Type has them

# The map's spawnflags, a train's and a corner's.
const SF_TRAIN_WAIT_RETRIGGER := 1
const SF_TRAIN_START_ON := 4
const SF_TRAIN_PASSABLE := 8
const SF_CORNER_WAIT_RETRIGGER := 1
const SF_CORNER_TELEPORT := 2
const SF_CORNER_FIRE_ONCE := 4

const NOWHERE := -1  # of a corner: there is none
const HURT_EVERY := 0.5

var holding := false  # it waits to be set off
var speed := 0.0
var crush := 0.0  # what it does to who is in its way

var corner := NOWHERE  # the one it is at, or is heading for
var rolling := false
var cut_short := false  # stopped on its way to corner, so that is where it goes next
var resting := false
var rest_left := 0.0
var hurt_left := 0.0  # till it hurts who is in its way again


## Onto its first corner, as the map begins.
func begin(first: int) -> void:
	corner = first
	if first != NOWHERE:
		put(first)


## Off from there, if nothing has to set it off.
func start() -> void:
	if corner != NOWHERE:
		advance()


## dt on.
func think(dt: float) -> void:
	if hurt_left > 0.0:
		hurt_left -= dt
	if not resting:
		return
	rest_left -= dt
	if rest_left <= 0.0:
		advance()


## CFuncTrain::Next: heads for the next corner. How fast is up to the one it leaves.
func advance() -> void:
	resting = false
	if holding:
		return
	var to := corner if cut_short else after(corner)
	cut_short = false
	if to == NOWHERE:
		return
	var leg := speed_from(corner)
	if leg != 0.0:
		speed = leg
	corner = to
	if teleports_to(to):
		put(to)
		arrive(false)
	else:
		rolling = true
		slide_to(to, speed)


## CFuncTrain::Wait: it is at its corner, having slid there or not. It says so, then waits or goes on.
func arrive(slid: bool) -> void:
	rolling = false
	reached(corner)
	if holds_at(corner) or holding:
		holding = true
		if slid:
			settle()
		return
	var left := wait_at(corner)
	if left <= 0.0:
		advance()
		return
	if slid:
		settle()
	resting = true
	rest_left = left


## CFuncTrain::Use.
func set_off(how: int) -> void:
	var go := holding
	if how == Order.ON:
		go = true
	elif how == Order.OFF:
		go = false
	if not go:
		holding = true
		resting = false
		if rolling:
			rolling = false
			cut_short = true
			halt()
			settle()
	elif not rolling:
		holding = false
		advance()


## Someone is in its way. It isn't a door: it never turns back.
func blocked() -> void:
	if crush <= 0.0 or hurt_left > 0.0:
		return
	hurt_left = HURT_EVERY
	hurt_blocker(crush)


# --- Each build's own ---

## The corner that one names as its next.
@abstract func after(at: int) -> int

## How fast it says to leave it, metres a second; 0, as fast as before.
@abstract func speed_from(at: int) -> float

## How long it says to wait there.
@abstract func wait_at(at: int) -> float

## Whether it says to wait there to be set off again.
@abstract func holds_at(at: int) -> bool

## Whether it is gone to at once, not slid to.
@abstract func teleports_to(at: int) -> bool

## Is put at it.
@abstract func put(at: int) -> void

## Sets off for it, so fast.
@abstract func slide_to(at: int, pace: float) -> void

## Stops where it is, on its way.
@abstract func halt() -> void

## Has come to rest: its sound.
@abstract func settle() -> void

## Is there: sets off what that says to.
@abstract func reached(at: int) -> void
