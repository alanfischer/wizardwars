extends "charge_brain_host.gd"
## A spell that is held to charge and cast by letting go, the Spot Bolt: how long it has been, what that is worth, and what comes of
## too long. One copy for every build: Godot runs this (src/weapons/spotbolt_weapon.gd for the caster's own view,
## src/behaviors/charge_behavior.gd on the server), and the native builds its C++ (native/wizardwars/charge_gen.h, made by
## extern/lite-godot/tools/gdsub.py). Metres and seconds.

const COOLDOWN := 1.5
const MANA := 5.0
const RANGE := 205.0  # 8192 GS * 0.025
const DAMAGE := 80  # of a whole charge
const LEAST := 0.1  # of that, for none at all
const WHOLE_AT := 11.0
const FLASHES_AT := 14.0  # the light where it will strike
const CRACKLES_AT := 12.0
const BACKFIRES_AT := 16.0
const SELF_DAMAGE := 40.0

var charging := false
var time := 0.0


func begin() -> void:
	charging = true
	time = 0.0


func clear() -> void:
	charging = false
	time = 0.0


## most: how long it can be held, 0 for as long as one likes.
func think(dt: float, most: float) -> void:
	if not charging:
		return
	time += dt
	if most > 0.0 and time >= most:
		clear()
		backfire()


## Let go after so long, what share of its whole harm it does: from LEAST evenly up to 1.
func share_at(held: float) -> float:
	if held >= WHOLE_AT:
		return 1.0
	return LEAST + held * 9 / 110


func harm_of(share: float) -> float:
	return (LEAST if share < LEAST else share) * DAMAGE
