extends "touch_brain_host.gd"
## A trigger_multiple or trigger_once: whose touch fires it, and when again. One copy for every build: Godot runs
## this (src/entities/trigger_multiple.gd), and the native builds its C++ (native/wizardwars/touch_gen.h, made by
## extern/lite-godot/tools/gdsub.py). Seconds.

const ANY_SIDE := -1  # of someone no team gate asks about
const DEFAULT_WAIT := 0.2  # CTriggerMultiple::Spawn rewrites an absent or zero wait to this

# The map's keys.
var team_no := 0  # whose touch; 0, anyone's
var wait := DEFAULT_WAIT  # from one firing to the next, for everyone alike
var once := false

var fired := false
var rest_left := 0.0


func set_wait(seconds: float) -> void:
	wait = seconds if seconds > 0.0 else DEFAULT_WAIT


## Whether a touch would fire it, by anyone it is for. Asked every frame someone is inside, not once on the way
## in (CBaseTrigger::MultiTouch): what it fires can refuse the visit, as ww_chasm's points do while they are
## disarmed, and standing still has to try again.
func ready_again() -> bool:
	return rest_left <= 0.0 and not (once and fired)


## dt on.
func think(dt: float) -> void:
	if rest_left > 0.0:
		rest_left -= dt


## Someone of side is in it, or it was triggered itself. The team comes first, as in ActivateMultiTrigger: a touch
## by the wrong one costs nothing. True if it fired.
func work(side_of: int) -> bool:
	if not ready_again() or not (team_no == 0 or side_of == ANY_SIDE or side_of == team_no):
		return false
	fired = true
	rest_left = wait
	fire()
	return true
