class_name UpdraftWeapon
extends "res://src/weapons/aimed_burst_weapon.gd"

## Updraft — hitscan AOE knockback. Low damage, strong upward push at impact.
## Launches enemies (and self) away from the impact point.


func _init() -> void:
	_kind = BurstBrain.Kind.UPDRAFT
	auto_repeat = true
	cooldown = BurstBrain.UPDRAFT_COOLDOWN
	mana_cost = BurstBrain.UPDRAFT_MANA


func precache() -> void:
	AssetLoader.precache_sprite("sprites/effects/updraft.spr")
	SoundSystem.precache("spells/updraft_cast.wav")
	SoundSystem.precache("spells/updraft_hit.wav")
	AssetLoader.get_sprite_material_template(BaseMaterial3D.BILLBOARD_FIXED_Y)


func play_attack_sound(attacker: Node3D) -> void:
	SoundSystem.spawn_on(attacker, "spells/updraft_cast.wav")


func _show_burst(scene_root: Node, pos: Vector3) -> void:
	NetworkManager.register_effect(UpdraftEffect.spawn(scene_root, pos), "res://src/effects/updraft_effect.gd")


# --- The brain's body (burst_brain_host.gd) ---


func hurt_near(damage: float, radius: float) -> void:
	if NetworkManager.is_authoritative_fire(_caster):
		Combat.apply_aoe_damage(_ray.space, _ray.impact_pos, damage, radius, _ray.result, GameConsts.DamageType.PHYSICAL, _caster, null, true)


func lift(speed: float, radius: float) -> void:
	# up_bias 1.0 launches rather than shoves; set_along keeps repeat casts from stacking.
	if NetworkManager.is_authoritative_fire(_caster):
		Combat.apply_aoe_knockback(_ray.space, _ray.impact_pos, speed, radius, _caster, 1.0, true)
