extends Weapon

## A blow: a staff's or a bear's bite. Its rules are StaffBrain's, which the native builds share; the weapon is its body while it
## swings. A subclass says what being struck does.

const StaffBrain = preload("res://src/brains/staff_brain.gd")

# The swing under way, for the brain's questions.
var _swinger: Node3D
var _aim := {}
var _met := {}


## What it met, as a ray's result: empty for nothing. All peers trace, for the animation; only the authority deals damage.
func _swing(attacker: Node3D, aim_from: Vector3, aim_dir: Vector3, reach: float, damage: float) -> Dictionary:
	_swinger = attacker
	_aim = Combat.get_aim(attacker, aim_from, aim_dir)
	var brain := StaffBrain.new()  # one a swing: kept, it and the weapon would hold each other
	brain.body = self
	brain.swing(reach, damage)
	var met := _met
	_swinger = null
	_aim = {}
	_met = {}
	return met


# --- The brain's body (staff_brain_host.gd) ---

func meets(reach: float) -> bool:
	_met = Combat.raycast_world(_swinger, _aim.from, _aim.aim_dir, reach, _swinger.get_rid(), GameConsts.MASK_MELEE).result
	return not _met.is_empty()
