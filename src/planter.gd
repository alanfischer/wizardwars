@abstract
extends "res://godot/weapons/planting_weapon.gd"
## What the phytomancer's two plants have in common as they are planted (beanstalk_spell.gd, thornplant_spell.gd). There is one of
## each at most: with one standing, a press only warns, and another soon after takes it down for the next. Metres and seconds.

const BEFORE := 2.0  # 80 GS * 0.025: they are planted this far ahead,
const GROUND := 1.125  # where there is ground no further than this above or below the caster's feet
const CONFIRM := 2.0  # the second press comes within this

var warned_at := -1.0


func again() -> bool:
	if warned_at > 0.0 and now() - warned_at < CONFIRM:
		warned_at = -1.0
		take_down()
		return true
	warned_at = now()
	warn()
	return false


# --- Each build's own ---

## Whether they have one already.
@abstract func stands() -> bool
@abstract func take_down() -> void

## A new one ahead of them; false if there is no ground there.
@abstract func plant() -> bool
