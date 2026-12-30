class_name PelletWeapon
extends Weapon

## A shotgun spell: a spread of pellets that hit at once, each with a tracer beam. The rules, which the
## native builds share, are PelletsBrain's; this is its body while it casts.

const PelletsBrain = preload("res://src/brains/pellets_brain.gd")
const HAND_OFFSET := 0.3  # the tracers leave the hand this far to the left

var _kind := PelletsBrain.Kind.THORNS
var _beam_color := Color.WHITE

# The cast under way, for the brain's questions.
var _caster: Node3D
var _aim := {}
var _right := Vector3.ZERO
var _up := Vector3.ZERO
var _hand := Vector3.ZERO
var _excludes: Array[RID] = []
var _ray := {}  # the last pellet's


func precache() -> void:
	SoundSystem.precache("spells/thornblast.wav")


func play_attack_sound(attacker: Node3D) -> void:
	SoundSystem.spawn_on(attacker, "spells/thornblast.wav")


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_caster = attacker
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	var axes := GeomUtil.perpendicular_axes(_aim.aim_dir)
	_right = axes[0]
	_up = axes[1]
	var hand_right: Vector3 = _aim.aim_dir.cross(Vector3.UP).normalized()
	_hand = _aim.from + _aim.aim_dir * 1.0 - hand_right * HAND_OFFSET + Vector3(0, -0.3, 0)
	_excludes = Combat.collect_hitscan_excludes(attacker)
	var brain := PelletsBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	brain.cast(_kind)
	_caster = null
	_aim = {}
	_ray = {}
	_fire_tail(attacker)
	return true


# --- The brain's body (pellets_brain_host.gd) ---

func stray(most: float) -> float:
	return randf_range(-most, most)


func pellet(right: float, up: float, reach: float, damage: float) -> bool:
	var dir: Vector3 = (_aim.aim_dir + _right * right + _up * up).normalized()
	_ray = Combat.hitscan(_caster, _aim.from, dir, reach, RID(), GameConsts.MASK_HITSCAN, true, _excludes)
	var scene_root := _caster.get_tree().current_scene
	if scene_root and _fire_cosmetics(_caster):
		BeamSystem.create_oneshot(scene_root, _hand, _ray.impact_pos, {
			"color": _beam_color,
			"width": 0.06,
			"fade_time": 0.3,
		})
	if not NetworkManager.is_authoritative_fire(_caster) or _ray.result.is_empty():
		return false
	return Combat.apply_hitscan_damage(_ray, damage, GameConsts.DamageType.PHYSICAL, _caster)


func splash(radius: float, damage: float) -> void:
	if not NetworkManager.is_authoritative_fire(_caster) or _ray.result.is_empty():
		return
	# Nudge off the wall along its normal — an embedded LOS ray reports blocked even past it.
	var los_from: Vector3 = _ray.impact_pos + _ray.impact_norm * 0.05
	for node in SpatialQuery.nodes_near(&"damageable", _ray.impact_pos, radius):
		if node == _caster:
			continue
		var center: Vector3 = SpatialQuery.collision_center(node)
		if _ray.impact_pos.distance_to(center) > radius:
			continue
		if Combat.los_blocked(_ray.space, los_from, node):
			continue
		node.take_damage(damage, GameConsts.DamageType.PHYSICAL, _caster)
		break
