@abstract
extends "res://godot/projectiles/projectile.gd"
## What a fireball is: its numbers, how long it flies and what its burst does. Metres and seconds.

const COOLDOWN := 1.7
const MANA_COST := 20.0
const SPEED := 18.0
const LIFETIME := 5.0
const DAMAGE := 40.0
const RADIUS := 4.0  # 128 of GoldSrc's units
const KNOCKBACK := 12.0  # 480 GS u/s at the blast centre — enough to rocket jump

var flying := true
var age := 0.0


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if age >= LIFETIME or fly(dt):
		burst()


## The caster is pushed too, so a fireball at your own feet launches you. Before the damage, or
## the push skips whoever the blast kills and their body never feels it.
func burst() -> void:
	if not flying:
		return
	flying = false
	show_burst()
	push_out(KNOCKBACK, RADIUS)
	hurt_near(DAMAGE, RADIUS)
	gone()


# --- Each build's own ---

## Its burst, to see and hear.
@abstract func show_burst() -> void

## Everyone in the open within radius of it, its caster too, thrown away from it: at pace right
## beside it, less the further off, nothing at radius.
@abstract func push_out(pace: float, radius: float) -> void

## The same people hurt, all of them alike.
@abstract func hurt_near(harm: float, radius: float) -> void
