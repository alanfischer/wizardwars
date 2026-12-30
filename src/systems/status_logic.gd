class_name StatusLogic

const Movement = preload("res://addons/pmove/movement.gd")
const StatusBrain = preload("res://src/brains/status_brain.gd")

## Pure status-effect logic. No static state, no autoload dependencies.
## StatusSystem owns one instance; tests create their own per test.
## What an ailment does and when it is over is StatusBrain's, one for each target: the native builds run the same.

const POISON_DPS := StatusBrain.DOT_DAMAGE / StatusBrain.DOT_INTERVAL
const BURN_DPS := StatusBrain.DOT_DAMAGE / StatusBrain.DOT_INTERVAL
const BURN_DURATION := StatusBrain.BURN_TIME
const DOT_INTERVAL := StatusBrain.DOT_INTERVAL
const FROST_FRICTION_MULT := StatusBrain.FROST_GRIP
const FROST_DURATION := StatusBrain.FROST_TIME
const MAX_FROST_DURATION := StatusBrain.FROST_MOST


## A target as its brain knows it (status_brain_host.gd).
class Patient:
	extends RefCounted
	var target: Node
	var events: Array  # the logic's

	func hurt(damage: float) -> void:
		if target.has_method("take_damage"):
			target.take_damage(damage, GameConsts.DamageType.PHYSICAL, null)

	func life() -> float:
		return target.get("health")

	func living() -> bool:
		return not target.get("is_dead")

	func ended(status: int) -> void:
		if target.has_method("hide_status"):
			target.hide_status(status)
		if status == GameConsts.StatusType.FROSTED:
			events.append({ "target": target, "frost_clear": true })
		else:
			events.append({ "target": target, "status": status, "active": false })


# Per-target brains keyed by instance ID.
var _states: Dictionary[int, StatusBrain] = {}
var _events: Array = []  # this tick's


## Returns true if this is a new application (caller should propagate it to the network layer).
func apply_status(target: Node, status_type: int) -> bool:
	var fresh := false
	match status_type:
		GameConsts.StatusType.POISON:
			fresh = _brain_for(target).poison()
		GameConsts.StatusType.BURNING:
			fresh = _brain_for(target).burn()
	if fresh and target.has_method("show_status"):
		target.show_status(status_type)
	return fresh


## Duration stacks additively, capped at MAX_FROST_DURATION. Returns true if this is the
## first frost application.
func apply_frost(target: Node, duration: float) -> bool:
	var fresh := _brain_for(target).frost(duration)
	if fresh and target.has_method("show_status"):
		target.show_status(GameConsts.StatusType.FROSTED)
	return fresh


func contribute_movement_modifiers(target: Node, mods: Movement.MovementModifiers) -> void:
	var mult := get_friction_multiplier(target)
	mods.friction_scale *= mult
	mods.accel_scale *= mult


## Returns FROST_FRICTION_MULT if frosted, 1.0 otherwise.
func get_friction_multiplier(target: Node) -> float:
	var brain: StatusBrain = _states.get(target.get_instance_id())
	return brain.grip() if brain else 1.0


## Returns true if it was active (caller should sync).
func clear_status(target: Node, status_type: int) -> bool:
	var brain: StatusBrain = _states.get(target.get_instance_id())
	if not brain or not brain.clear(status_type):
		return false
	if target.has_method("hide_status"):
		target.hide_status(status_type)
	return true


## Clear all statuses. Returns { statuses: Array[int], frost: bool } of what was cleared.
func clear_all(target: Node) -> Dictionary:
	var cleared_statuses: Array[int] = []
	for status_type: int in [GameConsts.StatusType.POISON, GameConsts.StatusType.BURNING]:
		if clear_status(target, status_type):
			cleared_statuses.append(status_type)
	var frost_cleared := clear_status(target, GameConsts.StatusType.FROSTED)
	_states.erase(target.get_instance_id())
	return { "statuses": cleared_statuses, "frost": frost_cleared }


func has_status(target: Node, status_type: int) -> bool:
	var brain: StatusBrain = _states.get(target.get_instance_id())
	return brain != null and brain.has(status_type)


## Tick all status effects. is_authority should be true on the host/offline client.
## Returns sync events for the caller to propagate to the network:
##   { "target": Node, "status": int, "active": bool }   — status changed
##   { "target": Node, "frost_clear": true }              — frost expired
func tick(delta: float, is_authority: bool) -> Array:
	_events.clear()
	for id: int in _states.keys():  # a copy: a death by burning clears its own
		var brain: StatusBrain = _states.get(id)
		if not brain:
			continue
		var target := instance_from_id(id)
		if not is_instance_valid(target) or target.get("is_dead"):
			_states.erase(id)
			continue
		brain.think(delta, is_authority)
		# A client keeps one only for its frost: the host tells it of the rest.
		if brain.well() or (not is_authority and brain.frost_left <= 0.0):
			_states.erase(id)
	return _events.duplicate()


func _brain_for(target: Node) -> StatusBrain:
	var id := target.get_instance_id()
	if not _states.has(id):
		var patient := Patient.new()
		patient.target = target
		patient.events = _events
		var brain := StatusBrain.new()
		brain.body = patient
		_states[id] = brain
	return _states[id]
