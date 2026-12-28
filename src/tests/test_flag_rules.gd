extends "res://src/tests/test_base.gd"
## A capture-the-flag map's flag and capture zone, with ww_wstland4's keys, from the taking to the scoring:
## src/brains/item_brain.gd and goal_rules_brain.gd through their Godot bodies.

const BLUE := 1
const RED := 2


class Taker extends CharacterBody3D:
	var team := 0
	var carried_items: Array = []
	func _add_carried_item(item: Node) -> void: carried_items.append(item)
	func _remove_carried_item(item: Node) -> void: carried_items.erase(item)


func _taker(team: int) -> Taker:
	var w := Taker.new()
	w.team = team
	return _add(w) as Taker


func _add(n: Node) -> Node:
	_root().add_child(n)
	return _keep(n)


func _flag(keys := {}) -> ItemTFGoal:  # red's, for blue to take
	var f := ItemTFGoal.new()
	var ent := {"classname": "item_tfgoal", "goal_no": "2", "team_no": "1", "owned_by": "2", "goal_activation": "4789",
		"g_e": "1", "goal_result": "16", "items": "262144", "pausetime": "30", "impulse": "200"}
	ent.merge(keys, true)
	f.set_meta("entity", ent)
	return _add(f) as ItemTFGoal


func _goal(keys: Dictionary) -> InfoTFGoal:
	var g := InfoTFGoal.new()
	var ent := {"classname": "i_t_g", "g_a": "1", "g_e": "1"}
	ent.merge(keys, true)
	g.set_meta("entity", ent)
	return _add(g) as InfoTFGoal


func _blue_zone() -> InfoTFGoal:
	return _goal({"goal_no": "10", "team_no": "1", "owned_by": "2", "items_allowed": "2", "axhitme": "2", "increase_team1": "10", "wait": "10"})


func _teardown_test() -> void:
	_despawn_all()
	GoalSystem.team_scores = [0, 0, 0, 0, 0]
	NetworkManager.reset_entities()


func test_a_flag_brought_home_scores_and_goes_back() -> void:
	var flag := _flag()
	var zone := _blue_zone()
	var back := _goal({"goal_no": "200", "goal_state": "3", "wait": "-1"})
	var blue := _taker(BLUE)
	await _tick(1)
	zone.goal_activate(blue)
	assert_eq(GoalSystem.team_scores[BLUE], 0, "the zone wants the flag")
	flag.goal_activate(blue)
	assert_eq(flag.get_carrier(), blue, "blue has it")
	assert_eq(blue.carried_items, [flag], "and knows")
	assert_true(flag.is_moved(), "it isn't at home")
	zone.goal_activate(blue)
	assert_eq(GoalSystem.team_scores[BLUE], 10, "and it scores")
	assert_eq(flag.get_carrier(), null, "the zone takes the flag")
	assert_eq(blue.carried_items, [], "from blue")
	await _tick(3)
	assert_eq(flag.goal_state, TFGoalBase.GoalState.INACTIVE, "which is there to be taken again")
	assert_false(flag.is_moved(), "at home")
	assert_eq(back.goal_state, TFGoalBase.GoalState.ACTIVE, "and the map is told so, by a goal it had taken away")
	zone.goal_activate(blue)
	assert_eq(GoalSystem.team_scores[BLUE], 10, "once")


func test_only_the_other_team_takes_a_flag() -> void:
	var flag := _flag()
	flag.goal_activate(_taker(RED))
	assert_eq(flag.get_carrier(), null, "it is red's own")
	assert_eq(flag.goal_state, TFGoalBase.GoalState.INACTIVE, "and still there")


func test_a_dropped_flag_lies_there_then_goes_home() -> void:
	var flag := _flag({"pausetime": "0.2"})
	var blue := _taker(BLUE)
	var home := flag.global_position
	flag.goal_activate(blue)
	flag.global_position = home + Vector3(5, 0, 0)
	flag.goal_drop(blue)
	assert_eq(flag.get_carrier(), null, "it is let go of")
	assert_true(flag.is_moved(), "where they were")
	assert_almost_eq(flag.global_position.x, home.x + 5.0, 0.01, "not at home")
	assert_false(flag.brain.touchable(), "and can't be taken at once")
	await _tick(30)
	assert_eq(flag.goal_state, TFGoalBase.GoalState.INACTIVE, "after its pause")
	assert_false(flag.is_moved(), "it is home")
	assert_almost_eq(flag.global_position.x, home.x, 0.01, "where it started")


func test_a_flag_with_nobody_left_to_take_it_isnt_stuck() -> void:
	var flag := _flag({"delay_time": "0.1"})
	var blue := _taker(BLUE)
	flag.goal_activate(blue)
	assert_true(flag.brain.pending, "it waits its delay")
	blue.free()
	await _tick(15)
	assert_eq(flag.goal_state, TFGoalBase.GoalState.INACTIVE, "and is there for someone else")


func test_else_goal_is_for_whoever_cant() -> void:
	var other := _goal({"goal_no": "31", "wait": "-1"})
	var gate := _goal({"goal_no": "30", "team_no": "1", "else_goal": "31"})
	gate.goal_activate(_taker(RED))
	assert_eq(gate.goal_state, TFGoalBase.GoalState.INACTIVE, "red can't")
	assert_eq(other.goal_state, TFGoalBase.GoalState.ACTIVE, "so the other is set off")
