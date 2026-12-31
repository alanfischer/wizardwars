@abstract
extends "gate.gd"
## A trigger_hurt: whom it hurts, and when. Seconds.

const SF_START_OFF := 1  # of the map's spawnflags
const DEFAULT_DAMAGE := 10.0
const DEFAULT_DELAY := 0.5

var on := true
# The map's keys.
var delay := DEFAULT_DELAY  # from one time to the next

var left := 0.0  # till the next
var occupied := false  # someone was inside at the last, or has come in since: else there is nothing to do
var fired := false


func set_delay(seconds: float) -> void:
	delay = seconds if seconds > 0.0 else DEFAULT_DELAY


func hurts(side_of: int) -> bool:
	return on and lets_in(side_of)


## who has just come in: hurt at once.
func enter(who: int) -> void:
	if not on:
		return
	occupied = true
	if alive(who) and hurts(side(who)):
		harm(who, true)
		left = delay  # so that it isn't again right after


## The last of them has gone.
func empty() -> void:
	fired = false


## dt on.
func think(dt: float) -> void:
	if not on or not occupied:
		return
	left -= dt
	if left > 0.0:
		return
	left = delay
	occupied = false
	var hit := false
	var many := inside()
	for i in range(many):
		occupied = true
		if alive(i) and hurts(side(i)) and harm(i, false):
			hit = true
	if hit and not fired:
		fired = true
		fire()


## Turned on or off by its trigger.
func toggle() -> void:
	on = not on
	occupied = on  # there may be: the next think looks


# --- Each build's own ---

## How many are inside it.
@abstract func inside() -> int

@abstract func alive(who: int) -> bool

## The team who is on, or ANY_SIDE for what has none: it is hurt whoever it is for.
@abstract func side(who: int) -> int

## Hurts who, or heals: false if it can't be. On entering, or as it stays.
@abstract func harm(who: int, entering: bool) -> bool

## Fires its target.
@abstract func fire() -> void
