@abstract
extends "res://godot/entities/tf_goal_base.gd"
## What a goal and something carried have in common: when either can be set off, and that it may wait before it does what it is
## for (goal.gd, item.gd). Seconds.

var by_touch := true  # the map's: walking into it sets it off

var pending := false  # set off, and hasn't done it yet
var resetting := false
var delay_left := 0.0
var reset_left := 0.0
var rest_left := 0.0


## Sets it off, by touch or by another goal; false if it can't be now.
func activate() -> bool:
	if goal_state == GoalState.ACTIVE or rest_left > 0.0 or pending or not allowed():
		return false
	goal_state = GoalState.ACTIVE
	rest_left = rest
	if delay != 0.0:
		pending = true
		delay_left = delay
	else:
		set_off()
	return true


## Does what it is for.
@abstract func set_off() -> void
