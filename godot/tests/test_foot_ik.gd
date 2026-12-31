extends "res://godot/tests/test_base.gd"
## FootIK stands a wizard's feet on the slope under them. These pin what it may not touch as much as
## what it does: a flat floor leaves the clip alone, a jump or a swim has the legs back, the bent
## legs stay out of the skeleton's own pose (corpses and rewinds read that), and how far the body
## came down to reach is part of the pose a lag-compensated hit is tested against.
##
## Scene-run only (needs autoloads): res://godot/tests/run_tests.tscn.

const SLOPE := deg_to_rad(20.0)
const TICK := 1.0 / 60.0
const FEET := ["Bip01 L Foot", "Bip01 R Foot"]


## A floor through the origin, falling away toward +X by `slope`.
func _floor(slope: float) -> void:
	var body := _block(Vector3(20.0, 1.0, 20.0))
	body.rotation.z = -slope
	body.position = body.basis * Vector3(0.0, -0.5, 0.0)


func _block(size: Vector3) -> StaticBody3D:
	var body := StaticBody3D.new()
	body.collision_layer = GameConsts.MASK_WORLD
	var cs := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	cs.shape = box
	body.add_child(cs)
	_root().add_child(body)
	_spawned.append(body)
	return body


## A wizard standing at the origin, side on to the slope, with a camera near enough to see it.
func _stood(model := "fire") -> RemotePlayer:
	var p := RemotePlayer.make_local_avatar(1)
	_root().add_child(p)
	_spawned.append(p)
	p._load_player_model(model)
	p.set_physics_process(false)  # the test ticks it
	var camera := Camera3D.new()
	_root().add_child(camera)
	_spawned.append(camera)
	camera.global_position = Vector3(0.0, 1.0, 4.0)
	camera.make_current()
	await _frames(2)
	return p


func _frames(count: int) -> void:
	for i in count:
		await (Engine.get_main_loop() as SceneTree).physics_frame


func _settle_feet(p: RemotePlayer, ticks: int) -> void:
	for i in ticks:
		p._update_visuals(TICK)


## Each sole's height over a floor that falls by `slope`, as the feet are drawn.
func _soles(p: RemotePlayer, slope: float) -> Array[float]:
	var skeleton := p._skeleton
	var out: Array[float] = []
	var normal := Vector3(sin(slope), cos(slope), 0.0)
	var read := func() -> void:
		out.clear()
		for bone: String in FEET:
			var at := skeleton.global_transform * skeleton.get_bone_global_pose(skeleton.find_bone(bone)).origin
			out.append(at.dot(normal) - FootIK.ANKLE)
	skeleton.skeleton_updated.connect(read)
	for i in 5:
		p._update_visuals(TICK)
		await (Engine.get_main_loop() as SceneTree).process_frame
	skeleton.skeleton_updated.disconnect(read)
	return out


func test_feet_reach_a_slope() -> void:
	_floor(SLOPE)
	var p: RemotePlayer = await _stood()
	_settle_feet(p, 90)
	assert_lt(p._feet.drop, -0.02, "the body comes down to let the lower foot reach")
	var soles: Array[float] = await _soles(p, SLOPE)
	assert_eq(soles.size(), 2, "both feet were drawn")
	for sole in soles:
		assert_almost_eq(sole, 0.0, 0.02, "a sole is on the slope")


## One foot on each side of a stair's edge.
func test_a_step_eases_all_the_way() -> void:
	const RISE := 0.22
	for side: float in [-1.0, 1.0]:
		var body := _block(Vector3(4.0, 1.0, 4.0))
		body.position = Vector3(side * 2.0, -0.5 - (RISE if side > 0.0 else 0.0), 0.0)
	var p: RemotePlayer = await _stood()
	_settle_feet(p, 90)
	p.global_position.x = 2.0  # both on the low side, then back astride the edge
	_settle_feet(p, 30)
	p.global_position.x = 0.0
	_settle_feet(p, 90)
	assert_almost_eq(p._feet.drop, -RISE, 0.01, "low enough for the foot on the lower step")
	for leg: FootIK.Leg in p._feet._legs:
		assert_almost_eq(leg.step, 0.0, 0.005, "nothing is left of the step it took")


func test_a_flat_floor_leaves_the_clip_alone() -> void:
	_floor(0.0)
	var p: RemotePlayer = await _stood()
	_settle_feet(p, 90)
	assert_almost_eq(p._feet.drop, 0.0, 0.01, "nothing to come down for")


func test_the_bear_has_feet_too() -> void:
	var p: RemotePlayer = await _stood("bear")
	assert_ne(p._feet, null, "bear.mdl spells its left leg's bones its own way")


func test_a_jump_a_swim_and_a_fall_have_the_legs_back() -> void:
	_floor(SLOPE)
	var p: RemotePlayer = await _stood()
	for state: StringName in [&"sync_jumping", &"sync_swimming"]:
		_settle_feet(p, 90)
		assert_true(p._feet.active, "standing, the feet are held")
		p.set(state, true)
		_settle_feet(p, 90)
		assert_false(p._feet.active, "%s lets them go" % state)
		assert_eq(p._feet.drop, 0.0, "%s puts the body back" % state)
		p.set(state, false)
	p.global_position.y = 10.0
	_settle_feet(p, 90)
	assert_false(p._feet.active, "nothing underfoot: it is falling")


func test_the_bent_legs_stay_out_of_the_pose() -> void:
	_floor(SLOPE)
	var p: RemotePlayer = await _stood()
	_settle_feet(p, 1)  # which starts the clip
	p._anim_player.pause()
	p._anim_player.seek(0.5, true)
	var before := p.capture_bone_pose()
	_settle_feet(p, 90)
	await _soles(p, SLOPE)
	var after := p.capture_bone_pose()
	var worst := 0.0
	for i in before.size():
		worst = maxf(worst, absf(before[i] - after[i]))
	assert_lt(worst, 0.02, "a corpse is handed the clip's own pose")


func test_a_rewind_restores_how_far_the_body_came_down() -> void:
	_floor(SLOPE)
	var p: RemotePlayer = await _stood()
	_settle_feet(p, 90)
	var down := p._feet.drop
	var on_slope := p.lag_comp_capture_pose()
	p.lag_comp_apply_pose(on_slope)
	var boxes := p.lag_comp_hitbox_world_transforms()
	p._feet.drop = 0.0
	p.lag_comp_apply_pose(on_slope)
	assert_eq(p._feet.drop, down, "the rewound rig is as low as it was")
	assert_gt(boxes.size(), 0, "it has hitboxes to compare")
	var again := p.lag_comp_hitbox_world_transforms()
	assert_vec3_almost_eq((again[0] as Transform3D).origin, (boxes[0] as Transform3D).origin, 0.01,
		"and its hitboxes are where they were")
