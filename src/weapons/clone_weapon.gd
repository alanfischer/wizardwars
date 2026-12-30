class_name CloneWeapon
extends "res://src/shared/clone_spell.gd"

## Aeromancer 5th spell — deflects the caster ±45° and spawns a decoy drifting the mirror
## direction, so caster and clone diverge 90° from the original path. Requires grounded + MIN_SPEED.

var _flat := Vector3.ZERO  # how they went as they cast it


func _init() -> void:
	cooldown = COOLDOWN
	mana_cost = MANA
	weapon_name = "Clone"


func precache() -> void:
	AssetLoader.precache_model("models/player/wind.mdl")
	AssetLoader.precache_model("models/staves/wind.mdl")
	SoundSystem.precache("spells/updraft_cast.wav")


func play_attack_sound(attacker: Node3D) -> void:
	SoundSystem.spawn_on(attacker, "spells/updraft_cast.wav")


func can_fire(attacker: Node3D, _aim_dir: Vector3 = Vector3.ZERO) -> bool:
	if not NetworkManager.is_authoritative_fire(attacker):
		return true  # server is authoritative; client always sends the request
	_flat = _flat_of(attacker)
	return _ask(ready, attacker)


## primary: caster left, clone right. secondary: mirrored.
func fire(attacker: Node3D, _aim_from: Vector3 = Vector3.INF, _aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if attacker is CharacterBody3D:
		_flat = _flat_of(attacker)
		_ask(cast.bind(secondary), attacker)

	_fire_tail(attacker)
	return true


func _flat_of(attacker: Node3D) -> Vector3:
	var body := attacker as CharacterBody3D
	return Vector3(body.velocity.x, 0.0, body.velocity.z) if body else Vector3.ZERO


func on_ground() -> bool:
	var grounded = _caster.get("grounded")
	return grounded == null or grounded


func speed() -> float:
	return _flat.length()


func send(degrees: float) -> void:
	if not NetworkManager.is_authoritative_fire(_caster):
		return
	var staff_path := ""
	if _caster.weapons.size() > 0 and _caster.weapons[0] is Staff:
		staff_path = _caster.weapons[0].staff_model_path
	NetworkManager.spawn_dynamic_entity({
		"script_path": "res://src/effects/wizard_clone.gd",
		"position": _caster.global_position,
		"direction": _flat.normalized().rotated(Vector3.UP, deg_to_rad(degrees)),
		"speed": speed(),
		"model_path": Wizard.create(_caster.element).player_model_path,
		"staff_path": staff_path,
		"team": _caster.get("team"),
	})


func turn(degrees: float) -> void:
	var body := _caster as CharacterBody3D
	var way := _flat.rotated(Vector3.UP, deg_to_rad(degrees))
	body.velocity = Vector3(way.x, body.velocity.y, way.z)
