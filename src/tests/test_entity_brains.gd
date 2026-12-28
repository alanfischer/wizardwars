extends "res://src/tests/test_base.gd"
## The map entities whose rules the native builds share (src/brains/): that the game's bodies for them do as
## the scripts say. That the scripts do the same in C++ is native/tests/run.sh's to check.
##
## Scene-run only (needs autoloads): res://src/tests/run_tests.tscn.

const DoorBrain = preload("res://src/brains/door_brain.gd")


func _teardown_test() -> void:
	_despawn_all()
	TriggerSystem.reset()


func _door(keys := {}):
	var e := {"classname": "func_door", "speed": "800", "wait": "0.5"}
	e.merge(keys, true)
	return _mover(FuncDoor, e)


class Sided extends Node3D:
	var team := 0


func test_a_gate_is_for_its_team_and_for_what_has_none() -> void:
	# Teams says whose side a body is on at a gate, a brain whether that side may pass.
	var brain := DoorBrain.new()
	var who := Sided.new()
	var marked := Sided.new()
	marked.set_meta(GameConsts.META_IGNORES_TEAM_DOORS, true)
	var nobody := Node3D.new()
	for req in 5:
		brain.team_no = req
		for team in 6:
			who.team = team
			marked.team = team
			assert_eq(brain.lets_in(Teams.side_at_gate(who)), req == 0 or team == req, "team %d at a gate for %d" % [team, req])
			for node: Node in [marked, nobody, null]:
				assert_true(brain.lets_in(Teams.side_at_gate(node)), "no gate stops what has no side, for %d" % req)
	who.free()
	marked.free()
	nobody.free()


func test_a_door_opens_waits_and_shuts() -> void:
	var d = _door()
	d._door_activate(null)
	assert_eq(d.state, FuncDoorBase.State.GOING_UP, "worked, it opens")
	await _tick(20)
	assert_eq(d.state, FuncDoorBase.State.AT_TOP, "and is open")
	assert_vec3_almost_eq(d.position, d._base_position + d.position2, 0.001, "where it should be")
	await _tick(60)
	assert_eq(d.state, FuncDoorBase.State.AT_BOTTOM, "and shuts when its wait is over")
	assert_vec3_almost_eq(d.position, d._base_position + d.position1, 0.001, "where it was")


func test_a_door_that_turned_back_waits_its_whole_wait_again() -> void:
	var d = _door()
	d._door_activate(null)
	await _tick(20)
	d._door_go_down()
	await _tick(2)
	d._door_go_up()  # as blocked: its first wait had 0.3 s or so to go
	await _tick(25)
	assert_eq(d.state, FuncDoorBase.State.AT_TOP, "the wait it began before isn't the one that shuts it")


func test_a_hurt_volume_hurts_on_entry_and_then_each_delay() -> void:
	var t := TriggerHurt.new()
	var hits := [0]
	t.brain.body = _Pool.new(hits)
	t.brain.delay = 0.5
	t.brain.think(1.0)
	assert_eq(hits[0], 0, "nobody in it")
	t.brain.enter(0)
	assert_eq(hits[0], 1, "at once")
	t.brain.think(0.3)
	assert_eq(hits[0], 1, "not again yet")
	t.brain.think(0.3)
	assert_eq(hits[0], 2, "and again")
	t.brain.team_no = 2
	t.brain.think(0.6)
	assert_eq(hits[0], 2, "but not another team")
	t.free()


class _Pool:
	var hits: Array
	func _init(h: Array) -> void: hits = h
	func inside() -> int: return 1
	func alive(_who: int) -> bool: return true
	func side(_who: int) -> int: return 1
	func harm(_who: int, _entering: bool) -> bool:
		hits[0] += 1
		return true
	func fire() -> void: pass
