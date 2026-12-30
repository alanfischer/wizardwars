extends RefCounted
## What a rolling stone's rules (stone_brain.gd) ask of the stone itself: RollingStone in Godot, a struct in the native builds
## (native/wizardwars/duel.h).

var body


func show_bounce() -> void:
	body.show_bounce()


## Whom it hit, hurt: whole at full speed, and at impact its share of that.
func smash(whole: float, impact: float, full: float) -> void:
	body.smash(whole, impact, full)


## It fades, for so long.
func show_fading(seconds: float) -> void:
	body.show_fading(seconds)


func gone() -> void:
	body.gone()
