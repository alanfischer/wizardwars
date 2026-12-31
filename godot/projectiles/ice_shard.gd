class_name IceShard
extends Bolt

## Ice shard — straight-line flight, direct hit damage (no splash). ICE damage
## auto-applies frost via StatusSystem.

## The wet ground a shard freezes over round where it lands.
const GROUND_FREEZE_RADIUS := 1.5

var _model: Node3D


func setup(data: Dictionary, is_host := true) -> void:
	damage_type = GameConsts.DamageType.ICE
	_setup_bolt(Kind.SHARD, data, is_host)


func _ready() -> void:
	_scene_root = get_tree().current_scene

	_orient_to_direction()

	_model = AssetLoader.load_model("models/iceshard.mdl")
	if _model:
		add_child(_model)

	_create_light(Color(0.0, 0.59, 1.0), 1.5, 2.0)

	_create_trail([
		Color(0.9, 0.95, 1.0, 1.0),   # white head
		Color(0.4, 0.7, 1.0, 1.0),    # light blue
		Color(0.2, 0.4, 0.9, 0.8),    # medium blue
		Color(0.1, 0.2, 0.6, 0.0),    # dark blue, faded
	])

	if _is_host:
		_register_entity({
			"script_path": "res://godot/projectiles/ice_shard.gd",
			"position": position,
			"direction": direction,
			"speed": speed,
			"lifetime": lifetime,
		})


func strike(harm: float) -> void:
	if _can_contact(_met):
		_met.take_damage(harm, damage_type, owner_node)
	else:
		super(harm)


## Its flight has already put it at the impact point, so the shatter goes where it is.
func show_hit() -> void:
	_spawn_hit_effect(global_position)
	WeatherSystem.heat_ground(global_position, GROUND_FREEZE_RADIUS, -1.0)


func _spawn_hit_effect(pos: Vector3) -> void:
	if not is_instance_valid(_scene_root):
		return
	var effect := IceShardHitEffect.spawn(_scene_root, pos)
	if _is_host:
		NetworkManager.register_effect(effect, "res://godot/effects/ice_shard_hit_effect.gd")
