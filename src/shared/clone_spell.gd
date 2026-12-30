@abstract
extends Weapon
## The aeromancer's clone, as it is cast: the caster, running, turns an eighth of a turn to one side, and a likeness of them
## (clone.gd) goes on to the other, as fast, for a while. Metres and seconds.

const COOLDOWN := 3.0
const MANA := 15.0
const MIN_SPEED := 5.0  # 200 GS * 0.025
const TURNS := 45.0  # degrees, to the left


## Whether it can be cast at all.
func ready() -> bool:
	return on_ground() and speed() >= MIN_SPEED


## mirrored: the caster to the right, the likeness to the left.
func cast(mirrored: bool) -> void:
	var by := -TURNS if mirrored else TURNS
	send(-by)
	turn(by)


# --- Each build's own ---

@abstract func on_ground() -> bool

## Across the ground.
@abstract func speed() -> float

## A likeness of the caster, the way they are going turned so many degrees to the left, and as fast.
@abstract func send(degrees: float) -> void

## The caster's own way.
@abstract func turn(degrees: float) -> void
