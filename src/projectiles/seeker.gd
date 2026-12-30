@abstract
extends "res://src/shared/seeker.gd"

## What the skull and the bird have in common in Godot. How they fly, whom they go for and what becomes of them is
## src/shared/seeker.gd's. A subclass says which it is in setup(), and what its end looks like.

var _health := HealthBehavior.new()  # they can be shot down
var _homing := HomingBehavior.new()
var _victim: Node  # whom this tick's flight ended at, if anyone
@warning_ignore("unused_private_class_variable")
var _struck := Vector3.ZERO  # or the way out of the wall
@warning_ignore("unused_private_class_variable")
var _model: Node3D


func _setup_seeker(which: Kind, hp: float, on_shot_down: Callable, data: Dictionary, is_host: bool) -> void:
	begin(which)
	speed = pace()
	super.setup(data, is_host)
	_health.initialize(self, hp, is_host, on_shot_down)
	add_to_group("unhunted")  # shot down, never aimed at — Combat.find_homing_target
	_homing.initialize(self, team, found)
	_homing.sees = sees()
	_homing.turns = turns()
	_homing.looks_every = looks_every()
	contact_radius = GIRTH


func _on_world_hit(result: Dictionary) -> void:
	_struck = result.get("normal", Vector3.UP)
	_victim = null


## Any live body ends the hunt, whether it had anything to take or not: a teammate body-blocks it, take_damage refusing the hit.
func _on_actor_hit(victim) -> void:
	_victim = victim


func steer(dt: float) -> void:
	direction = _homing.steered(direction, dt)


func met_someone() -> bool:
	return _victim != null


func strike(harm: float) -> void:
	_victim.take_damage(harm, GameConsts.DamageType.PHYSICAL, owner_node)


func show_burst() -> void:
	pass


func hurt_near(_harm: float, _radius: float) -> void:
	pass


func show_leaving(_seconds: float) -> void:
	pass


func climb(degrees: float, dt: float) -> void:
	direction = HomingBehavior.turned(direction, Vector3.UP, degrees * dt)
	global_position += direction * speed * dt
