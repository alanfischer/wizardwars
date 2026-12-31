class_name FuncButton
extends "res://godot/entities/func_button_base.gd"
# func_button — pushable button brush entity.
# Mechanically identical to func_door but always auto-returns.
#
# Button spawnflags are NOT the door's: 1 is SF_BUTTON_DONTMOVE (fire without
# moving — the common case for wall runes/plaques).
const SF_DONTMOVE := 1

var move_dir: Vector3
var lip: float


func _ready() -> void:
	super()
	_parse_common_properties(get_meta("entity", {}))
	move_dir = parse_movedir(ent)
	move_speed = parse_float(ent, "speed", 40.0) * GameConsts.SCALE_FACTOR
	# CBaseButton::Spawn defaults the lip to 4; CBaseDoor::Spawn leaves it at 0.
	lip = parse_float(ent, "lip", 4.0) * GameConsts.SCALE_FACTOR

	var aabb := _compute_brush_aabb()

	# Travel = projection of AABB onto move direction, minus lip
	var travel := absf(move_dir.dot(aabb.size)) - lip

	position1 = Vector3.ZERO
	position2 = Vector3.ZERO if (spawn_flags & SF_DONTMOVE) else move_dir * travel

	_build_body(aabb)
	position = _base_position + position1
	_finish(aabb)


func _move_open(callback: Callable) -> void:
	_linear_move(position2, callback)


func _move_closed(callback: Callable) -> void:
	_linear_move(position1, callback)
