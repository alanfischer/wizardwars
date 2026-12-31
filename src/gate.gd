@abstract
extends "res://godot/entities/entity_base.gd"
## An entity that may be one team's, and lets in only theirs: a door, or a trigger.

const ANY_SIDE := -1  # of someone no team gate asks about

var team_no := 0  # the map's key: whom it is for; 0, anyone


## Whether it is for a wizard of side_of.
func lets_in(side_of: int) -> bool:
	return team_no == 0 or side_of == ANY_SIDE or side_of == team_no
