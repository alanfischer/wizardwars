extends "bear_brain_host.gd"
## The geomancer as a bear: slower, harder to kill, with a bite for a staff, for as long as the mana lasts. One copy for every
## build: Godot runs this (src/player.gd), and the native builds its C++ (native/wizardwars/bear_gen.h, made by
## extern/lite-godot/tools/gdsub.py). Metres and seconds.

const MANA := 20.0  # to become one; back is free
const COOLDOWN := 0.5
const SPEED := 0.5  # of a wizard's whole speed
const HEALTH := 200.0  # at most
const DRINKS := 5.0  # mana
const DRINKS_EVERY := 2.5

const BITE_DAMAGE := 150.0
const BITE_REACH := 1.2  # 48 GS * 0.025
const BITE_COOLDOWN := 1.0

var is_bear := false
var wait := 0.0


## The spell: a bear, or a wizard again.
func turn() -> void:
	become(not is_bear)


func become(bear: bool) -> void:
	is_bear = bear
	wait = 0.0
	change(bear)


## Over, by something else's doing: death's, or another class's.
func clear() -> void:
	is_bear = false
	wait = 0.0


func think(dt: float) -> void:
	if not is_bear:
		return
	wait += dt
	if wait < DRINKS_EVERY:
		return
	wait -= DRINKS_EVERY
	drink_at_once(DRINKS)
	if mana_left() <= 0.0:
		become(false)
