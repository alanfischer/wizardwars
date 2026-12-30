extends RefCounted
## What a thornplant (thornplant_brain.gd) asks of its body: Thornplant in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


## The nearest foe it sees within so far: false if there is none.
func find(within: float) -> bool:
	return body.find(within)


## At that one, at once: harm, a push so fast, and perhaps a spore on its way.
func shoot(harm: float, speed: float, spits: bool) -> void:
	body.shoot(harm, speed, spits)


## It is of its next level now, and whole.
func grow() -> void:
	body.grow()


## Of its health.
func missing() -> float:
	return body.missing()


func mend(amount: float) -> void:
	body.mend(amount)
