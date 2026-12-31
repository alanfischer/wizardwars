@abstract
extends "res://godot/projectiles/projectile.gd"
## The spells that fly after someone: the necromancer's skull, which goes off, and the geomancer's bird, which strikes and
## leaves. Their numbers, how long they fly and what becomes of them; how they find someone is homing.gd's. Metres,
## seconds and degrees.

enum Kind { SKULL, BIRD }

const SKULL_COOLDOWN := 1.3
const SKULL_MANA := 5.0
const SKULL_SPEED := 10.0  # 400 GS * 0.025
const SKULL_TURNS := 360.0
const SKULL_SEES := 12.5  # 500 GS * 0.025
const SKULL_LOOKS := 0.1
const SKULL_LIFE := 1.0  # with nobody to go for
const SKULL_HUNTS := 5.0  # from when it finds someone
const SKULL_DAMAGE := 15.0
const SKULL_RADIUS := 1.6  # 64 GS * 0.025

const BIRD_COOLDOWN := 1.5
const BIRD_MANA := 5.0
const BIRD_SPEED := 12.5  # 500 GS * 0.025
const BIRD_TURNS := 150.0
const BIRD_SEES := 12.8  # 512 GS * 0.025
const BIRD_LOOKS := 0.2
const BIRD_LIFE := 2.0  # with nobody to go for
const BIRD_HUNTS := 7.0  # from its birth, if it has found someone
const BIRD_DAMAGE := 20.0
const BIRD_CLIMBS := 17.5  # its speed as it leaves: 1.4 times as fast
const BIRD_CLIMB_TURNS := 120.0  # toward straight up
const BIRD_LEAVES := 1.6  # seconds that takes, fading

const GIRTH := 0.8  # this near its path is hit

var kind := Kind.SKULL
var flying := true
var leaving := false
var age := 0.0
var life := SKULL_LIFE


func begin(what: Kind) -> void:
	kind = what
	life = SKULL_LIFE if kind == Kind.SKULL else BIRD_LIFE


func pace() -> float:
	if kind == Kind.SKULL:
		return SKULL_SPEED
	return BIRD_CLIMBS if leaving else BIRD_SPEED


## What its homing.gd goes by: how far it finds someone, how fast it turns to them, a second, and how often it looks.
func sees() -> float:
	return SKULL_SEES if kind == Kind.SKULL else BIRD_SEES


func turns() -> float:
	return SKULL_TURNS if kind == Kind.SKULL else BIRD_TURNS


func looks_every() -> float:
	return SKULL_LOOKS if kind == Kind.SKULL else BIRD_LOOKS


## It has found someone (homing.gd).
func found() -> void:
	life = age + SKULL_HUNTS if kind == Kind.SKULL else BIRD_HUNTS


func think(dt: float) -> void:
	if not flying:
		return
	age += dt
	if age >= life:
		if leaving:
			flying = false
			gone()
			return
		if kind == Kind.SKULL:  # it never got to anyone: it runs out of flight, it doesn't go off
			flying = false
			drop(false)
			return
		leave()
	if leaving:
		climb(BIRD_CLIMB_TURNS, dt)
		return
	steer(dt)
	if not fly(dt):
		return
	if not met_someone():  # a wall is no target: it falls dead
		flying = false
		drop(true)
	elif kind == Kind.SKULL:
		burst()
	else:
		strike(BIRD_DAMAGE)
		leave()


## A skull's end.
func burst() -> void:
	if not flying:
		return
	flying = false
	show_burst()
	hurt_near(SKULL_DAMAGE, SKULL_RADIUS)
	gone()


## A bird is done, for having struck or for want of anyone: it climbs away. From now on it touches nothing and nothing it.
func leave() -> void:
	if leaving or not flying:
		return
	leaving = true
	life = age + BIRD_LEAVES
	show_leaving(BIRD_LEAVES)


# --- Each build's own ---

## Looks for someone, and turns to them: homing.gd's.
@abstract func steer(dt: float) -> void

## Whether what its flight met is someone, and not the map.
@abstract func met_someone() -> bool

## Whom it met, hurt.
@abstract func strike(damage: float) -> void

@abstract func show_burst() -> void

## Everyone within radius of it hurt, all of them alike.
@abstract func hurt_near(damage: float, radius: float) -> void

## It falls dead: off what it struck, or out of the air.
@abstract func drop(struck: bool) -> void

## It fades, for so long.
@abstract func show_leaving(seconds: float) -> void

## On for dt seconds through anything, turning upward by so many degrees a second.
@abstract func climb(degrees: float, dt: float) -> void
