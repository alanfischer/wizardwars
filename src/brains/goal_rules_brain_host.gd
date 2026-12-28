extends RefCounted
## What a goal's rules (goal_rules_brain.gd) ask of its body and have it do: TFGoalBase in Godot, a deed in the
## native builds (native/wizardwars/goals.h). Whoever is setting it off is the body's to know; it may be nobody.

var body


## Whether it is for the team of whoever is setting it off; true for nobody.
func for_side() -> bool:
	return body.for_side()


## Their team, 0 for none.
func by_side() -> int:
	return body.by_side()


## goal_brain.gd's GoalState, or -1 if there is no such goal.
func state_of(goal: int) -> int:
	return body.state_of(goal)


## Whether all of a group are in a state: true of an empty one.
func all_are(group: int, state: int) -> bool:
	return body.all_are(group, state)


func all_are_carried(group: int) -> bool:
	return body.all_are_carried(group)


## Whether whoever is setting it off carries an item.
func carries(item: int) -> bool:
	return body.carries(item)


func carries_any(group: int) -> bool:
	return body.carries_any(group)


func in_group(goal: int, group: int) -> bool:
	return body.in_group(goal, group)


## Whether an item isn't where it started. Neither this nor is_home if there is no such item.
func is_away(item: int) -> bool:
	return body.is_away(item)


func is_home(item: int) -> bool:
	return body.is_home(item)


func do_goal(goal: int, op: int) -> void:
	body.do_goal(goal, op)


func do_group(group: int, op: int) -> void:
	body.do_group(group, op)


## As do_goal, but only to something carried.
func do_item(item: int, op: int) -> void:
	body.do_item(item, op)


func send_home(item: int) -> void:
	body.send_home(item)


func remove_items(group: int) -> void:
	body.remove_items(group)


## Has a spawn point used, or not.
func set_spawn(spawn: int, on: bool) -> void:
	body.set_spawn(spawn, on)


func set_spawn_group(group: int, on: bool) -> void:
	body.set_spawn_group(group, on)


func add_score(team: int, points: int) -> void:
	body.add_score(team, points)


## What it does to the wizards it touches, and what they see, hear and are told.
func affect() -> void:
	body.affect()


## Whatever of the map has its target's name.
func fire_target() -> void:
	body.fire_target()


func remove_self() -> void:
	body.remove_self()
