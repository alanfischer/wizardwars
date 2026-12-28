class_name TriggerRelay
extends "res://src/entities/relay_base.gd"
# trigger_relay — point entity that forwards a trigger to its target, with optional delay.
# trigger_auto — same, but fires automatically on spawn.

# Waypoint bake fast-forward: when set, positive relay delays collapse to a
# next-frame fire so a map's automatic round-start trigger chains (e.g. ww_chasm's
# ~30s wall timer) settle during the bake's short frame pump instead of in real
# time. One hop per frame keeps a self-re-triggering chain from running away. Set
# by WaypointBake.run() before the map loads; the process quits after.
static var bake_fast_forward := false

var _target_key: String
var _delay_time: float
var _is_auto: bool = false


func _init() -> void:
	super()
	brain.threaded = true  # each trigger is passed on, though the one before is still waiting


func _ready() -> void:
	super()
	_target_key = ent.get("target", "")
	_delay_time = parse_float(ent, "delay", 0.0)
	_is_auto = ent.get("classname", "") == "trigger_auto"

	if _is_auto:
		# Fire on spawn — defer to next frame so all entities are registered first
		if _delay_time > 0:
			_for(null, brain.set_off)
		else:
			_for.call_deferred(null, brain.set_off)


# --- The brain's body (relay_brain_host.gd) ---

func outputs() -> int:
	return 1


func delay_of(_output: int) -> float:
	return _delay_time


func fire(_output: int) -> void:
	if not _target_key.is_empty():
		TriggerSystem.fire(_target_key, _activator, TriggerSystem.Type.TOGGLE)


## One hop per physics frame in a bake. A callback connected during a signal's emission fires on the NEXT emission,
## so a self-re-triggering or periodic relay advances one step per frame instead of cascading within a single frame
## (which would hang the bake). The frame pump then settles the chain; a never-terminating loop just fires harmlessly
## once per pumped frame.
func _after(seconds: float) -> Signal:
	return get_tree().physics_frame if bake_fast_forward else super(seconds)
