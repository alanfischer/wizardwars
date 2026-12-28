extends RefCounted
## What a goal (goal_brain.gd) asks of its body and has it do: TFGoalBase in Godot, a pickup in the native
## builds (native/wizardwars/goals.h).

var body


## Whether whoever is activating it meets what it asks for.
func allowed() -> bool:
	return body.allowed()


## Does what it is for: health, mana, points, other goals.
func give() -> void:
	body.give()


## Can be touched, or can't.
func set_open(on: bool) -> void:
	body.set_open(on)


## Can be seen, or can't.
func set_shown(on: bool) -> void:
	body.set_shown(on)
