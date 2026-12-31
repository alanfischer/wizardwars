extends "res://godot/tests/test_base.gd"
## The ladders of ww_wstland4, as the native builds have them: fixtures/ladder_points.csv is where
## native/tests/ladder_points.cpp says a player is on one, and which way its face looks. The game's
## own FuncLadder and PlayerMovementContext, over the real map, must say the same.
##
## Remake it when the map or the native ladders change: make -C gba ladder_points.

const MAP := "ww_wstland4"

var _map_root: Node3D


func _load_map() -> bool:
	var converter := MapConverter.new()
	_root().add_child(converter)
	var ok: bool = converter.convert(MAP)
	converter.queue_free()
	if not ok:
		return false
	var scn := ResourceLoader.load("user://resources/maps/%s.scn" % MAP, "",
			ResourceLoader.CACHE_MODE_IGNORE) as PackedScene
	_map_root = scn.instantiate()
	for child in _map_root.get_children():
		if child.has_meta("entity") and child.get_meta("entity").get("classname", "") == "func_ladder":
			child.set_script(FuncLadder)
	_root().add_child(_map_root)
	return true


func _teardown_test() -> void:
	if is_instance_valid(_map_root):
		_map_root.free()
	_map_root = null


## player.tscn's LadderDetector, on a body of its own.
func _climber() -> Node3D:
	var who := Node3D.new()
	var detector := Area3D.new()
	detector.name = "LadderDetector"
	detector.collision_layer = 0
	detector.collision_mask = GameConsts.MASK_LADDER
	var cylinder := CylinderShape3D.new()
	cylinder.height = 1.8
	cylinder.radius = 0.4
	var col := CollisionShape3D.new()
	col.shape = cylinder
	col.position.y = 0.9
	detector.add_child(col)
	who.add_child(detector)
	_root().add_child(who)
	_spawned.append(who)
	return who


func test_the_native_builds_find_the_same_ladders() -> void:
	if not _load_map():
		assert_true(false, "%s converts" % MAP)
		return
	var who := _climber()
	await _physics_frame()
	await _physics_frame()
	var points := 0
	var on := 0
	var wrong := PackedStringArray()
	for line in FileAccess.get_file_as_string("res://godot/tests/fixtures/ladder_points.csv").split("\n", false):
		var c := line.split_floats(",")
		who.global_position = Vector3(c[0], c[1], c[2])
		# A fresh one a point: it keeps the last ladder's normal.
		var context := PlayerMovementContext.new(who, who.get_node("LadderDetector"), null)
		var got := context.check_ladder()
		points += 1
		on += int(got)
		if got != (c[3] != 0.0) or context.ladder_normal.distance_to(Vector3(c[4], 0.0, c[5])) > 0.001:
			wrong.append("%s: here %s %s" % [line, got, context.ladder_normal])
	assert_gt(points, 1000, "the fixture is there")
	assert_gt(on, 500, "and many of its points are on a ladder")
	assert_eq(wrong.size(), 0, "of %d points: %s" % [points, "; ".join(wrong.slice(0, 8))])
