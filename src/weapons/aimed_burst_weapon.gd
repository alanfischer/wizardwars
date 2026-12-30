extends Weapon

## A spell that goes off at once where its caster aims: flame lick and updraft. The rules, which the native builds share, are
## BurstBrain's; this is its body while it casts. A subclass says which it is, whom it hurts and how, and what it looks like.

const BurstBrain = preload("res://src/brains/burst_brain.gd")

var _kind := BurstBrain.Kind.FLAME
# The cast under way, for the brain's questions.
var _caster: Node3D
var _aim := {}
var _ray := {}


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_caster = attacker
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	var brain := BurstBrain.new()  # one a cast: kept, it and the weapon would hold each other
	brain.body = self
	brain.cast(_kind)
	if NetworkManager.is_authoritative_fire(attacker):
		_show_burst(attacker.get_tree().current_scene, _ray.impact_pos + _ray.result.get("normal", Vector3.UP) * 0.15)
	_caster = null
	_aim = {}
	_ray = {}
	_fire_tail(attacker)
	return true


## Its effect at pos, for every peer.
func _show_burst(_scene_root: Node, _pos: Vector3) -> void:
	pass


# --- The brain's body (burst_brain_host.gd) ---

func land(reach: float) -> void:
	_ray = Combat.raycast_world(_caster, _aim.from, _aim.aim_dir, reach, _caster.get_rid(),
		GameConsts.MASK_WORLD | GameConsts.MASK_ENTITY | GameConsts.MASK_PLAYER)
