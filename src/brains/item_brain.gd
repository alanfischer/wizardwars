extends "item_brain_host.gd"
## Something of the map's that is carried, item_tfgoal: a flag, a key, a ball. Who can take it, and how it
## goes home. One copy for every build: Godot runs this (src/entities/item_tfgoal.gd), and the native builds
## its C++ (native/wizardwars/item_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.

enum ItemState { INACTIVE, ACTIVE, REMOVED }  # goal_brain.gd's: INACTIVE is there to be taken, ACTIVE carried

const NO_TOUCH := 1.5  # from being dropped to when it can be taken again

var state := ItemState.INACTIVE
# The map's keys.
var team_no := 0  # who can take it; 0, anyone
var by_touch := true  # walking into it takes it
var fixed := false  # a brush: it does what it is for where it is, and isn't carried
var delay := 0.0  # from being set off to doing what it is for
var wait := 0.0  # till a fixed one is back; 0, never
var rest := 0.0  # from being taken to when it can be again
var pause := 0.0  # from being dropped to going home
var home_when_dropped := false  # at once
var remove_after_pause := false  # taken away then, rather than sent home
var home_after_pause := false  # and sent home after all
var home_when_removed := false  # whatever takes it away

var held := false
var moved := false  # not where it started
var pending := false  # set off, and hasn't done it yet
var delay_left := 0.0
var rest_left := 0.0
var untouched_left := 0.0
var resetting := false
var reset_left := 0.0
var lying := false  # dropped, till pause is over
var lie_left := 0.0
var going_home := false  # the next time it thinks
var quietly := false


## Whether it is for a wizard of side.
func is_for(side: int) -> bool:
	return team_no == 0 or side == team_no


## Whether walking into it would take it.
func touchable() -> bool:
	return by_touch and state == ItemState.INACTIVE and untouched_left <= 0.0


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
			if state == ItemState.ACTIVE:  # one its own ops removed stays so till something restores it
				put_back()
	if pending:
		delay_left -= dt
		if delay_left <= 0.0:
			pending = false
			if there():
				set_off()
			else:
				state = ItemState.INACTIVE  # whoever it was has gone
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


## Sets it off, by touch or by another goal; false if it can't be now.
func activate() -> bool:
	if state == ItemState.ACTIVE or rest_left > 0.0 or pending or not allowed():
		return false
	state = ItemState.ACTIVE
	rest_left = rest
	if delay != 0.0:
		pending = true
		delay_left = delay
	else:
		set_off()
	return true


func set_off() -> void:
	if fixed:
		resetting = wait > 0.0
		reset_left = wait
		give()
		set_open(false)
		return
	give()
	if there():  # else the map set it off with nobody to carry it
		state = ItemState.ACTIVE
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
	state = ItemState.INACTIVE
	lying = true
	lie_left = 0.0 if home_when_dropped else pause
	untouched_left = NO_TOUCH
	lay()
	set_open(true)


## Back where it started. quiet: nobody is told.
func go_home(quiet: bool) -> void:
	let_go()
	moved = false
	state = ItemState.INACTIVE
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
	state = ItemState.INACTIVE
	set_shown(true)
	set_open(true)


## Taken away. by_wizard: by what one did, bringing it where it is wanted, say.
func remove(by_wizard: bool) -> void:
	let_go()
	state = ItemState.REMOVED
	set_shown(false)
	set_open(false)
	gone()
	if home_when_removed:
		going_home = true
		quietly = by_wizard


func restore() -> void:
	if held:
		drop()
	state = ItemState.INACTIVE
	set_shown(true)
	set_open(true)


func let_go() -> void:
	if held:
		held = false
		detach()
