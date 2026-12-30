@abstract
extends "set_off.gd"
## Something of the map's that is carried, item_tfgoal: a flag, a key, a ball. Who can take it, and how it goes home. Seconds.

const NO_TOUCH := 1.5  # from being dropped to when it can be taken again

# The map's keys.
var fixed := false  # a brush: it does what it is for where it is, and isn't carried
var pause := 0.0  # from being dropped to going home
var home_when_dropped := false  # at once
var remove_after_pause := false  # taken away then, rather than sent home
var home_after_pause := false  # and sent home after all
var home_when_removed := false  # whatever takes it away

var held := false
var moved := false  # not where it started
var untouched_left := 0.0
var lying := false  # dropped, till pause is over
var lie_left := 0.0
var going_home := false  # the next time it thinks
var quietly := false


## Whether walking into it would take it.
func touchable() -> bool:
	return by_touch and goal_state == GoalState.INACTIVE and untouched_left <= 0.0


## dt on.
func think(dt: float) -> void:
	if rest_left > 0.0:
		rest_left -= dt
	if untouched_left > 0.0:
		untouched_left -= dt
	if resetting:
		reset_left -= dt
		if reset_left <= 0.0:
			resetting = false
			if goal_state == GoalState.ACTIVE:  # one its own ops removed stays so till something restores it
				put_back()
	if pending:
		delay_left -= dt
		if delay_left <= 0.0:
			pending = false
			if there():
				set_off()
			else:
				goal_state = GoalState.INACTIVE  # whoever it was has gone
	if going_home:
		go_home(quietly)
	if lying:
		lie_left -= dt
		if lie_left <= 0.0:
			lying = false
			if remove_after_pause:
				remove(false)
				if home_after_pause:
					go_home(false)
			else:
				go_home(false)


func set_off() -> void:
	if fixed:
		resetting = wait > 0.0
		reset_left = wait
		give()
		set_open(false)
		return
	give()
	if there():  # else the map set it off with nobody to carry it
		goal_state = GoalState.ACTIVE
		held = true
		moved = true
		lying = false
		going_home = false
		set_open(false)
		set_shown(true)
		attach()


## Let go of, by whoever carried it dying or by the map: it lies where it is.
func drop() -> void:
	held = false
	goal_state = GoalState.INACTIVE
	lying = true
	lie_left = 0.0 if home_when_dropped else pause
	untouched_left = NO_TOUCH
	lay()
	set_open(true)


## Back where it started. quiet: nobody is told.
func go_home(quiet: bool) -> void:
	let_go()
	moved = false
	goal_state = GoalState.INACTIVE
	lying = false
	going_home = false
	untouched_left = 0.0
	place_home()
	set_shown(true)
	set_open(true)
	came_home(quiet)


## There to be taken again, where it is.
func put_back() -> void:
	let_go()
	goal_state = GoalState.INACTIVE
	set_shown(true)
	set_open(true)


## Taken away. by_wizard: by what one did, bringing it where it is wanted, say.
func remove(by_wizard: bool) -> void:
	let_go()
	goal_state = GoalState.REMOVED
	set_shown(false)
	set_open(false)
	gone()
	if home_when_removed:
		going_home = true
		quietly = by_wizard


func restore() -> void:
	if held:
		drop()
	goal_state = GoalState.INACTIVE
	set_shown(true)
	set_open(true)


func let_go() -> void:
	if held:
		held = false
		detach()


# --- Each build's own ---

## Whether they are still there to take it.
@abstract func there() -> bool

## They have it now.
@abstract func attach() -> void

## They don't any more: it stays where it is.
@abstract func detach() -> void

## They don't any more: it goes down to the ground under it.
@abstract func lay() -> void

## It has been taken away.
@abstract func gone() -> void

@abstract func place_home() -> void

## It is home: says so, unless quiet, and does what the map does then.
@abstract func came_home(quiet: bool) -> void
