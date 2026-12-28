extends "goal_rules_brain_host.gd"
## What a goal asks for before it is set off, and what it does to the map's other goals, the scores and the
## wizards when it is: Team Fortress's rules (TFComponent::checkActivation, processGoals), which its maps are
## written in. Goals, their groups and spawn points go by the map's numbers, 0 for none. One copy for every build: Godot
## runs this (src/entities/tf_goal_base.gd), and the native builds its C++ (native/wizardwars/goal_rules_gen.h).

# goal_brain.gd's GoalState
const INACTIVE := 0
const ACTIVE := 1
const REMOVED := 2
# What one goal does to another.
const ACTIVATE := 0
const INACTIVATE := 1
const REMOVE := 2
const RESTORE := 3
# Which of its words a wizard is told.
const NOTHING := -1
const FOR_WHOEVER := 0  # set it off
const FOR_THEIR_TEAM := 1
const FOR_OWNERS := 2
const FOR_OTHERS := 3
const FOR_ALL := 4

# What it asks for.
var reversed := false  # it is set off by whoever doesn't meet it
var item_is_needed := 0
var item_from_group := 0
var item_from_not_group := 0
var item_has_moved := 0
var item_not_has_moved := 0
var goal_is_active := 0
var goal_is_inactive := 0
var goal_is_removed := 0
var group_is_active := 0
var group_is_inactive := 0
var group_is_removed := 0
var else_goal := 0  # set off instead when it isn't met

# What it does.
var goal_to_activate := 0
var goal_to_inactivate := 0
var goal_to_remove := 0
var goal_to_restore := 0
var group_to_activate := 0
var group_to_inactivate := 0
var group_to_remove := 0
var group_to_restore := 0
var item_to_give := 0
var item_to_remove := 0
var item_to_return := 0
var item_group_to_remove := 0
var spawn_to_remove := 0
var spawn_to_restore := 0
var spawn_group_to_remove := 0
var spawn_group_to_restore := 0
var all_active := 0  # with all of this group active,
var all_active_goal := 0  # this one is set off
var all_carried := 0
var all_carried_goal := 0
var goal_on_return := 0  # a carried one's, when it is home again
var single := false  # it is gone once it has been set off

var points_1 := 0
var points_2 := 0
var points_3 := 0
var points_4 := 0
var points_own := 0  # to the team of whoever set it off

# Whom it touches besides whoever set it off.
var to_team := false
var to_others := false
var to_rest := false
var to_everyone := false

var owned_by := 0


## Whether whoever is setting it off can. If they can't, its else_goal is.
func met() -> bool:
	if would_be_met():
		return true
	if else_goal != 0:
		do_goal(else_goal, ACTIVATE)
	return false


func would_be_met() -> bool:
	if reversed:
		return not meets()
	return meets()


func meets() -> bool:
	if not for_side():
		return false
	if goal_is_active != 0 and state_of(goal_is_active) != ACTIVE:
		return false
	if goal_is_inactive != 0 and state_of(goal_is_inactive) != INACTIVE:
		return false
	if goal_is_removed != 0 and state_of(goal_is_removed) != REMOVED:
		return false
	if group_is_active != 0 and not all_are(group_is_active, ACTIVE):
		return false
	if group_is_inactive != 0 and not all_are(group_is_inactive, INACTIVE):
		return false
	if group_is_removed != 0 and not all_are(group_is_removed, REMOVED):
		return false
	if item_is_needed != 0 and not carries(item_is_needed):
		return false
	if item_from_group != 0 and not carries_any(item_from_group):
		# cz2: also met if what it gives is itself of the group
		if item_to_give == 0 or not in_group(item_to_give, item_from_group):
			return false
	if item_from_not_group != 0 and carries_any(item_from_not_group):
		return false
	if item_has_moved != 0 and not is_away(item_has_moved):
		return false
	if item_not_has_moved != 0 and not is_home(item_not_has_moved):
		return false
	return true


## All that it does, in Team Fortress's order.
func work() -> void:
	goal_op(goal_to_activate, ACTIVATE)
	goal_op(goal_to_inactivate, INACTIVATE)
	goal_op(goal_to_remove, REMOVE)
	goal_op(goal_to_restore, RESTORE)
	group_op(group_to_activate, ACTIVATE)
	group_op(group_to_inactivate, INACTIVATE)
	group_op(group_to_remove, REMOVE)
	group_op(group_to_restore, RESTORE)
	if item_to_give != 0:
		do_item(item_to_give, ACTIVATE)
	if item_to_remove != 0:
		do_item(item_to_remove, REMOVE)
	if item_to_return != 0:
		send_home(item_to_return)
	if item_group_to_remove != 0:
		remove_items(item_group_to_remove)
	if spawn_to_remove != 0:
		set_spawn(spawn_to_remove, false)
	if spawn_to_restore != 0:
		set_spawn(spawn_to_restore, true)
	if spawn_group_to_remove != 0:
		set_spawn_group(spawn_group_to_remove, false)
	if spawn_group_to_restore != 0:
		set_spawn_group(spawn_group_to_restore, true)
	score()
	affect()
	fire_target()
	if all_active != 0 and all_active_goal != 0 and all_are(all_active, ACTIVE):
		do_goal(all_active_goal, ACTIVATE)
	if all_carried != 0 and all_carried_goal != 0 and all_are_carried(all_carried):
		do_goal(all_carried_goal, ACTIVATE)
	if single:
		remove_self()


func goal_op(goal: int, op: int) -> void:
	if goal != 0:
		do_goal(goal, op)


func group_op(group: int, op: int) -> void:
	if group != 0:
		do_group(group, op)


func score() -> void:
	if points_1 != 0:
		add_score(1, points_1)
	if points_2 != 0:
		add_score(2, points_2)
	if points_3 != 0:
		add_score(3, points_3)
	if points_4 != 0:
		add_score(4, points_4)
	if points_own != 0 and by_side() > 0:
		add_score(by_side(), points_own)


## A carried one is home: the goal the map sets off then, whether or not it was there to be.
func home_again() -> void:
	if goal_on_return != 0:
		if state_of(goal_on_return) == REMOVED:
			do_goal(goal_on_return, RESTORE)
		do_goal(goal_on_return, ACTIVATE)


## Whether it touches a wizard of side besides whoever set it off, of side its_side. by: they are who did.
func touches(by: bool, side: int, its_side: int) -> bool:
	if to_everyone:
		return true
	if to_team and side == its_side and not by:
		return true
	if to_others and side != its_side and side > 0:
		return true
	return to_rest and not by


## Which of its words, those it has, a wizard of side is told: the most particular. by, its_side: as touches().
func words_for(by: bool, side: int, its_side: int, whoever: bool, their_team: bool, owners: bool, others: bool, all: bool) -> int:
	if by and whoever:
		return FOR_WHOEVER
	if side == its_side and their_team:
		return FOR_THEIR_TEAM
	if side == owned_by and owned_by > 0 and owners:
		return FOR_OWNERS
	if side != its_side and others:
		return FOR_OTHERS
	if all:
		return FOR_ALL
	return NOTHING
