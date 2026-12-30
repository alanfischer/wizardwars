class_name FuncPlatRot
extends FuncPlat
# func_platrot — elevator platform that rotates while moving.
# A func_plat, but spins around the vertical (Y) axis during travel.
# "rotation" key = degrees/sec angular speed while the platform moves.
# Importer places the node at the ORIGIN-brush pivot (the platform's top),
# so _base_position is already the pivot; dests are relative to it.

var _rot_speed: float  # degrees/second


func _ready() -> void:
	super()
	_rot_speed = parse_float(ent, "rotation", 0.0)


func _travel(dest: Vector3, callback: Callable) -> void:
	var target_pos := _base_position + dest
	var dist := (target_pos - position).length()
	if dist < 0.001:
		callback.call()
		return

	var duration := dist / move_speed
	var rot_delta := deg_to_rad(_rot_speed)
	var dest_rot := rotation + Vector3(0, rot_delta, 0)

	if _tween:
		_tween.kill()
	_tween = create_tween()
	_tween.set_process_mode(Tween.TWEEN_PROCESS_PHYSICS)
	_tween.set_parallel(true)
	_tween.tween_property(self, "position", target_pos, duration)
	_tween.tween_property(self, "rotation", dest_rot, duration)
	var dp := target_pos
	_tween.finished.connect(
		func(): position = dp; callback.call(),
		CONNECT_ONE_SHOT)
