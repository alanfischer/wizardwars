extends "goal_brain_host.gd"
## A goal, info_tfgoal or i_t_g: who can set it off, when it does what it is for, and when it is back. A
## pickup is one. One copy for every build: Godot runs this (src/entities/info_tfgoal.gd), and the native
## builds its C++ (native/wizardwars/goal_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.

enum GoalState { INACTIVE, ACTIVE, REMOVED }  # INACTIVE is there to be taken

var state := GoalState.INACTIVE
# The map's keys.
var team_no := 0  # whom it is for; 0, anyone
var by_touch := true  # walking into it sets it off
var delay := 0.0  # from being set off to doing what it is for
var wait := 0.0  # till it is back; below 0, never
var rest := 0.0  # from being set off to when it can be again

var pending := false  # set off, and hasn't done it yet
var delay_left := 0.0
var resetting := false
var reset_left := 0.0
var rest_left := 0.0


## Whether it is for a wizard of side.
func is_for(side: int) -> bool:
	return team_no == 0 or side == team_no


## Whether walking into it would set it off.
func touchable() -> bool:
	return by_touch and state == GoalState.INACTIVE


## dt on.
func think(dt: float) -> void:
	if rest_left > 0.0:
		rest_left -= dt
	if pending:
		delay_left -= dt
		if delay_left <= 0.0:
			pending = false
			arm_reset()
			give()
			set_open(false)
			return
	if resetting:
		reset_left -= dt
		if reset_left <= 0.0:
			resetting = false
			# Only an ACTIVE goal resets. One whose own ops removed it (a flag pickup that removes its own group)
			# must stay REMOVED until something restores it, or this hands it straight back: a stand with no flag
			# model that still gives you the flag.
			if state == GoalState.ACTIVE:
				put_back()


## Sets it off, by touch or by another goal; false if it can't be now.
func activate() -> bool:
	if state == GoalState.ACTIVE or rest_left > 0.0 or pending or not allowed():
		return false
	state = GoalState.ACTIVE
	rest_left = rest
	if delay != 0.0:
		pending = true
		delay_left = delay
	else:
		arm_reset()
		give()
		set_shown(false)  # C++: EF_NODRAW after activation
		set_open(false)
	return true


## GoldSrc reads a negative `wait` as "never reactivates": ww_december's flag pickups are wait -1 and rely on
## their group restore, not a timer, to come back.
func arm_reset() -> void:
	resetting = wait >= 0.0
	reset_left = wait


## There to be taken again.
func put_back() -> void:
	state = GoalState.INACTIVE
	resetting = false
	set_shown(true)
	set_open(true)


func remove() -> void:
	state = GoalState.REMOVED
	pending = false
	resetting = false
	set_shown(false)
	set_open(false)
