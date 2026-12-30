class_name UpdraftWeapon
extends Weapon

## Updraft — hitscan AOE knockback. Low damage, strong upward push at impact.
## Launches enemies (and self) away from the impact point. The rules, which the native builds
## share, are BurstBrain's; this is its body while it casts.

const BurstBrain = preload("res://src/brains/burst_brain.gd")

# The cast under way, for the brain's questions.
var _caster: Node3D
var _aim := {}
var _ray := {}


func _init() -> void:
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


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_caster = attacker
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	var brain := BurstBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	brain.cast(BurstBrain.Kind.UPDRAFT)
	if NetworkManager.is_authoritative_fire(attacker):
		var hit_normal = _ray.result.get("normal", Vector3.UP)
		var effect := UpdraftEffect.spawn(attacker.get_tree().current_scene, _ray.impact_pos + hit_normal * 0.15)
		NetworkManager.register_effect(effect, "res://src/effects/updraft_effect.gd")
	_caster = null
	_aim = {}
	_ray = {}
	_fire_tail(attacker)
	return true


# --- The brain's body (burst_brain_host.gd) ---

func land(reach: float) -> void:
	_ray = Combat.raycast_world(_caster, _aim.from, _aim.aim_dir, reach, _caster.get_rid(),
		GameConsts.MASK_WORLD | GameConsts.MASK_ENTITY | GameConsts.MASK_PLAYER)


func hurt_near(damage: float, radius: float) -> void:
	if NetworkManager.is_authoritative_fire(_caster):
		Combat.apply_aoe_damage(_ray.space, _ray.impact_pos, damage, radius, _ray.result, GameConsts.DamageType.PHYSICAL, _caster, null, true)


func lift(speed: float, radius: float) -> void:
	# up_bias 1.0 launches rather than shoves; set_along keeps repeat casts from stacking.
	if NetworkManager.is_authoritative_fire(_caster):
		Combat.apply_aoe_knockback(_ray.space, _ray.impact_pos, speed, radius, _caster, 1.0, true)
