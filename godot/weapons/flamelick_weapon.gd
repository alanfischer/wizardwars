class_name FlamelickWeapon
extends "res://godot/weapons/aimed_burst_weapon.gd"

## Flame Lick — short-range fire AOE: hitscan raycast + sphere damage at impact.
## Fast, spammable (0.5s cooldown), 15 damage to everything in radius.


func _init() -> void:
	_kind = Kind.FLAME
	auto_repeat = true
	cooldown = FLAME_COOLDOWN
	mana_cost = FLAME_MANA


func precache() -> void:
	AssetLoader.precache_sprite("sprites/mushroom.spr")
	SoundSystem.precache("spells/flamelick_cast.wav")
	SoundSystem.precache("spells/flamelick_hit.wav")
	AssetLoader.get_sprite_material_template(BaseMaterial3D.BILLBOARD_FIXED_Y)


func play_attack_sound(attacker: Node3D) -> void:
	SoundSystem.spawn_on(attacker, "spells/flamelick_cast.wav")


func _show_burst(scene_root: Node, pos: Vector3) -> void:
	NetworkManager.register_effect(FlamelickEffect.spawn(scene_root, pos), "res://godot/effects/flamelick_effect.gd")


func hurt_near(damage: float, radius: float) -> void:
	if NetworkManager.is_authoritative_fire(_caster):
		Combat.apply_aoe_damage(_ray.space, _ray.impact_pos, damage, radius, _ray.result, GameConsts.DamageType.FIRE, _caster)
