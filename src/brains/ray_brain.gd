extends "ray_brain_host.gd"
## The spells that are a beam, there at once: the three rays, held on someone, and the lightning bolt. How far each goes and what
## it does to whom it meets. One copy for every build: Godot runs this (src/weapons/ray_weapon.gd), and the native builds its C++
## (native/wizardwars/ray_gen.h, made by extern/lite-godot/tools/gdsub.py). Metres and seconds.

enum Kind { FREEZE, LIFE, DEATH, LIGHTNING }

const COOLDOWN := 0.25  # of each of them
const REACH := 12.5  # 500 GS * 0.025
const DRAIN := 1.0  # mana a second, for as long as a ray is held

const FREEZE_DAMAGE := 5.0
const FREEZE_MANA := 4.0
const LIFE_DAMAGE := 10.0
const LIFE_MENDS := 5.0  # a friend
const LIFE_MANA := 2.0
const DEATH_DAMAGE := 10.0
const DEATH_FEEDS := 5.0  # its caster
const DEATH_MANA := 2.0

const LIGHTNING_REACH := 205.0  # 8192 GS * 0.025
const LIGHTNING_DAMAGE := 10.0
const LIGHTNING_MANA := 2.0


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
		Kind.LIGHTNING:
			strike(_twice(LIGHTNING_DAMAGE, head))


## GameConsts.HEADSHOT_MULT.
func _twice(amount: float, so: bool) -> float:
	return amount + amount if so else amount
