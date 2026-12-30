class_name Fireball
extends "res://src/shared/fireball.gd"

## How it looks and sounds, whom its burst reaches, and the marks it leaves. The rest is src/shared/fireball.gd's.

const HEAT_RADIUS := 2.0  # metres round a blast it melts the snow and thaws the ice

var _ambience: AudioStreamPlayer3D
var _exploded := false


func setup(data: Dictionary, is_host := true) -> void:
	speed = SPEED
	super(data, is_host)


func _ready() -> void:
	_scene_root = get_tree().current_scene

	_create_sprite("sprites/animglow01.spr")

	_create_light(Color(1.0, 0.59, 0.2), 2.0, 3.2)

	_create_trail()

	_ambience = _create_ambient_sound("spells/fireball_ambience.wav", 15.0)

	# replication handled by the dynamic-entity spawner; destroy is a plain queue_free (entity_id stays -1)


func _on_world_hit(result: Dictionary) -> void:
	if result.collider is StaticBody3D and Game.decal_system:
		var decal_name := "{scorch%d" % (randi() % 3 + 1)
		Game.decal_system.place_rpc.rpc(decal_name, result.position, result.normal, 0.25, result.collider.get_path())


func show_burst() -> void:
	_spawn_explosion(global_position)


func push_out(strength: float, radius: float) -> void:
	Combat.apply_aoe_knockback(get_world_3d().direct_space_state, global_position, strength, radius, owner_node)


func hurt_near(damage: float, radius: float) -> void:
	Combat.apply_aoe_damage(get_world_3d().direct_space_state, global_position, damage, radius, {},
			GameConsts.DamageType.FIRE, owner_node)


func _exit_tree() -> void:
	# safety net for external frees (destroy_all_dynamic_entities, map change); _exploded guards against double-fire
	if not _exploded:
		_spawn_explosion(global_position)
	_stop_trail()


func _spawn_explosion(pos: Vector3) -> void:
	if _exploded:
		return
	_exploded = true
	WeatherSystem.heat_ground(pos, HEAT_RADIUS)
	if not is_instance_valid(_scene_root):
		return
	ExplosionEffect.spawn(_scene_root, pos)
