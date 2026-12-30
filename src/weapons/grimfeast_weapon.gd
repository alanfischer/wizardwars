class_name GrimfeastWeapon
extends Weapon

## The rules are RiteBrain's, which the native builds share; this is its body.
const RiteBrain = preload("res://src/brains/rite_brain.gd")

var _caster: Node3D
var _ate := false


func _init() -> void:
	cooldown = RiteBrain.GRIMFEAST_COOLDOWN
	mana_cost = RiteBrain.GRIMFEAST_MANA


func precache() -> void:
	SoundSystem.precache("spells/necro_grimfeast.wav")

func fire(attacker: Node3D, _aim_from: Vector3 = Vector3.INF, _aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	if not NetworkManager.is_authoritative_fire(attacker):
		_fire_tail(attacker)
		return true

	_caster = attacker
	_ate = false
	var brain := RiteBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	brain.cast(RiteBrain.Kind.GRIMFEAST)
	_caster = null
	if not _ate:
		SoundSystem.play_3d("spells/combos/comet_miss.wav", attacker.global_position)
	_fire_tail(attacker)
	return true


# --- The brain's body (rite_brain_host.gd) ---

func eat(radius: float) -> bool:
	var target := _find_target(_caster, radius)
	if target == null:
		return false
	_ate = true
	SoundSystem.play_3d("spells/necro_grimfeast.wav", _caster.global_position)
	target._entity.destroy()
	return true


func feast() -> void:
	if _caster.has_method("heal"):
		_caster.heal(_caster.max_health, _caster, true)


## The nearest body in the open. The group holds only raisable bodies — a dead bird is not
## something a necromancer can feed on — so membership is the whole test.
func _find_target(attacker: Node3D, radius: float) -> TumblingCorpse:
	var best_target: TumblingCorpse = null
	var best_dist := radius

	for node in attacker.get_tree().get_nodes_in_group("corpses"):
		if not node is TumblingCorpse:
			continue
		if not node.is_inside_tree():
			continue

		var dist := attacker.global_position.distance_to(node.global_position)
		if dist > best_dist:
			continue

		# The corpse origin IS the body's centre (see TumblingCorpse.wizard_payload).
		var target_center : Vector3 = node.global_position
		var space := attacker.get_world_3d().direct_space_state
		var params := PhysicsRayQueryParameters3D.create(attacker.global_position, target_center)
		params.collision_mask = GameConsts.MASK_WORLD
		params.exclude = [attacker.get_rid()]
		var result := space.intersect_ray(params)
		if not result.is_empty():
			continue

		best_dist = dist
		best_target = node

	return best_target
