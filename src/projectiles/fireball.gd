class_name Fireball
extends Projectile

## Its rules (flight, burst, numbers), which the native builds share; this is its body.
const FireballBrain = preload("res://src/brains/fireball_brain.gd")

const FIREBALL_RADIUS := FireballBrain.RADIUS
const FIREBALL_KNOCKBACK := FireballBrain.KNOCKBACK
const FIREBALL_SPEED := FireballBrain.SPEED
const HEAT_RADIUS := 2.0  # metres round a blast it melts the snow and thaws the ice

var _brain := FireballBrain.new()
## What this tick's flight met: a world hit's result, or {} for a body or nothing.
var _met := false
var _world_hit := {}
var _ambience: AudioStreamPlayer3D
var _exploded := false


func setup(data: Dictionary, is_host := true) -> void:
	speed = FIREBALL_SPEED
	super(data, is_host)
	_brain.body = self


func _ready() -> void:
	_scene_root = get_tree().current_scene

	_create_sprite("sprites/animglow01.spr")

	_create_light(Color(1.0, 0.59, 0.2), 2.0, 3.2)

	_create_trail()

	_ambience = _create_ambient_sound("spells/fireball_ambience.wav", 15.0)

	# replication handled by the dynamic-entity spawner; destroy is a plain queue_free (entity_id stays -1)


func _host_physics(delta: float) -> void:
	_brain.think(delta)
	if _world_hit.is_empty():
		return
	var result := _world_hit
	_world_hit = {}
	var collider = result.collider
	if collider is StaticBody3D:
		if Game.decal_system:
			var decal_name := "{scorch%d" % (randi() % 3 + 1)
			Game.decal_system.place_rpc.rpc(decal_name, result.position, result.normal, 0.25, collider.get_path())


func _on_world_hit(result: Dictionary) -> void:
	_met = true
	_world_hit = result


func _on_actor_hit(_victim) -> void:
	_met = true


# --- The brain's body (fireball_brain_host.gd) ---

func fly(dt: float) -> bool:
	_met = false
	_sweep_and_advance(dt)
	return _met


func show_burst() -> void:
	_spawn_explosion(global_position)


func push_out(strength: float, radius: float) -> void:
	Combat.apply_aoe_knockback(get_world_3d().direct_space_state, global_position, strength, radius, owner_node)


func hurt_near(damage: float, radius: float) -> void:
	Combat.apply_aoe_damage(get_world_3d().direct_space_state, global_position, damage, radius, {},
			GameConsts.DamageType.FIRE, owner_node)


func gone() -> void:
	_die()


func _exit_tree() -> void:
	# safety net for external frees (destroy_all_dynamic_entities, map change); _exploded guards against double-fire
	if not _exploded:
		_spawn_explosion(global_position)
	_stop_trail()


func _explode() -> void:
	_brain.burst()


func _spawn_explosion(pos: Vector3) -> void:
	if _exploded:
		return
	_exploded = true
	WeatherSystem.heat_ground(pos, HEAT_RADIUS)
	if not is_instance_valid(_scene_root):
		return
	ExplosionEffect.spawn(_scene_root, pos)
