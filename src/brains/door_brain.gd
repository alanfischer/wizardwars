extends "door_brain_host.gd"
## A door, or a button: when it opens, how long it waits, when it shuts, and what it does when someone is in its way.
## One copy for every build: Godot runs this (src/entities/func_door_base.gd), and the native builds its
## C++ (native/wizardwars/door_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum State { AT_BOTTOM, GOING_UP, AT_TOP, GOING_DOWN }

const ANY_SIDE := -1  # of someone no team gate asks about

var state := State.AT_BOTTOM
# The map's keys.
var wait := 3.0  # at the top, till it shuts by itself; below 0, never
var damage := 0.0
var team_no := 0  # whom it opens to; 0, anyone
var named := false  # it has a targetname: something else opens it
var use_only := false
var no_auto_return := false
var always_returns := false  # a button: it comes back out after its wait, whatever no_auto_return says

var waiting := false
var wait_left := 0.0
var pending_flip := false  # a toggle that landed mid-move; applied once the door settles


## Whether it opens to a wizard of side.
func lets_in(side: int) -> bool:
	return team_no == 0 or side == ANY_SIDE or side == team_no


## Whether walking up to it opens it.
func opens_on_touch() -> bool:
	return not named and not use_only


## dt on.
func think(dt: float) -> void:
	if not waiting:
		return
	wait_left -= dt
	if wait_left <= 0.0:
		waiting = false
		if state == State.AT_TOP:
			close()


## Someone it lets in walked up to it or used it.
func work() -> void:
	if state == State.AT_TOP and no_auto_return:
		close()
	elif state == State.AT_BOTTOM:
		open()


## It was triggered. CBaseDoor::Use drops a toggle that lands mid-move, which is right for a player
## leaning on +use but wrong for a mover whose position IS the parity of the toggles it was sent
## (scripted: nobody can work it by hand). ww_monoliths' cap-point covers get one from each of two managers
## in the same frame when a point is retaken the instant its lockout expires; swallowing one leaves
## the cover inverted, raised over a point that is cappable, for the rest of the map. So the flip is
## remembered, and applied on settling. Two mid-move toggles cancel, exactly as they would have.
func toggle(scripted: bool) -> void:
	if state == State.AT_BOTTOM:
		open()
	elif state == State.AT_TOP and no_auto_return:
		close()
	elif scripted:
		pending_flip = not pending_flip


func open() -> void:
	waiting = false
	state = State.GOING_UP
	rise()


func close() -> void:
	waiting = false
	state = State.GOING_DOWN
	fall()


func hit_top() -> void:
	state = State.AT_TOP
	at_top()
	if pending_flip:
		pending_flip = false
		close()
	elif wait >= 0.0 and (always_returns or not no_auto_return):
		waiting = true
		wait_left = wait


## GoldSrc's DoorHitBottom fires no target: being triggered again is up to whoever does it.
func hit_bottom() -> void:
	state = State.AT_BOTTOM
	at_bottom()
	if pending_flip:
		pending_flip = false
		open()


## CBaseDoor::Blocked. Hurts whoever is in the way and turns back, with every other door of its targetname,
## so that a gang stays in phase. With a wait below 0 it would never come back, so it stays a crusher.
func blocked() -> void:
	if damage > 0.0:
		hurt_blocker(damage)
	if wait < 0.0:
		return
	reverse()
	reverse_gang()


func reverse() -> void:
	if state == State.GOING_DOWN:
		open()
	else:
		close()
