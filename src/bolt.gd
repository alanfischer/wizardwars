@abstract
extends "res://godot/projectiles/projectile.gd"
## What the spells that fly straight and hurt what they hit are: the magic missile (the plain one, the pair Life throws and
## Death's poisoned one), the mind missile, the ice poke's shards and the thornplant's spores. Metres and seconds.

enum Kind { MAGIC, MIND, SHARD, SPORE }

const MAGIC_COOLDOWN := 0.6
const PAIR_COOLDOWN := 0.3  # one from each hand in turn
const MAGIC_MANA := 5.0
const MAGIC_SPEED := 50.0  # 2000 GS * 0.025
const MAGIC_DAMAGE := 15.0

const MIND_COOLDOWN := 1.2
const MIND_MANA := 10.0
const MIND_SPEED := 40.0
const MIND_DAMAGE := 30.0

const SHARD_COOLDOWN := 0.9
const SHARD_MANA := 5.0
const SHARD_SPEED := 25.0  # 1000 GS * 0.025
const SHARD_DAMAGE := 10.0
const SHARDS := 6  # a cast's, in a ring
const SHARD_RING := 0.4  # its radius

const SPORE_SPEED := 20.0  # 800 GS * 0.025
const SPORE_DAMAGE := 12.0

const LIFETIME := 5.0
const CONTACT := 0.5  # this near its path is hit
const SIDE := 0.3  # a missile leaves this far to a side of the aim: the left, like the original (vOrigin - v_right * 8)

var kind := Kind.MAGIC
var flying := true
var age := 0.0


func pace() -> float:
	match kind:
		Kind.MIND:
			return MIND_SPEED
		Kind.SHARD:
			return SHARD_SPEED
		Kind.SPORE:
			return SPORE_SPEED
		_:
			return MAGIC_SPEED


func damage() -> float:
	match kind:
		Kind.MIND:
			return MIND_DAMAGE
		Kind.SHARD:
			return SHARD_DAMAGE
		Kind.SPORE:
			return SPORE_DAMAGE
		_:
			return MAGIC_DAMAGE


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if age >= LIFETIME:
		flying = false
		if kind == Kind.SHARD:  # it shatters all the same
			show_hit()
		gone()
	elif fly(dt):
		hit()


## It met something, and is there now. The mind missile also rocks whoever it hits, and presses what it hits, so its casters
## work a button or a door from across a room (proj_mindmissle, projectiles.cpp).
func hit() -> void:
	flying = false
	strike(damage())
	if kind == Kind.MIND:
		rock()
		press()
	show_hit()
	gone()


# --- Each build's own ---

## What it met, hurt, if it can be.
@abstract func strike(harm: float) -> void

## The view of whom it met, rocked, if they are no friend.
@abstract func rock() -> void

## What it met, used, as if its caster had walked up to it.
@abstract func press() -> void

## Its end against something, to see and hear.
@abstract func show_hit() -> void
