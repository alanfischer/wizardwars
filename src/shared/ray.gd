@abstract
extends Weapon
## The three rays, beams that are there at once and are held on someone: how far each goes and what it does to whom it meets.
## Metres and seconds.

enum Kind { FREEZE, LIFE, DEATH }

const COOLDOWN := 0.25  # of each of them
const REACH := 12.5  # 500 GS * 0.025
const DRAIN := 1.0  # mana a second, for as long as one is held

const FREEZE_DAMAGE := 5.0
const FREEZE_MANA := 4.0
const LIFE_DAMAGE := 10.0
const LIFE_MENDS := 5.0  # a friend
const LIFE_MANA := 2.0
const DEATH_DAMAGE := 10.0
const DEATH_FEEDS := 5.0  # its caster
const DEATH_MANA := 2.0


## A pulse of the beam has met someone: a friend of the caster's or not, and in the head or not.
func land(kind: Kind, friend: bool, head: bool) -> void:
	match kind:
		Kind.FREEZE:
			strike(_twice(FREEZE_DAMAGE, head))
		Kind.LIFE:
			if friend:
				mend(LIFE_MENDS)
			else:
				strike(_twice(LIFE_DAMAGE, head))
		Kind.DEATH:
			if not friend:
				strike(_twice(DEATH_DAMAGE, head))
				feed(_twice(DEATH_FEEDS, head))


## GameConsts.HEADSHOT_MULT.
func _twice(amount: float, so: bool) -> float:
	return amount + amount if so else amount


# --- Each build's own ---

## Hurts whom the beam met, as harm of the beam's kind.
@abstract func strike(damage: float) -> void

## Heals them.
@abstract func mend(health: float) -> void

## Heals the caster.
@abstract func feed(health: float) -> void
