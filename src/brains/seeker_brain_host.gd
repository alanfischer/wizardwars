extends RefCounted
## What a seeker's rules (seeker_brain.gd) ask of the thing itself: Skull and Bird in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


## Looks for someone, and turns to them: homing_brain.gd's.
func steer(dt: float) -> void:
	body.steer(dt)


## On for dt seconds, straight: whether it met something, a Met, and it is there now.
func fly(dt: float) -> int:
	return body.fly(dt)


## Whom it met, hurt.
func strike(damage: float) -> void:
	body.strike(damage)


func show_burst() -> void:
	body.show_burst()


## Everyone within radius of it hurt, all of them alike.
func hurt_near(damage: float, radius: float) -> void:
	body.hurt_near(damage, radius)


## It falls dead: off what it struck, or out of the air.
func drop(struck: bool) -> void:
	body.drop(struck)


## It fades, for so long.
func show_leaving(seconds: float) -> void:
	body.show_leaving(seconds)


## On for dt seconds through anything, turning upward by so many degrees a second.
func climb(degrees: float, dt: float) -> void:
	body.climb(degrees, dt)


func gone() -> void:
	body.gone()
