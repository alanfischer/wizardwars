class_name CometWeapon
extends Weapon

## Comet spell — homes a comet onto the nearest visible enemy in front of the caster.

## Its numbers and whom it is for are CometBrain's, which the native builds share; this is its body as it casts.
const CometBrain = preload("res://src/brains/comet_brain.gd")

var _caster: Node3D
var _from := Vector3.ZERO
var _aim_dir := Vector3.FORWARD
var _foes: Array[Node3D] = []  # those it could be for


func _init() -> void:
	cooldown = CometBrain.COOLDOWN
	mana_cost = CometBrain.MANA


func precache() -> void:
	AssetLoader.precache_sprite("sprites/animglow01.spr")
	AssetLoader.precache_sprite("sprites/zerogxplode.spr")
	SoundSystem.precache("spells/combos/comet_cast.wav")
	SoundSystem.precache("spells/combos/comet_hit.wav")
	SoundSystem.precache("spells/combos/comet_miss.wav")
	SoundSystem.precache("ambience/explode3.wav")
	AssetLoader.get_sprite_material_template()
	AssetLoader.get_spark_particle_material("spotbolt")
	AssetLoader.get_spark_quad(Vector2(0.15, 0.15))

func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	if not NetworkManager.is_authoritative_fire(attacker):
		# client only plays the cast anim; host handles targeting/spawn/sounds
		_fire_tail(attacker)
		return true

	var aim := Combat.get_aim(attacker, aim_from, aim_dir)
	var target := _find_target(attacker, aim.from, aim.aim_dir)

	if target == null:
		SoundSystem.play_3d("spells/combos/comet_miss.wav", attacker.global_position)
		_fire_tail(attacker)
		return true

	Comet.spawn(target, attacker, attacker.get_rid())

	SoundSystem.play_3d("spells/combos/comet_cast.wav", attacker.global_position)
	_fire_tail(attacker)
	return true


func _find_target(attacker: Node3D, from: Vector3, aim_dir: Vector3) -> Node3D:
	_caster = attacker
	_from = from
	_aim_dir = aim_dir
	for node in attacker.get_tree().get_nodes_in_group("damageable"):
		# Same rule as Combat.find_homing_target: a window and a bird are damageable, not
		# targets. nodes_friendly spares neither — a team of NONE has no allies.
		if node == attacker or not node.is_inside_tree() or node.is_in_group("unhunted") \
				or Teams.nodes_friendly(attacker, node) or node.get("is_dead"):
			continue
		_foes.append(node)
	var brain := CometBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	var best := brain.pick()
	var target: Node3D = _foes[best] if best >= 0 else null
	_foes.clear()
	_caster = null
	return target


# --- What CometBrain.pick asks (comet_brain_host.gd) ---

func foes() -> int:
	return _foes.size()


func how_far(i: int) -> float:
	return _from.distance_to(SpatialQuery.collision_center(_foes[i]))


func facing(i: int) -> float:
	return _aim_dir.dot(_from.direction_to(SpatialQuery.collision_center(_foes[i])))


func in_sight(i: int) -> bool:
	var params := PhysicsRayQueryParameters3D.create(_from, SpatialQuery.collision_center(_foes[i]))
	params.collision_mask = GameConsts.MASK_WORLD
	params.exclude = [_caster.get_rid(), _foes[i].get_rid()]
	return _caster.get_world_3d().direct_space_state.intersect_ray(params).is_empty()
