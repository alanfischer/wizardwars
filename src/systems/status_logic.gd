class_name StatusLogic

const Movement = preload("res://addons/pmove/movement.gd")
const Ailments := preload("res://src/shared/ailments.gd")

## Pure status-effect logic. No static state, no autoload dependencies.
## StatusSystem owns one instance; tests create their own per test.
## What an ailment does and when it is over is src/shared/ailments.gd's, one for each target.


## What ails one target.
class Patient:
	extends "res://src/shared/ailments.gd"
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


# Per target, keyed by instance ID.
var _states: Dictionary[int, Patient] = {}
var _events: Array = []  # this tick's
var _nobody := Patient.new()  # to ask what is the same for all


## What a blow of that DamageType leaves behind: a StatusType.
func left_by(damage_type: int) -> int:
	return _nobody.left_by(damage_type)


## Returns true if this is a new application (caller should propagate it to the network layer).
func apply_status(target: Node, status_type: int) -> bool:
	var fresh := _patient(target).fall_ill(status_type)
	if fresh and target.has_method("show_status"):
		target.show_status(status_type)
	return fresh


## Duration stacks additively, capped at Ailments.FROST_MOST. Returns true if this is the
## first frost application.
func apply_frost(target: Node, duration: float) -> bool:
	var fresh := _patient(target).frost(duration)
	if fresh and target.has_method("show_status"):
		target.show_status(GameConsts.StatusType.FROSTED)
	return fresh


func contribute_movement_modifiers(target: Node, mods: Movement.MovementModifiers) -> void:
	var mult := get_friction_multiplier(target)
	mods.friction_scale *= mult
	mods.accel_scale *= mult


## Returns Ailments.FROST_GRIP if frosted, 1.0 otherwise.
func get_friction_multiplier(target: Node) -> float:
	var patient: Patient = _states.get(target.get_instance_id())
	return patient.grip() if patient else 1.0


## Returns true if it was active (caller should sync).
func clear_status(target: Node, status_type: int) -> bool:
	var patient: Patient = _states.get(target.get_instance_id())
	if not patient or not patient.clear(status_type):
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
	var patient: Patient = _states.get(target.get_instance_id())
	return patient != null and patient.has(status_type)


## Tick all status effects. is_authority should be true on the host/offline client.
## Returns sync events for the caller to propagate to the network:
##   { "target": Node, "status": int, "active": bool }   — status changed
##   { "target": Node, "frost_clear": true }              — frost expired
func tick(delta: float, is_authority: bool) -> Array:
	_events.clear()
	for id: int in _states.keys():  # a copy: a death by burning clears its own
		var patient: Patient = _states.get(id)
		if not patient:
			continue
		var target := instance_from_id(id)
		if not is_instance_valid(target) or target.get("is_dead"):
			_states.erase(id)
			continue
		patient.think(delta, is_authority)
		# A client keeps one only for its frost: the host tells it of the rest.
		if patient.well() or (not is_authority and patient.frost_left <= 0.0):
			_states.erase(id)
	return _events.duplicate()


func _patient(target: Node) -> Patient:
	var id := target.get_instance_id()
	if not _states.has(id):
		var patient := Patient.new()
		patient.target = target
		patient.events = _events
		_states[id] = patient
	return _states[id]
