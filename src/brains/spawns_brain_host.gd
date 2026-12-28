extends RefCounted
## What the choice of a spawn point (spawns_brain.gd) asks of its body: SpawnSystem in Godot, the map's spawn points
## in the native builds (native/wizardwars/spawns.h). They go by a number, from 0.

var body


## How many the map has.
func count() -> int:
	return body.count()


## The team it is for; 0, any without one of its own.
func side(spawn: int) -> int:
	return body.side(spawn)


## The map's number for the group it is of; 0, none.
func group(spawn: int) -> int:
	return body.group(spawn)


## Whether it is in use.
func active(spawn: int) -> bool:
	return body.active(spawn)


## Takes the group's out of use.
func remove_group(of: int) -> void:
	body.remove_group(of)


## A random number, 0 to n - 1.
func roll(n: int) -> int:
	return body.roll(n)
