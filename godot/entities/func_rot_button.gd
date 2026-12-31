class_name FuncRotButton
extends "res://godot/entities/func_button_base.gd"
# func_rot_button — button that rotates instead of sliding (HL CRotButton).
# Like func_button it always auto-returns; like func_door_rotating it spins
# around the axis picked by the rotate spawnflags, `distance` degrees.
#
# Spawnflags are the button's, not the door's: 1 is SF_ROTBUTTON_NOTSOLID.
const SF_NOTSOLID := 1

var angle1: Vector3  # unpressed rotation (euler radians)
var angle2: Vector3  # pressed rotation
var _rot_axis: Vector3


func _ready() -> void:
	super()
	_parse_common_properties(get_meta("entity", {}))
	rot_speed = parse_float(ent, "speed", 100.0)

	_rot_axis = parse_rotation_axis(spawn_flags)
	angle1 = Vector3.ZERO
	angle2 = _rot_axis * deg_to_rad(parse_float(ent, "distance", 90.0))

	var aabb := _compute_brush_aabb()
	_build_body(aabb)
	rotation = _base_rotation + angle1

	if spawn_flags & SF_NOTSOLID:
		_anim_body.collision_layer = 0
		_anim_body.collision_mask = 0

	_finish(aabb)


func _move_open(callback: Callable) -> void:
	_angular_move(angle2, callback)


func _move_closed(callback: Callable) -> void:
	_angular_move(angle1, callback)
