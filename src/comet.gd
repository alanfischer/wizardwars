@abstract
extends "res://godot/projectiles/projectile.gd"
## What a comet is, a spawn guard's (trigger_comet), the archmage's or a combo's: its numbers, when it bursts and what that
## does. Metres and seconds.

const SKY := 25.6  # how far over whom it is after it starts: 1024 of GoldSrc's units
const SPEED := 16.0
const LIFETIME := 8.0  # in case it never gets there
const CLOSE := 1.25  # this near them it bursts
const DAMAGE := 200.0
const RADIUS := 5.0

var flying := true
var age := 0.0


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if age >= LIFETIME or hunted_dead() or distance() < CLOSE or fly(dt):
		burst()


func burst() -> void:
	if not flying:
		return
	flying = false
	show_burst()
	hurt_near(DAMAGE, RADIUS)
	gone()


# --- Each build's own ---

## Whether whom it is after is dead. One who has left isn't: it goes on to where they were.
@abstract func hunted_dead() -> bool

## How far it is from them.
@abstract func distance() -> float

## Its burst, to see and hear.
@abstract func show_burst() -> void

## Everyone within radius of it hurt, all of them alike.
@abstract func hurt_near(damage: float, radius: float) -> void
