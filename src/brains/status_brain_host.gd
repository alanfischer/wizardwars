extends RefCounted
## What a wizard's ailments (status_brain.gd) ask of them: StatusLogic's Patient in Godot, a wizard in the native builds
## (native/wizardwars/duel.h).

var body


func hurt(damage: float) -> void:
	body.hurt(damage)


func life() -> float:
	return body.life()


func living() -> bool:
	return body.living()


## status is over by itself.
func ended(status: int) -> void:
	body.ended(status)
