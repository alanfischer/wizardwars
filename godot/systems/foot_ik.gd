class_name FootIK
extends SkeletonModifier3D

## Stands a two-legged model's feet on the ground under each of them. GoldSrc clips are made for a
## flat floor at the body's own height, so on a slope or a stair one foot hangs in the air and the
## other sinks in. Ported from Wanderyn (scripts/foot_ik.gd).
##
## Two halves. `look()` runs on the owner's physics tick: it finds the ground under each foot and
## lowers the skeleton until the lower foot can reach (`drop`). The modifier then bends each leg to
## put its foot there, keeping the height over the ground the clip gives it, so a step still lifts.
##
## The drop moves the head, so hits have to know about it: it is written to the skeleton node, which
## the hitboxes ride, and LagCompensation rewinds it with the rest of the pose. The bent legs are
## drawing only — they never reach the skeleton's own pose, so rewinds and corpses don't see them.

const LEGS := [
	[["Bip01 L Leg", "Bip01 L Leg1", "Bip01 L Foot"], ["Bip01 R Leg", "Bip01 R Leg1", "Bip01 R Foot"]],
	[["Bio01 L Leg", "Bip01 L Leg1", "Bip 01 L Foot"], ["Bip01 R Leg", "Bip01 R Leg1", "Bip01 R Foot"]],  # bear.mdl
]
const UP := 0.6           # metres over the body's floor, and under it, that ground is looked for
const DOWN := 0.7
const REACH := 0.45       # a foot goes no further than this from where its clip has it
const STEEP := 0.5        # ground whose normal rises less than this is a wall
const ANKLE := 0.09       # a wizard's ankle bone's height over the sole
const LIFTED := 0.18      # a foot this far up lies as its clip has it, not along the ground
const JOLT := 0.03        # ground this far from where the last look had it is a step: ease onto it
const EASE := 12.0        # per second, for that and for the body following its feet
const SEEN_TO := 45.0     # from further off nobody can tell


class Leg:
	var hip: int
	var knee: int
	var ankle: int
	var ground := Vector3.ZERO
	var normal := Vector3.UP
	var step := 0.0  # what is left to ease of a step up or down


## How far the body has been moved to let its feet reach, metres: 0 or less.
var drop := 0.0:
	set(value):
		drop = value
		_skeleton.position.y = value

var _who: Node3D
var _skeleton: Skeleton3D
var _ankle: float
var _legs: Array[Leg] = []
var _floor := 0.0  # the height the clips take the floor to be at
var _hold := 0.0   # 0 as the clip has the feet, 1 on the ground


## `ankle` is how high the model's ankle bones stand over its soles. Null for a model without legs
## it knows.
static func attach(who: Node3D, skeleton: Skeleton3D, ankle := ANKLE) -> FootIK:
	if skeleton == null:
		return null
	for names: Array in LEGS:
		var legs: Array[Leg] = []
		for leg_names: Array in names:
			var leg := Leg.new()
			leg.hip = skeleton.find_bone(leg_names[0])
			leg.knee = skeleton.find_bone(leg_names[1])
			leg.ankle = skeleton.find_bone(leg_names[2])
			if leg.hip >= 0 and leg.knee >= 0 and leg.ankle >= 0:
				legs.append(leg)
		if legs.size() == 2:
			var feet := FootIK.new()
			feet.name = "FootIK"
			feet.active = false
			feet._who = who
			feet._skeleton = skeleton
			feet._ankle = ankle
			feet._legs = legs
			skeleton.add_child(feet)
			return feet
	return null


## Once a physics tick. `floor_y` is the height the body stands at, `standing` false for one that
## swims, jumps or rides. `always` keeps `drop` right with nobody watching, for a host whose hit
## tests read it.
func look(delta: float, floor_y: float, standing: bool, always := false) -> void:
	_floor = floor_y
	var seen := _seen()
	if not seen and not always:
		active = false
		_hold = 0.0
		if drop != 0.0:
			drop = 0.0
		return
	var lowest := INF
	var found := false
	if standing:
		var out := _skeleton.global_transform
		for leg in _legs:
			var foot := out * _skeleton.get_bone_global_pose(leg.ankle).origin
			found = _look_under(leg, foot, delta) or found
			lowest = minf(lowest, _height(leg, foot) - _floor)
	# Nothing under either foot is a fall: the clip has the legs.
	var down := standing and found
	_hold = move_toward(_hold, 1.0 if down else 0.0, delta * 8.0)
	var to := clampf(lowest, -REACH, 0.0) if down else 0.0
	var next := lerpf(drop, to, 1.0 - exp(-EASE * delta))
	if absf(next - to) < 0.0005:
		next = to
	if next != drop:
		drop = next
	active = seen and _hold > 0.0


