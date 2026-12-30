@abstract
extends "res://src/shared/blow.gd"

## A blow: a staff's or a bear's bite. Whether it lands is src/shared/blow.gd's. A subclass says what being struck does.

# The swing under way.
var _aim := {}
var _met := {}


## What it met, as a ray's result: empty for nothing. All peers trace, for the animation; only the authority deals damage.
func _swing(attacker: Node3D, aim_from: Vector3, aim_dir: Vector3, reach: float, damage: float) -> Dictionary:
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	_ask(swing.bind(reach, damage), attacker)
	var met := _met
	_aim = {}
	_met = {}
	return met


func meets(reach: float) -> bool:
	_met = Combat.raycast_world(_caster, _aim.from, _aim.aim_dir, reach, _caster.get_rid(), GameConsts.MASK_MELEE).result
	return not _met.is_empty()
