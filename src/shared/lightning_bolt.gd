@abstract
extends Weapon
## The lightning bolt, a beam that is there at once, again and again for as long as the trigger is held. Metres and seconds.

const COOLDOWN := 0.25
const MANA := 2.0
const REACH := 205.0  # 8192 GS * 0.025
const DAMAGE := 10.0


## It has met something: someone's head, or not.
func land(head: bool) -> void:
	strike(DAMAGE + DAMAGE if head else DAMAGE)


# --- Each build's own ---

@abstract func strike(damage: float) -> void
