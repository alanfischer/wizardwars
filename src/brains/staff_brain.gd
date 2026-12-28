extends "staff_brain_host.gd"
## A staff's blow. One copy for every build: Godot runs this (src/weapons/staff.gd), and the native
## builds its C++ (native/wizardwars/staff_gen.h, made by extern/lite-godot/tools/gdsub.py).

const COOLDOWN := 0.5
const DAMAGE := 30.0
const REACH := 1.6  # metres: 64 of GoldSrc's units


## True if it hit something.
func swing(reach: float, damage: float) -> bool:
	if not meets(reach):
		return false
	strike(damage)
	return true