func _seen() -> bool:
	if not _who.is_visible_in_tree():
		return false
	var camera := get_viewport().get_camera_3d()
	return camera != null \
		and camera.global_position.distance_squared_to(_who.global_position) < SEEN_TO * SEEN_TO


func _look_under(leg: Leg, foot: Vector3, delta: float) -> bool:
	var query := PhysicsRayQueryParameters3D.create(
		Vector3(foot.x, _floor + UP, foot.z), Vector3(foot.x, _floor - DOWN, foot.z), GameConsts.MASK_WORLD)
	var hit := _who.get_world_3d().direct_space_state.intersect_ray(query)
	leg.step *= exp(-EASE * delta)
	var was := _height(leg, foot)
	var found: bool = not hit.is_empty() and hit.normal.y > STEEP and hit.position.y < _floor + UP - 0.01
	if found:
		leg.ground = hit.position
		leg.normal = hit.normal
	else:  # over an edge, or in a wall: as if the body's own floor went on
		leg.ground = Vector3(foot.x, _floor, foot.z)
		leg.normal = Vector3.UP
	var jolt := was - _height(leg, foot)
	if _hold <= 0.0:
		leg.step = 0.0
	elif absf(jolt) > JOLT:
		leg.step = clampf(leg.step + jolt, -REACH, REACH)
	return found


## The ground's height at a place near where it was found under a foot, a step eased.
func _height(leg: Leg, at: Vector3) -> float:
	var away := at - leg.ground
	return leg.ground.y - (away.x * leg.normal.x + away.z * leg.normal.z) / leg.normal.y + leg.step


func _process_modification_with_delta(_delta: float) -> void:
	var out := _skeleton.global_transform
	var inward := out.affine_inverse()
	for leg in _legs:
		var foot := _skeleton.get_bone_global_pose(leg.ankle)
		var at := out * foot.origin
		var lift := at.y - drop - _floor  # over the floor the clip was made for
		var on := _hold * (1.0 - smoothstep(_ankle + 0.03, _ankle + LIFTED, lift))
		var tilt := Quaternion.IDENTITY.slerp(Quaternion(Vector3.UP, leg.normal), on)
		var ground := _floor + clampf(_height(leg, at) - _floor, -REACH, REACH)
		# The ankle stands off a slope along the slope's normal, not straight up.
		var to := Vector3(at.x, ground + lift - _ankle, at.z) + tilt * Vector3(0.0, _ankle, 0.0)
		to = at.lerp(to, _hold)
		_bend(leg, foot, inward * to, inward.basis * Basis(tilt) * out.basis)


## Puts a leg's ankle at a place, or as near as it reaches, its knee bending the way the clip has it.
## All in the skeleton's own space.
func _bend(leg: Leg, foot: Transform3D, to: Vector3, turn: Basis) -> void:
	var hip := _skeleton.get_bone_global_pose(leg.hip)
	var knee := _skeleton.get_bone_global_pose(leg.knee)
	var thigh := hip.origin.distance_to(knee.origin)
	var shin := knee.origin.distance_to(foot.origin)
	var old := (foot.origin - hip.origin).normalized()
	var way := to - hip.origin
	var length := clampf(way.length(), absf(thigh - shin) * 1.01, (thigh + shin) * 0.998)
	way = way.normalized()
	# Which side of the leg's line the knee stands out on: the clip's, or forward if it is straight.
	# The clips face every one of these models down its skeleton's +X.
	var side := knee.origin - hip.origin
	side = Quaternion(old, way) * (side - old * side.dot(old)) + Vector3.RIGHT * 0.01 * thigh
	side = (side - way * side.dot(way)).normalized()
	var along := (thigh * thigh + length * length - shin * shin) / (2.0 * length)
	var bent := hip.origin + way * along + side * sqrt(maxf(thigh * thigh - along * along, 0.0))
	var ankle := hip.origin + way * length
	_skeleton.set_bone_global_pose(leg.hip,
		Transform3D(_arc(knee.origin - hip.origin, bent - hip.origin) * hip.basis, hip.origin))
	_skeleton.set_bone_global_pose(leg.knee,
		Transform3D(_arc(foot.origin - knee.origin, ankle - bent) * knee.basis, bent))
	_skeleton.set_bone_global_pose(leg.ankle, Transform3D(turn * foot.basis, ankle))


static func _arc(from: Vector3, to: Vector3) -> Basis:
	return Basis(Quaternion(from.normalized(), to.normalized()))
