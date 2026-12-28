extends RefCounted
## What a volume that hurts (hurt_brain.gd) asks of its body and has it do: TriggerHurt in Godot, a
## trigger_hurt in the native builds (native/wizardwars/hurts.h). Whoever is inside goes by a number, from 0.

var body


## How many are inside it.
func inside() -> int:
	return body.inside()


func alive(who: int) -> bool:
	return body.alive(who)


## The team who is on, or hurt_brain.gd's NO_SIDE.
func side(who: int) -> int:
	return body.side(who)


## Hurts who, or heals: false if it can't be. On entering, or as it stays.
func harm(who: int, entering: bool) -> bool:
	return body.harm(who, entering)


## Fires its target.
func fire() -> void:
	body.fire()
