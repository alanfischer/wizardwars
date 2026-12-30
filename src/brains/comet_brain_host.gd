extends RefCounted
## What a comet's rules (comet_brain.gd) ask of the comet itself: Comet in Godot, a struct in the native builds
## (native/wizardwars/duel.h). It is after one wizard. And of whoever casts it (pick): CometWeapon in Godot, a wizard there.

var body


## Whether whom it is after is dead. One who has left isn't: it goes on to where they were.
func hunted_dead() -> bool:
	return body.hunted_dead()


## How far it is from them.
func distance() -> float:
	return body.distance()


## On toward them for dt seconds; true if it met someone, and it is there now.
func fly(dt: float) -> bool:
	return body.fly(dt)


## Its burst, to see and hear.
func show_burst() -> void:
	body.show_burst()


## Everyone within radius of it hurt, all of them alike.
func hurt_near(damage: float, radius: float) -> void:
	body.hurt_near(damage, radius)


func gone() -> void:
	body.gone()


## How many the caster could send it after: i in the next three is one of them.
func foes() -> int:
	return body.foes()


func how_far(i: int) -> float:
	return body.how_far(i)


## 1 for one right in the middle of the caster's view, 0 for one to a side: a cosine.
func facing(i: int) -> float:
	return body.facing(i)


## Whether the map isn't in the way.
func in_sight(i: int) -> bool:
	return body.in_sight(i)
