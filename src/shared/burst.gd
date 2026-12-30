@abstract
extends Weapon
## The spells that go off at once where the caster aims: flame lick and updraft. Metres and seconds.

enum Kind { FLAME, UPDRAFT }

const REACH := 205.0  # 8192 GS * 0.025
const RADIUS := 3.2  # 128 GS * 0.025

const FLAME_DAMAGE := 15.0
const FLAME_COOLDOWN := 0.5
const FLAME_MANA := 5.0

const UPDRAFT_DAMAGE := 5.0
const UPDRAFT_SPEED := 20.0  # 800 GS * 0.025
const UPDRAFT_LIFT := 1.0  # as much up as away: it launches rather than shoves
const UPDRAFT_COOLDOWN := 0.8
const UPDRAFT_MANA := 5.0


func cast(kind: Kind) -> void:
	land(REACH)
	match kind:
		Kind.FLAME:
			hurt_near(FLAME_DAMAGE, RADIUS)
		Kind.UPDRAFT:
			hurt_near(UPDRAFT_DAMAGE, RADIUS)
			lift(UPDRAFT_SPEED, UPDRAFT_LIFT, RADIUS)


# --- Each build's own ---

## Finds where the caster's aim meets something, reach at most, and goes off there.
@abstract func land(reach: float) -> void

## Hurts all there within radius, the caster too.
@abstract func hurt_near(damage: float, radius: float) -> void

## Sets all there within radius going, the caster too: away, and up by so much more of that, at speed in the middle and less further out.
@abstract func lift(speed: float, up: float, radius: float) -> void
