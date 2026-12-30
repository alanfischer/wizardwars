@abstract
extends Node3D
## An aeromancer's likeness, on its way: clone_spell.gd sends it. Metres and seconds.

const LIFETIME := 3.0
const WHOLE_FOR := 1.5  # from then on it fades
const SOLIDITY := 0.85  # till then

var age := 0.0


func think(dt: float) -> void:
	age += dt
	drift(dt)
	if age >= LIFETIME:
		gone()


# --- Each build's own ---

## On for dt seconds, through whatever is there.
@abstract func drift(dt: float) -> void
@abstract func gone() -> void
