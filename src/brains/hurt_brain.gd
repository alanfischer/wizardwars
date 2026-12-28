extends "hurt_brain_host.gd"
## A trigger_hurt: whom it hurts, and when. One copy for every build: Godot runs this
## (src/entities/trigger_hurt.gd), and the native builds its C++ (native/wizardwars/hurt_gen.h, made by
## extern/lite-godot/tools/gdsub.py). Seconds.

const NO_SIDE := -1  # of what has no team: it is hurt whoever it is for

var on := true
# The map's keys.
var team_no := 0  # whom it hurts; 0, everyone
var delay := 0.5  # from one time to the next

var left := 0.0  # till the next
var occupied := false  # someone was inside at the last, or has come in since: else there is nothing to do
var fired := false


func hurts(side_of: int) -> bool:
	return on and (team_no == 0 or side_of == NO_SIDE or side_of == team_no)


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
