extends RefCounted
## What something carried (item_brain.gd) asks of its body and has it do: ItemTFGoal in Godot, an item in the
## native builds (native/wizardwars/goals.h).

var body


## Whether whoever is taking it meets what it asks for.
func allowed() -> bool:
	return body.allowed()


## Whether they are still there to take it.
func there() -> bool:
	return body.there()


## Does what taking it does: other goals, points, words.
func give() -> void:
	body.give()


## They have it now.
func attach() -> void:
	body.attach()


## They don't any more: it stays where it is.
func detach() -> void:
	body.detach()


## They don't any more: it goes down to the ground under it.
func lay() -> void:
	body.lay()


## It has been taken away.
func gone() -> void:
	body.gone()


func place_home() -> void:
	body.place_home()


## It is home: says so, unless quiet, and does what the map does then.
func came_home(quiet: bool) -> void:
	body.came_home(quiet)


## Can be touched, or can't.
func set_open(on: bool) -> void:
	body.set_open(on)


## Can be seen, or can't.
func set_shown(on: bool) -> void:
	body.set_shown(on)
