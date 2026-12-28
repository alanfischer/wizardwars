extends RefCounted
## What a func_train (train_brain.gd) has its body do, and asks of it: FuncTrain in Godot, native/wizardwars/trains.h
## in the native builds. The body moves, and says when it has arrived (arrive) or can't go on (blocked). A corner is a
## number, the body's own; below 0 there is none.

var body


## The corner that corner names as its next.
func after(corner: int) -> int:
	return body.after(corner)


## How fast it says to leave it, metres a second; 0, as fast as before.
func speed_from(corner: int) -> float:
	return body.speed_from(corner)


## How long it says to wait there.
func wait_at(corner: int) -> float:
	return body.wait_at(corner)


## Whether it says to wait there to be set off again.
func holds_at(corner: int) -> bool:
	return body.holds_at(corner)


## Whether it is gone to at once, not slid to.
func teleports_to(corner: int) -> bool:
	return body.teleports_to(corner)


## Is put at corner.
func put(corner: int) -> void:
	body.put(corner)


## Sets off for corner, at speed.
func slide_to(corner: int, speed: float) -> void:
	body.slide_to(corner, speed)


## Stops where it is, on its way.
func halt() -> void:
	body.halt()


## Has come to rest: its sound.
func settle() -> void:
	body.settle()


## Is at corner: sets off what that says to.
func reached(corner: int) -> void:
	body.reached(corner)


## Hurts whoever is in its way.
func hurt_blocker(damage: float) -> void:
	body.hurt_blocker(damage)
