extends Projectile

## What flies after someone: the necromancer's skull and the geomancer's bird. How they fly, whom they go for and what becomes of
## them is SeekerBrain's, which the native builds share; this is as much of its body as the two have in common. A subclass says which
## it is in setup(), and what its end looks like.

const SeekerBrain = preload("res://src/brains/seeker_brain.gd")

var _health := HealthBehavior.new()  # they can be shot down
var _homing := HomingBehavior.new()
var _brain := SeekerBrain.new()
var _met := SeekerBrain.Met.NOTHING  # what this tick's flight ended at
var _victim: Node  # whom, if anyone
@warning_ignore("unused_private_class_variable")
var _struck := Vector3.ZERO  # or the way out of the wall
@warning_ignore("unused_private_class_variable")
var _model: Node3D


func _setup_seeker(kind: SeekerBrain.Kind, hp: float, on_shot_down: Callable, data: Dictionary, is_host: bool) -> void:
	_brain.body = self
	_brain.begin(kind)
	speed = _brain.speed()
	super.setup(data, is_host)
	_health.initialize(self, hp, is_host, on_shot_down)
	add_to_group("unhunted")  # shot down, never aimed at — Combat.find_homing_target
	_homing.initialize(self, team, _brain.found)
	_homing.search_radius = _brain.sees()
	_homing.turn_speed = _brain.turns()
	_homing.think_interval = _brain.looks_every()
	contact_radius = SeekerBrain.GIRTH


func _on_world_hit(result: Dictionary) -> void:
	_met = SeekerBrain.Met.MAP
	_struck = result.get("normal", Vector3.UP)


## Any live body ends the hunt, whether it had anything to take or not: a teammate body-blocks it, take_damage refusing the hit.
func _on_actor_hit(victim) -> void:
	_met = SeekerBrain.Met.SOMEONE
	_victim = victim


# --- The brain's body (seeker_brain_host.gd) ---

func steer(dt: float) -> void:
	direction = _homing.steer(direction, dt)


func fly(dt: float) -> int:
	_met = SeekerBrain.Met.NOTHING
	_sweep_and_advance(dt)
	return _met
