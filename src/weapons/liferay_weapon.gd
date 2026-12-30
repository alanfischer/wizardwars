class_name LifeRayWeapon
extends RayWeapon

## Life Ray — sustained beam, 10 dmg/pulse to enemies, heals teammates 5 HP/pulse.


func _init() -> void:
	super()
	_kind = RayBrain.Kind.LIFE
	_damage_type = GameConsts.DamageType.PHYSICAL
	mana_cost = RayBrain.LIFE_MANA


func _get_outer_beam_color() -> Color:
	return Color(0.0, 0.4, 0.8, 0.8)


func precache() -> void:
	SoundSystem.precache("spells/rayspell_life.wav")
	AssetLoader.get_beam_material()
	AssetLoader.get_spark_particle_material("liferay")
	AssetLoader.get_spark_quad(Vector2(0.06, 0.06))


func play_attack_sound(attacker: Node3D) -> void:
	SoundSystem.spawn_on(attacker, "spells/rayspell_life.wav", true, 20.0, "LifeRayLoop")


func stop_firing(attacker: Node3D, _secondary: bool = false) -> void:
	var snd := attacker.get_node_or_null("LifeRayLoop")
	if snd:
		snd.queue_free()
	_stop_beam(attacker, "liferayshootend")


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_fire_ray(attacker, aim_from, aim_dir, Color(0.3, 0.8, 0.5), "liferay")
	return true
