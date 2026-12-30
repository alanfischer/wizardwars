@abstract
extends Weapon
## The sanomancer's Sacrifice, their own: each foe near is healed past their most, which cures what ails them too, blinded, and left
## with half; and the caster dies of it. Metres and seconds.

const COOLDOWN := 5.0
const MANA := 10.0
const RADIUS := 3.0
const HEALS := 300.0


func cast() -> void:
	show_ring()
	for i in range(foes_near(RADIUS)):
		bless(i, HEALS)
		blind(i)
		wound(i, life_of(i) / 2)
	perish()


# --- Each build's own ---

@abstract func show_ring() -> void

## How many foes are within radius of the caster: i in the next four is one of them.
@abstract func foes_near(radius: float) -> int

## Health for one of them, past their most, and an end to all that ails them.
@abstract func bless(i: int, health: float) -> void
@abstract func blind(i: int) -> void
@abstract func life_of(i: int) -> float
@abstract func wound(i: int, damage: float) -> void

## The caster dies of it, and leaves a body.
@abstract func perish() -> void
