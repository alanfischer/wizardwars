class_name SporeProjectile
extends Bolt

## Poison spore projectile fired by a full-grown thornplant: a bolt (bolt_brain.gd) that poisons.


func setup(data: Dictionary, is_host := true) -> void:
	_setup_bolt(BoltBrain.Kind.SPORE, data, is_host)


func _ready() -> void:
	_scene_root = get_tree().current_scene

	_orient_to_direction()

	var model := AssetLoader.load_model("models/npc/spore.mdl")
	if model:
		model.rotation.y = PI
		AssetLoader.apply_additive_overrides(model)
		add_child(model)

	_create_light(Color(0.2, 0.8, 0.1), 1.5, 2.0)

	_create_trail([
		Color(0.4, 1.0, 0.2, 1.0),   # head: bright green
		Color(0.2, 0.8, 0.1, 0.8),   # medium green
		Color(0.1, 0.6, 0.05, 0.4),  # dark green
		Color(0.05, 0.4, 0.0, 0.0),  # faded
	], 0.06, 0.2)

	if _is_host:
		_register_entity({
			"script_path": "res://src/projectiles/spore_projectile.gd",
			"position": position,
			"direction": direction,
			"speed": speed,
			"lifetime": lifetime,
		})


func strike(damage: float) -> void:
	# DamageType.DEATH triggers poison via StatusSystem.on_damage_dealt
	Combat.damage_chain(_met, damage, GameConsts.DamageType.DEATH, owner_node, global_position)


func show_hit() -> void:
	SoundSystem.play_3d("monster/thornplant/sporehit.wav", global_position)
