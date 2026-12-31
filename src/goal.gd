@abstract
extends "set_off.gd"
## A goal, info_tfgoal or i_t_g: who can set it off, when it does what it is for, and when it is back. A pickup is one. Seconds.


## Whether walking into it would set it off.
func touchable() -> bool:
	return by_touch and goal_state == GoalState.INACTIVE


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
			if goal_state == GoalState.ACTIVE:
				put_back()


func set_off() -> void:
	arm_reset()
	give()
	set_shown(false)  # C++: EF_NODRAW after activation
	set_open(false)


## GoldSrc reads a negative `wait` as "never reactivates": ww_december's flag pickups are wait -1 and rely on
## their group restore, not a timer, to come back.
func arm_reset() -> void:
	resetting = wait >= 0.0
	reset_left = wait


## There to be taken again.
func put_back() -> void:
	goal_state = GoalState.INACTIVE
	resetting = false
	set_shown(true)
	set_open(true)


func remove() -> void:
	goal_state = GoalState.REMOVED
	pending = false
	resetting = false
	set_shown(false)
	set_open(false)
