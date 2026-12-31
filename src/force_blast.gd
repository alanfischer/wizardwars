@abstract
extends Weapon
## The force blast, which goes off round its caster. Metres and seconds.

const DAMAGE := 5.0
const RADIUS := 12.8
const SPEED := 50.0
const KICK := 6.0
const KICKS_FROM := 0.1  # it does nothing to a caster who is going no faster than this
const COOLDOWN := 1.5
const MANA := 5.0


func cast() -> void:
	kick(KICK, KICKS_FROM)
	blow(SPEED, RADIUS, DAMAGE)


# --- Each build's own ---

## The caster, on the way they are going, by speed, if they are going faster than from.
@abstract func kick(speed: float, from: float) -> void

## Shoves all but the caster within radius of them away, at speed right beside them and less further out, shots and all, and hurts
## those it can.
@abstract func blow(speed: float, radius: float, damage: float) -> void
