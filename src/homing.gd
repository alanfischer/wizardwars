@abstract
extends RefCounted
## How what seeks someone finds them and turns to them. It keeps to the one it found till they are dead or gone. Metres, seconds
## and degrees.

var sees := 12.5  # this far
var turns := 360.0  # degrees a second
var looks_every := 0.1  # seconds from one look for someone to the next
var hunting := false
var look_wait := 0.0


func steer(dt: float) -> void:
	look_wait -= dt
	if hunting and not prey_lives():
		hunting = false
	if hunting:
		turn(turns, dt)
	elif look_wait <= 0.0:
		look_wait = looks_every
		if find(sees):
			hunting = true
			found()  # it turns from the next tick on, not this one


# --- Each build's own ---

## Whether whom it is after is still alive, and there.
@abstract func prey_lives() -> bool

## Looks for the nearest foe in sight, within off at most: true if there is one, and it is after them now.
@abstract func find(within: float) -> bool

@abstract func found() -> void

## Its flight, turned toward them, by so many degrees a second at most.
@abstract func turn(degrees: float, dt: float) -> void
