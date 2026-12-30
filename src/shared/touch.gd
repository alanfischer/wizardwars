@abstract
extends "gate.gd"
## A trigger_multiple or trigger_once: whose touch fires it, and when again. Seconds.

const DEFAULT_WAIT := 0.2  # CTriggerMultiple::Spawn rewrites an absent or zero wait to this

# The map's keys.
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
	if not ready_again() or not lets_in(side_of):
		return false
	fired = true
	rest_left = wait
	fire()
	return true


# --- Each build's own ---

## Fires its target, set off by whoever touched it.
@abstract func fire() -> void
