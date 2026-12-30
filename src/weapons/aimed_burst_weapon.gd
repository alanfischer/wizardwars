@abstract
extends "res://src/shared/burst.gd"

## A spell that goes off at once where its caster aims: flame lick and updraft. What it does there is src/shared/burst.gd's.
## A subclass says which it is, whom it hurts and how, and what it looks like.

var _kind := Kind.FLAME
# The cast under way.
var _aim := {}
var _ray := {}


func fire(attacker: Node3D, aim_from: Vector3 = Vector3.INF, aim_dir: Vector3 = Vector3.ZERO, _charge_percent: float = 0.0, secondary: bool = false) -> bool:
	if secondary:
		return false
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	_ask(cast.bind(_kind), attacker)
	if NetworkManager.is_authoritative_fire(attacker):
		_show_burst(attacker.get_tree().current_scene, _ray.impact_pos + _ray.result.get("normal", Vector3.UP) * 0.15)
	_aim = {}
	_ray = {}
	_fire_tail(attacker)
	return true


## Its effect at pos, for every peer.
func _show_burst(_scene_root: Node, _pos: Vector3) -> void:
	pass


func land(reach: float) -> void:
	_ray = Combat.raycast_world(_caster, _aim.from, _aim.aim_dir, reach, _caster.get_rid(),
		GameConsts.MASK_WORLD | GameConsts.MASK_ENTITY | GameConsts.MASK_PLAYER)


func hurt_near(_damage: float, _radius: float) -> void:
	pass


func lift(_speed: float, _up: float, _radius: float) -> void:
	pass
