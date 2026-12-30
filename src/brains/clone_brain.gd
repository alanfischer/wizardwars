extends "clone_brain_host.gd"
## The aeromancer's clone: the caster, running, turns an eighth of a turn to one side, and a likeness of them goes on to the other,
## as fast, for a while. One copy for every build: Godot runs this (src/weapons/clone_weapon.gd, src/effects/wizard_clone.gd), and the
## native builds its C++ (native/wizardwars/clone_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

const COOLDOWN := 3.0
const MANA := 15.0
const MIN_SPEED := 5.0  # 200 GS * 0.025
const TURNS := 45.0  # degrees, to the left
const LIFETIME := 3.0
const WHOLE_FOR := 1.5  # from then on it fades
const SOLIDITY := 0.85  # till then

var age := 0.0


## Whether it can be cast at all.
func ready() -> bool:
	return on_ground() and speed() >= MIN_SPEED


## mirrored: the caster to the right, the likeness to the left.
func cast(mirrored: bool) -> void:
	var by := -TURNS if mirrored else TURNS
	send(-by)
	turn(by)


## The likeness, on its way.
func think(dt: float) -> void:
	age += dt
	drift(dt)
	if age >= LIFETIME:
		gone()
