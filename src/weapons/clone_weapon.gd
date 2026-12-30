class_name CloneWeapon
extends Weapon

## Aeromancer 5th spell — deflects the caster ±45° and spawns a decoy drifting the mirror
## direction, so caster and clone diverge 90° from the original path. Requires grounded + CloneBrain.MIN_SPEED.

## Its rules and numbers, which the native builds share.
const CloneBrain = preload("res://src/brains/clone_brain.gd")


## The caster, for as long as the spell asks after them (clone_brain_host.gd).
class Caster:
	extends RefCounted
	var _attacker: Node3D
	var _flat := Vector3.ZERO  # how they went as they cast it

	func _init(attacker: Node3D) -> void:
		_attacker = attacker
		if attacker is CharacterBody3D:
			var vel := (attacker as CharacterBody3D).velocity
			_flat = Vector3(vel.x, 0.0, vel.z)

	func on_ground() -> bool:
		var grounded = _attacker.get("grounded")
		return grounded == null or grounded

	func speed() -> float:
		return _flat.length()

	func send(degrees: float) -> void:
		if not NetworkManager.is_authoritative_fire(_attacker):
			return
		var staff_path := ""
		if _attacker.weapons.size() > 0 and _attacker.weapons[0] is Staff:
			staff_path = _attacker.weapons[0].staff_model_path
		NetworkManager.spawn_dynamic_entity({
			"script_path": "res://src/effects/wizard_clone.gd",
			"position": _attacker.global_position,
			"direction": _flat.normalized().rotated(Vector3.UP, deg_to_rad(degrees)),
			"speed": speed(),
			"model_path": Wizard.create(_attacker.element).player_model_path,
			"staff_path": staff_path,
			"team": _attacker.get("team"),
		})

	func turn(degrees: float) -> void:
		var body := _attacker as CharacterBody3D
		var way := _flat.rotated(Vector3.UP, deg_to_rad(degrees))
		body.velocity = Vector3(way.x, body.velocity.y, way.z)


func _init() -> void:
	cooldown = CloneBrain.COOLDOWN
	mana_cost = CloneBrain.MANA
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
	return _spell_of(attacker).ready()


## primary: caster left, clone right. secondary: mirrored.
func fire(attacker: Node3D, _aim_from: Vector3 = Vector3.INF, _aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if attacker is CharacterBody3D:
		_spell_of(attacker).cast(secondary)

	_fire_tail(attacker)
	return true


func _spell_of(attacker: Node3D) -> CloneBrain:
	var spell := CloneBrain.new()
	spell.body = Caster.new(attacker)
	return spell
