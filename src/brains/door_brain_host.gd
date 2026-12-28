extends RefCounted
## What a door (door_brain.gd) has its body do: FuncDoorBase in Godot, a sliding door in the native builds
## (native/wizardwars/doors.h). The body moves, and says when it has arrived (hit_top, hit_bottom) or
## can't go on (blocked).

var body


## Sets off for where it is open.
func rise() -> void:
	body.rise()


## Sets off for where it is shut.
func fall() -> void:
	body.fall()


## It has arrived where it is open.
func at_top() -> void:
	body.at_top()


## It has arrived where it is shut.
func at_bottom() -> void:
	body.at_bottom()


## Hurts whoever is in its way.
func hurt_blocker(damage: float) -> void:
	body.hurt_blocker(damage)


## Has the other doors of its targetname turn back too.
func reverse_gang() -> void:
	body.reverse_gang()
