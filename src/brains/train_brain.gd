extends "train_brain_host.gd"
## A func_train: where it goes next along its corners, how fast, when it waits, and what setting it off does
## (GoldSrc's CFuncTrain). One copy for every build: Godot runs this (src/entities/func_train.gd), and the native
## builds its C++ (native/wizardwars/train_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Order { OFF, ON, TOGGLE }  # as TriggerSystem.Type has them

const NOWHERE := -1  # of a corner: there is none
const HURT_EVERY := 0.5

var holding := false  # it waits to be set off
var speed := 0.0
var damage := 0.0

var corner := NOWHERE  # the one it is at, or is heading for
var rolling := false
var cut_short := false  # stopped on its way to corner, so that is where it goes next
var waiting := false
var wait_left := 0.0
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
	if not waiting:
		return
	wait_left -= dt
	if wait_left <= 0.0:
		advance()


## CFuncTrain::Next: heads for the next corner. How fast is up to the one it leaves.
func advance() -> void:
	waiting = false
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
	waiting = true
	wait_left = left


## CFuncTrain::Use.
func set_off(how: int) -> void:
	var go := holding
	if how == Order.ON:
		go = true
	elif how == Order.OFF:
		go = false
	if not go:
		holding = true
		waiting = false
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
	if damage <= 0.0 or hurt_left > 0.0:
		return
	hurt_left = HURT_EVERY
	hurt_blocker(damage)
