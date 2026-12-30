@abstract
extends Weapon
## The spells that are shotguns, thornblast and pebble blast: how many pellets, how far apart and how hard. Metres and seconds.

enum Kind { THORNS, PEBBLES }

const THORN_COUNT := 4
const THORN_DAMAGE := 10.0
const THORN_SPREAD := 0.08  # to each side at most, a metre out: radians, near enough
const THORN_COOLDOWN := 0.8
const THORN_MANA := 5.0

const PEBBLE_COUNT := 8
const PEBBLE_DAMAGE := 6.0
const PEBBLE_SPREAD := 0.1
const PEBBLE_COOLDOWN := 1.0
const PEBBLE_MANA := 10.0

const REACH := 51.2  # 2048 GS * 0.025
const SPLASH := 0.8  # a pellet that hits a wall still hurts a body this near


func cast(kind: Kind) -> void:
	var thorns := kind == Kind.THORNS
	var spread := THORN_SPREAD if thorns else PEBBLE_SPREAD
	for i in range(THORN_COUNT if thorns else PEBBLE_COUNT):
		var right := stray(spread)
		var up := stray(spread)
		if not pellet(right, up, REACH, THORN_DAMAGE if thorns else PEBBLE_DAMAGE):
			splash(SPLASH, THORN_DAMAGE if thorns else PEBBLE_DAMAGE)


# --- Each build's own ---

## Any number from -most to most.
@abstract func stray(most: float) -> float

## One pellet, at once as far as reach along the aim, but for right and up of it a metre out: what it met is hurt. False if that
## was nothing that can be.
@abstract func pellet(right: float, up: float, reach: float, damage: float) -> bool

## Where that pellet met a wall, the first body within radius of it and in the open, hurt.
@abstract func splash(radius: float, damage: float) -> void
