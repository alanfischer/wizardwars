@abstract
extends Node3D
## The pyromancer's fissure: it opens before the caster, who can't move for a while, first long, then wide, and then goes off.
## Metres and seconds.

enum Phase { LENGTHENS, WIDENS, OVER }

const COOLDOWN := 3.0
const MANA := 90.0
const STOPS_FOR := 3.0  # its caster
const BEFORE := 1.5  # it opens this far along their aim, from their middle

const LENGTHENS_FOR := 1.0
const WIDENS_FOR := 1.0
const DAMAGE := 500.0
const RADIUS := 3.0

var phase := Phase.LENGTHENS
var age := 0.0  # in that


func think(dt: float) -> void:
	age += dt
	match phase:
		Phase.LENGTHENS:
			if age >= LENGTHENS_FOR:
				phase = Phase.WIDENS
				age -= LENGTHENS_FOR
				show_widening()
		Phase.WIDENS:
			if age >= WIDENS_FOR:
				phase = Phase.OVER
				go_off(DAMAGE, RADIUS)


# --- Each build's own ---

@abstract func show_widening() -> void

## The end of it, for all its caster's foes within radius too.
@abstract func go_off(damage: float, radius: float) -> void
