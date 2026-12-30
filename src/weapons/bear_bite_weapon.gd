class_name BearBiteWeapon
extends "res://src/weapons/melee_weapon.gd"

## Its numbers, which the native builds share.
const BearBrain = preload("res://src/brains/bear_brain.gd")

const HIT_SOUNDS := [
	"spells/bearbite_hitbod1.wav",
	"spells/bearbite_hitbod2.wav",
	"spells/bearbite_hitbod3.wav",
]
const WALL_SOUND := "spells/bearbite_hitwall.wav"
const MISS_SOUND := "spells/bearbite_miss.wav"


func _init() -> void:
	element = GameConsts.Element.EARTH
	hand_model_path = "models/hands/bear.mdl"
	hand_idle_anim = "biteidle"
	hand_attack_anims.assign(["biteattack"])
	hand_hit_anims.assign(["biteattack"])
	player_attack_prefix = "bearbite"
	cooldown = BearBrain.BITE_COOLDOWN


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	var anim_player: AnimationPlayer = attacker.get("_hand_anim_player")
	var met := _swing(attacker, aim_from, aim_dir, BearBrain.BITE_REACH, BearBrain.BITE_DAMAGE)
	var hit := not met.is_empty()
	var hit_body: bool = hit and met.collider is StaticBody3D

	if hit and not hit_body:
		SoundSystem.spawn_on(attacker, HIT_SOUNDS[randi() % HIT_SOUNDS.size()])
	elif hit_body:
		SoundSystem.spawn_on(attacker, WALL_SOUND)
	else:
		SoundSystem.spawn_on(attacker, MISS_SOUND)

	if anim_player and anim_player.has_animation("biteattack"):
		var anim_res := anim_player.get_animation("biteattack")
		anim_res.loop_mode = Animation.LOOP_NONE
		anim_player.stop()
		anim_player.play("biteattack")
	return true


# --- The brain's body (staff_brain_host.gd) ---

func strike(damage: float) -> void:
	if NetworkManager.is_authoritative_fire(_swinger):
		Combat.damage_chain(_met.collider, damage, GameConsts.DamageType.PHYSICAL, _swinger)


func precache() -> void:
	for s in HIT_SOUNDS + [WALL_SOUND, MISS_SOUND]:
		SoundSystem.precache(s)
	AssetLoader.precache_model(hand_model_path)
